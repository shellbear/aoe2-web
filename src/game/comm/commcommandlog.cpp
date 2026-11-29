// commcommandlog.cpp: the log of the game's commands (commcommandlog.h):
// what a recorded game writes and a replay reads back. Reconstructed whole:
// the log's constructor and destructor, which the comm handler's call, its
// entries written while recording and read while replaying, its chapters
// (saved games inside the log that a replay jumps between), the header,
// the starts and stops, and its command-line options: the category
// "TCommCommandLog", its four options and the function that adds the
// category, which Engine::create calls ninth. Recorded games are deferred in
// the browser (docs/reconstruction.md, rule 3: platform/web/deferred.cpp's
// stubs stand in front of the callers), but the code is written.
//
// Original path: not known; game/comm/commcommandlog.cpp is provisional
// (TCommCommandLog has no virtual functions, so RTTI does not name it; the
// name is its category's). The file runs from about 0x5a3e70 to 0x5a72d0:
// - in front of it, game/comm/commpregamehoststate.cpp ends with instances
//   of engine/serialize/serializers/stdserializer.h (0x5a37e0). 0x5a3b50, a
//   template that 0x5a37e0 calls, sorts after them, so it may open this file
//   instead; 0x5a3e70 is FilePath's copy constructor, the compiler's, kept
//   out of line here (saveChapter passes the path by value).
// - 0x5a3ee0 is the log's constructor (the communications handler calls it
//   at 0x57bbba) and 0x5a4000 its destructor (0x57ccc1); its methods follow
//   from 0x5a40b0 to 0x5a6ec0, with RgeFile's seek among them (0x5a6a30).
// - at 0x5a72d0 the constructors of RGE_Combat_Object open
//   game/comm/com_obj.cpp (its path at 0x5a7840).
// Its static initialisers are 275 to 279 (0x418540 to 0x418780); its data
// holds the category (0xaf1c38) and the options (0xaf1c78 to 0xaf1e38).
//
// The functions lie in the order of their decorated names, so the names
// (all ours) are chosen to keep it: the adder of the options
// (installCommandLogOptions, of the form all the adders take) sorts between
// init and isNextChapterKnown, as it lies; RgeFile's seek between
// saveChapter and startRecord.
//
// The entries' reads and writes test each call's Result where it is made.
// The executable takes the Result of most calls of TFile::Read(void *, n)
// and Write(const void *, n) through a conditional destruction flag, which
// the right side of a logical and makes (FILE_OK below); the original's
// left side is not known.

#include "game/comm/commcommandlog.h"

#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/filesystem.h"
#include "engine/filesystem/rgefile.h"
#include "engine/result.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"

// A file call's success, its result a temporary of the right side of a
// logical and (the executable's conditional destruction flag shows it).
#define FILE_OK(expression) (true && (expression))
__forceinline bool readBytes(TFile *file, void *data, unsigned int size)
{
    return FILE_OK(file->Read(data, size));
}
__forceinline bool writeBytes(TFile *file, const void *data, unsigned int size)
{
    return FILE_OK(file->Write(data, size));
}

// A call whose failure is returned as it is, copied (the executable copies
// a const result out, 0x430920); a success counts as inspected.
#define RETURN_ON_FAILURE(expression)        \
    {                                        \
        const Result checked = (expression); \
        if (checked.failure)                 \
            return checked;                  \
        checked.inspected = true;            \
    }

// The interval of the sync checks the header writes (0x9c4480).
static const int s_checkInterval = 500;

// 0x5a3e70: FilePath's copy constructor, the compiler's, kept out of line
// here (saveChapter passes the log's path to RgeFile::openWriteAppend).

// 0x418540 (static initialiser 275)
// The options. The game reads each handler's m_set (+0x40) where it needs
// it: IGNORE_REPLAY_DESYNC in checkSync, FORCEREPLAYLOAD in
// replayReadHeader, LC_SEQUENCE in writeHeader; nothing reads FLUSHRECORD
// (m_flush is never set). The names sort as the addresses of their static initialisers
// do: the compiler emits a file's initialisers (??__E<name>) in the order of
// their decorated names.
static CommandLineCategory s_commandLineOptions("TCommCommandLog");   // 0xaf1c38
// 0x418600 (static initialiser 276)
static FlagCommandLineHandler s_flushRecord(&s_commandLineOptions, "FLUSHRECORD", "???");   // 0xaf1c78
// 0x418780 (static initialiser 277)
static FlagCommandLineHandler s_lcSequence(&s_commandLineOptions, "LC_SEQUENCE", "???");   // 0xaf1ce8
// 0x418680 (static initialiser 278)
static FlagCommandLineHandler s_forceReplayLoad(&s_commandLineOptions, "FORCEREPLAYLOAD", "???");   // 0xaf1d58
// 0x418700 (static initialiser 279)
static FlagCommandLineHandler s_ignoreReplayDesync(&s_commandLineOptions, "IGNORE_REPLAY_DESYNC", "???");   // 0xaf1dc8

// 0x5a3ee0
TCommCommandLog::TCommCommandLog() : m_version(4), m_recordedPlayerIndex(-1)
{
    m_file = NULL;
    m_recording = false;
    m_replaying = false;
    m_sequence = 0;
    m_isMultiplayer = 0;
    unk_0x34 = 0;
    m_flush = false;
    m_logStart = 0;
    m_headerSize = 0;
    m_chapterCount = 0;
    m_chapter = 0;
    m_chapterPosition = 0;
    m_previousChapter = 0;
    m_nextChapter = 0;
    m_capacity = 10;
    m_chapters = new int[m_capacity];
    m_replaySpeed = 1;
    m_viewLock = 0;
    m_time = 0;
    m_lastElapsed = 0;
}

// 0x5a4000
// The buffer made with new[] is freed with a scalar delete, as the
// executable does (operator delete of 4 bytes). The executable also stores
// /sdl's 0x8123 in it before the null; this compiler drops that store here.
TCommCommandLog::~TCommCommandLog()
{
    stopRecord();
    stopReplay();
    if (m_chapters != NULL) {
        delete m_chapters;
        m_chapters = NULL;
    }
}

// 0x5a40b0
// What recordSync wrote: the kind 0, the sequence number, a word written as
// 0 and read into one not looked at, the three sums, a word likewise, and
// the world's time. The times compare with the turn's added; a sum that
// differs is noted and only the fact returned.
int TCommCommandLog::checkSync(unsigned int elapsed)
{
    if (!m_replaying)
        return STATUS_NOT_REPLAYING;
    bool ignoreDesync = s_ignoreReplayDesync.m_set;
    int sumA = 0;
    int sumB = 0;
    int sumC = 0;
    int reserved1 = 0;
    int readA = 0;
    int readB = 0;
    int readC = 0;
    int reserved2 = 0;
    unsigned int readTime = 0;
    g_baseGame->getChecksums(&sumA, &sumB, &sumC);
    unsigned int time = g_baseGame->world->m_worldTime + elapsed;
    int kind = -1;
    unsigned long long position = m_file.pointer->m_position;
    if (!readBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    if (kind != 0) {
        m_file.pointer->Seek(position);
        return STATUS_OTHER_ENTRY;
    }
    int status = replaySequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Read(static_cast<void *>(&reserved1), 4)))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&readA))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&readB))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&readC))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&reserved2))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&readTime))
        return STATUS_FAILED;
    int differs = 0;
    if (readA != sumA && !ignoreDesync)
        differs = 2;
    if (readB != sumB && !ignoreDesync)
        differs = 3;
    if (readC != sumC && !ignoreDesync)
        differs = 4;
    if ((readTime != time && !ignoreDesync) || differs != 0)
        return STATUS_OUT_OF_SYNC;
    return STATUS_OK;
}

// 0x5a4400
// What recordChat wrote (kind 4): the sender's number, the length and the
// text, ended here with a 0.
int TCommCommandLog::getChat(char *text, CommPlayerIndexIncludingGaia *from)
{
    if (!m_replaying)
        return STATUS_NOT_REPLAYING;
    unsigned long long position = m_file.pointer->m_position;
    int kind = -1;
    if (!readBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    if (kind != 4) {
        if (!m_file.pointer->Seek(position))
            return STATUS_FAILED;
        return STATUS_OTHER_ENTRY;
    }
    int status = replaySequence();
    if (status != STATUS_OK)
        return status;
    if (!m_file.pointer->Read(from))
        return STATUS_FAILED;
    int length = 0;
    if (!m_file.pointer->Read(&length))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(text, length))
        return STATUS_FAILED;
    text[length] = 0;
    return STATUS_OK;
}

// 0x5a4610
// What recordCommand wrote (kind 1): the size, the command and the time
// (read and dropped). The command is made with malloc; the caller frees it.
int TCommCommandLog::getCommand(void **command, int *size)
{
    if (!m_replaying)
        return STATUS_NOT_REPLAYING;
    int kind = -1;
    unsigned long long position = m_file.pointer->m_position;
    if (!readBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    if (kind != 1) {
        if (!m_file.pointer->Seek(position))
            return STATUS_FAILED;
        *command = NULL;
        return STATUS_OTHER_ENTRY;
    }
    int status = replaySequence();
    if (status != STATUS_OK)
        return status;
    if (!m_file.pointer->Read(size))
        return STATUS_FAILED;
    *command = malloc(*size);
    if (!m_file.pointer->Read(static_cast<char *>(*command), *size)) {
        free(*command);
        *command = NULL;
        return STATUS_FAILED;
    }
    unsigned long time;
    if (!m_file.pointer->Read(&time)) {
        free(*command);
        *command = NULL;
        return STATUS_FAILED;
    }
    return STATUS_OK;
}

// 0x5a4820
// What recordTurn wrote (kind 2): the turn's time. A failed seek back ends
// the program (FatalOnFailure).
int TCommCommandLog::getTurn(unsigned int *time)
{
    if (!m_replaying)
        return STATUS_NOT_REPLAYING;
    int kind = -1;
    unsigned long long position = m_file.pointer->m_position;
    if (!readBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    if (kind != 2) {
        FatalOnFailure(m_file.pointer->Seek(position));
        return STATUS_OTHER_ENTRY;
    }
    int status = replaySequence();
    if (status != STATUS_OK)
        return status;
    if (!m_file.pointer->Read(time))
        return STATUS_FAILED;
    m_time += *time;
    m_lastElapsed = *time;
    if (--m_checkCountdown == 0) {
        status = checkSync(*time);
        if (status != STATUS_OK)
            return status;
        m_checkCountdown = m_checkInterval;
    }
    return STATUS_OK;
}

// 0x5a4a00
// What recordView wrote (kind 3): x, y and the player.
int TCommCommandLog::getView(float *x, float *y, int *player)
{
    if (!m_replaying)
        return STATUS_NOT_REPLAYING;
    int kind = -1;
    unsigned long long position = m_file.pointer->m_position;
    if (!readBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    if (kind != 3) {
        if (!m_file.pointer->Seek(position))
            return STATUS_FAILED;
        return STATUS_OTHER_ENTRY;
    }
    int status = replaySequence();
    if (status != STATUS_OK)
        return status;
    if (!m_file.pointer->Read(x))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(y))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(player))
        return STATUS_FAILED;
    return STATUS_OK;
}

// 0x5a4c10
void TCommCommandLog::init()
{
    stopRecord();
    stopReplay();
    m_sequence = 0;
    m_isMultiplayer = 0;
    m_chapterCount = 0;
    m_chapter = 0;
    m_chapterPosition = 0;
    m_previousChapter = 0;
    m_nextChapter = 0;
}

// 0x5a4c50
void installCommandLogOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x5a4c70
int TCommCommandLog::isNextChapterKnown()
{
    return m_nextChapter > 0;
}

// 0x5a4c80
int TCommCommandLog::isPreviousChapterKnown()
{
    return m_chapter > 0;
}

// 0x5a4c90
// 0.961 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// The world is reset and read from the chapter (a saved game in the log,
// through an RgeFile of the log's path), and the log opened again behind
// it: the chapter's size and the next chapter's place, then the log goes
// on where the chapter's entries start. Going back, the chapters' places
// gathered by replayReadHeader give the neighbours, and the first chapter
// starts the log over behind its header. The viewed player and the view's
// place are kept across.
// 0.941 (the array initialised `= {NULL}`; the file given as a
// one-element array,
// lever ag; two attempts, layout only): the calls, their arguments, the tests
// and the stores match the executable's in order. What differs: the
// executable keeps the results in other frame slots (its frame is 8 bytes
// larger), calls the success's constructor out of line (0x4327c0) where
// this build expands it, and passes the player to the game's slot 11
// through a copy made on the stack.
// Lever dx: the file cleared twice as the executable does,
// 0.948. Lever el: the players' count read once,
// 0.951.
Result TCommCommandLog::loadChapter(int backward)
{
    if (!m_replaying && !m_recording)
        return Result("", 0, "Not replaying or logging");
    int player = g_baseGame->getViewedPlayer()->m_index;
    float viewX = g_baseGame->getViewedPlayer()->m_viewX;
    float viewY = g_baseGame->getViewedPlayer()->m_viewY;
    GameScreen *screen = g_gameScreen;
    if (screen != NULL)
        screen->beginChapterLoad();
    if (backward != 0)
        m_nextChapter = static_cast<int>(m_file.pointer->m_position);
    m_file = NULL;
    g_baseGame->world->resetGame();
    ref_ptr<RgeFile> file[1] = {NULL};
    file[0] = NULL;
    Result opened = RgeFile::openRead(file, m_path);
    if (opened.failure) {
        stopReplay();
        stopRecord();
        return opened;
    }
    opened.inspected = true;
    RETURN_ON_FAILURE(file[0].pointer->seek(m_nextChapter));
    RETURN_ON_FAILURE(g_baseGame->world->readChapter(file[0]));
    file[0] = NULL;
    m_file = NULL;
    Result result = g_fileSystem->OpenFile(&m_file, m_path, 0x300c);
    if (!result.failure) {
        m_previousChapter = m_chapterPosition;
        m_chapterPosition = m_nextChapter;
        result.inspected = true;
        result = m_file.pointer->Seek(m_nextChapter);
        if (!result.failure) {
            int size;
            result.inspected = true;
            result = m_file.pointer->Read(&size);
            if (!result.failure) {
                result.inspected = true;
                result = m_file.pointer->Read(&m_nextChapter);
                if (!result.failure) {
                    RETURN_ON_FAILURE(m_file.pointer->Seek(size));
                    if (backward == 0) {
                        m_chapter++;
                    } else {
                        int chapter = m_chapter;
                        if (chapter > 0)
                            m_chapter = --chapter;
                        m_chapterPosition = m_chapters[chapter];
                        if (chapter > 0)
                            m_previousChapter = m_chapters[chapter - 1];
                        else
                            m_previousChapter = 0;
                        if (chapter < m_chapterCount - 1)
                            m_nextChapter = m_chapters[chapter + 1];
                        else
                            m_nextChapter = 0;
                        if (chapter == 0)
                            RETURN_ON_FAILURE(m_file.pointer->Seek(m_headerSize + size));
                    }
                    if (screen != NULL)
                        screen->endChapterLoad();
                    m_checkCountdown = 500;
                    m_checkInterval = 500;
                    g_baseGame->setViewedPlayer(WorldPlayerIndexIncludingGaia(player));
                    g_baseGame->getViewedPlayer()->setViewPosition(viewX, viewY, 0);
                    g_baseGame->getViewedPlayer()->setMapPosition(static_cast<short>(viewX), static_cast<short>(viewY));
                    g_game->setUniquePlayerColors(g_registryOptions->getNumberOption(8) == 0);
                    for (int i = 1, iCount = (int)g_baseGame->world->m_players.size(); i < iCount; i++)
                        g_baseGame->world->m_players[i].get()->m_visibleMap->markExploredChanged();
                    return Result("", 0);
                }
            }
        }
    }
    stopReplay();
    stopRecord();
    return result;
}

// 0x5a52f0
// Kind 4: `unk` (-1 from the world's chat), the length and the text; an
// empty text is not written (4).
int TCommCommandLog::recordChat(const char *text, int unk)
{
    if (!m_recording)
        return STATUS_NOT_RECORDING;
    if (text == NULL || *text == 0)
        return STATUS_OTHER_ENTRY;
    int kind = 4;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&kind), 4)))
        return STATUS_FAILED;
    int status = recordSequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&unk), 4)))
        return STATUS_FAILED;
    int length = strlen(text);
    if (!m_file.pointer->Write(&length))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(text, length))
        return STATUS_FAILED;
    if (m_flush)
        m_file.pointer->Flush();
    return STATUS_OK;
}

// 0x5a54c0
// Kind 1: the size, the command and the world's time.
int TCommCommandLog::recordCommand(void *command, int size, unsigned long time)
{
    if (!m_recording)
        return STATUS_NOT_RECORDING;
    int kind = 1;
    if (!writeBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    int status = recordSequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&size), 4)))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(static_cast<const char *>(command), size))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&time))
        return STATUS_FAILED;
    if (m_flush)
        m_file.pointer->Flush();
    return STATUS_OK;
}

// 0x5a56a0
// The next number, one byte, when entries are numbered.
int TCommCommandLog::recordSequence()
{
    if (m_sequenced != 0) {
        m_sequence++;
        if (!writeBytes(m_file.pointer, &m_sequence, 1))
            return STATUS_FAILED;
        if (m_flush)
            m_file.pointer->Flush();
    }
    return STATUS_OK;
}

// 0x5a57a0
// Kind 0: what checkSync reads back.
int TCommCommandLog::recordSync()
{
    if (!m_recording)
        return STATUS_NOT_RECORDING;
    int reserved1 = 0;
    int sumA = 0;
    int sumB = 0;
    int sumC = 0;
    int reserved2 = 0;
    g_baseGame->getChecksums(&sumA, &sumB, &sumC);
    unsigned int time = g_baseGame->world->m_worldTime;
    int kind = 0;
    if (!writeBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    int status = recordSequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&reserved1), 4)))
        return STATUS_FAILED;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&sumA), 4)))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&sumB))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&sumC))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&reserved2))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&time))
        return STATUS_FAILED;
    if (m_flush)
        m_file.pointer->Flush();
    return STATUS_OK;
}

// 0x5a5a70
// Kind 2: the time the turn took; every m_checkInterval turns a sync check
// follows. `time`, the world's, is kept and not written.
int TCommCommandLog::recordTurn(unsigned int elapsed, unsigned int time)
{
    if (!m_recording)
        return STATUS_NOT_RECORDING;
    int kind = 2;
    if (!writeBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    int status = recordSequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&elapsed), 4)))
        return STATUS_FAILED;
    m_lastElapsed = elapsed;
    m_time = time;
    if (--m_checkCountdown == 0) {
        status = recordSync();
        if (status != STATUS_OK)
            return status;
        m_checkCountdown = m_checkInterval;
    }
    if (m_flush)
        m_file.pointer->Flush();
    return STATUS_OK;
}

// 0x5a5c00
// Kind 3: x, y and the player's number.
int TCommCommandLog::recordView(float x, float y, WorldPlayerIndexIncludingGaia player)
{
    if (!m_recording)
        return STATUS_NOT_RECORDING;
    int kind = 3;
    if (!writeBytes(m_file.pointer, &kind, 4))
        return STATUS_FAILED;
    int status = recordSequence();
    if (status != STATUS_OK)
        return status;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&x), 4)))
        return STATUS_FAILED;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&y), 4)))
        return STATUS_FAILED;
    unsigned int number = player.raw();
    if (!m_file.pointer->Write(&number))
        return STATUS_FAILED;
    if (m_flush)
        m_file.pointer->Flush();
    return STATUS_OK;
}

// 0x5a5df0
Result TCommCommandLog::replayNext()
{
    if (m_replaying && isNextChapterKnown()) {
        RETURN_ON_FAILURE(m_file.pointer->Seek(m_nextChapter));
        return loadChapter(0);
    }
    return Result("", 0);
}

// 0x5a5f00
Result TCommCommandLog::replayPrevious()
{
    if (m_replaying && isPreviousChapterKnown()) {
        RETURN_ON_FAILURE(m_file.pointer->Seek(m_previousChapter));
        return loadChapter(1);
    }
    return Result("", 0);
}

// 0x5a6010
// What writeHeader wrote, at m_logStart (the file's first word); the
// file's second word is the first chapter's place. A log of a version
// other than 4 is read only with FORCEREPLAYLOAD. Kinds of game 2 and 3
// (of other versions) read an interval of their own and become 1 and 0.
// The chapters' places are gathered by following each chapter's word to
// the next. A failed read of the player or the visibility stops the
// recording, not the replay (as the executable does).
int TCommCommandLog::replayReadHeader()
{
    if (!m_file.pointer->Seek(0))
        return STATUS_FAILED;
    if (!readBytes(m_file.pointer, &m_logStart, 4))
        return STATUS_FAILED;
    if (m_logStart <= 0)
        return STATUS_FAILED;
    if (!FILE_OK(m_file.pointer->Read(static_cast<void *>(&m_nextChapter), 4)))
        return STATUS_FAILED;
    if (!m_file.pointer->Seek(m_logStart))
        return STATUS_FAILED;
    m_chapter = 0;
    m_chapterPosition = 0;
    m_previousChapter = 0;
    if (!m_file.pointer->Read(&m_version))
        return STATUS_FAILED;
    if (!s_forceReplayLoad.m_set && m_version != 4)
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&m_checkInterval))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&m_isMultiplayer))
        return STATUS_FAILED;
    int player;
    if (!m_file.pointer->Read(&player)) {
        stopRecord();
        return STATUS_FAILED;
    }
    m_recordedPlayerIndex = player;
    int visibility;
    if (!m_file.pointer->Read(&visibility)) {
        stopRecord();
        return STATUS_FAILED;
    }
    unk_0x34 = visibility;
    m_sequence = 0;
    if (!m_file.pointer->Read(&m_sequenced))
        return STATUS_FAILED;
    if (!m_file.pointer->Read(&m_chapterCount))
        return STATUS_FAILED;
    m_checkCountdown = m_checkInterval;
    if (m_isMultiplayer == 2) {
        m_isMultiplayer = 1;
        if (!m_file.pointer->Read(&m_checkCountdown))
            return STATUS_FAILED;
    } else if (m_isMultiplayer == 3) {
        m_isMultiplayer = 0;
        if (!m_file.pointer->Read(&m_checkCountdown))
            return STATUS_FAILED;
    }
    m_headerSize = static_cast<int>(m_file.pointer->m_position) - m_logStart;
    int position = static_cast<int>(m_file.pointer->m_position);
    m_chapters[0] = 0;
    m_chapterCount = 1;
    int next = m_nextChapter;
    while (next > 0) {
        if (m_chapterCount == m_capacity) {
            m_capacity += 10;
            int *grown = new int[m_capacity];
            for (int i = 0; i < m_chapterCount; i++)
                grown[i] = m_chapters[i];
            delete m_chapters;
            m_chapters = grown;
        }
        m_chapters[m_chapterCount] = next;
        m_chapterCount++;
        if (!m_file.pointer->Seek(next + sizeof(next)))
            break;
        if (!m_file.pointer->Read(&next))
            break;
    }
    if (!m_file.pointer->Seek(position))
        return STATUS_FAILED;
    return STATUS_OK;
}

// 0x5a6540
int TCommCommandLog::replaySequence()
{
    if (m_sequenced != 0) {
        m_sequence++;
        unsigned char sequence;
        if (!readBytes(m_file.pointer, &sequence, 1))
            return STATUS_FAILED;
        if (sequence != m_sequence)
            return STATUS_OUT_OF_SEQUENCE;
    }
    return STATUS_OK;
}

// 0x5a6630
// The chapter goes where the log is: its place written into the word of the
// chapter before (four bytes into it), then the world saved through an
// RgeFile of the log's path opened at its end, then the log opened again
// and the chapter's size written at its start, the size taken before the
// save; then the chapter is read back as a replay would (loadChapter).
// 0.95 (the array initialised `= {NULL}`; the file given as a
// one-element array,
// lever ag; two attempts, layout only): the calls, their arguments, the tests
// and the stores match the executable's in order. What differs: the
// executable lets go of the two files after the world's save by an
// out-of-line assignment of null to the counted pointer (0x46dd50, which
// refcounted.h does not have; see game/ui/multimediascreen.cpp), and keeps
// the results and the RgeFile in other frame slots (its frame is 4 bytes
// larger), which shifts every slot the score compares.
Result TCommCommandLog::saveChapter()
{
    if (!m_recording)
        return Result("", 0, "Not logging");
    m_nextChapter = static_cast<int>(m_file.pointer->m_position);
    RETURN_ON_FAILURE(m_file.pointer->Seek(m_chapterPosition + sizeof(int)));
    RETURN_ON_FAILURE(m_file.pointer->Write(&m_nextChapter));
    m_file = NULL;
    ref_ptr<RgeFile> file[1] = {NULL};
    RETURN_ON_FAILURE(RgeFile::openWriteAppend(file, m_path));
    RETURN_ON_FAILURE(file[0].pointer->seek(m_nextChapter));
    RETURN_ON_FAILURE(g_baseGame->world->writeChapter(file[0]));
    file[0] = NULL;
    m_file = NULL;
    RETURN_ON_FAILURE(g_fileSystem->OpenFile(&m_file, m_path, 0x300c));
    int size = static_cast<int>(m_file.pointer->m_size);
    RETURN_ON_FAILURE(m_file.pointer->Seek(m_nextChapter));
    Result written = m_file.pointer->Write(&size);
    if (written.failure) {
        stopRecord();
        return written;
    }
    written.inspected = true;
    RETURN_ON_FAILURE(m_file.pointer->Seek(m_nextChapter));
    return loadChapter(0);
}

// 0x5a6a30
// Defined here, where it lies (rgefile.h declares it): the handle moved to
// an offset from the file's start.
Result RgeFile::seek(int offset)
{
    if (_lseek(m_handle, offset, SEEK_SET) != offset)
        return Result("", 0, "seek failed");
    return Result("", 0);
}

// 0x5a6b00
// The file made anew, and the header written at its end.
int TCommCommandLog::startRecord(const FilePath &path)
{
    if (m_recording || m_replaying) {
        stopRecord();
        stopReplay();
    }
    m_file = NULL;
    Result created = g_fileSystem->OpenFile(&m_file, path.Resolve().cString(), 0x3008);
    if (!created || writeHeader() == 0) {
        stopRecord();
        return 0;
    }
    m_path = path;
    m_recording = true;
    m_time = 0;
    m_lastElapsed = 0;
    return 1;
}

// 0x5a6c60
int TCommCommandLog::startReplay(const FilePath &path)
{
    if (m_recording || m_replaying) {
        stopRecord();
        stopReplay();
    }
    m_file = NULL;
    static_cast<void>(static_cast<bool>(g_fileSystem->OpenFile(&m_file, path, 0x3004)));
    if (m_file.pointer == NULL) {
        stopReplay();
        return STATUS_FAILED;
    }
    int status = replayReadHeader();
    if (status != STATUS_OK) {
        stopReplay();
        return status;
    }
    m_path = path;
    m_replaying = true;
    m_time = 0;
    m_lastElapsed = 0;
    return STATUS_OK;
}

// 0x5a6db0
void TCommCommandLog::stopRecord()
{
    if (m_recording) {
        if (m_file.pointer != NULL) {
            static_cast<void>(static_cast<bool>(m_file.pointer->Seek(0)));
            static_cast<void>(FILE_OK(m_file.pointer->Write(static_cast<const void *>(&m_logStart), 4)));
            m_file = NULL;
        }
        m_recording = false;
    }
}

// 0x5a6e90
void TCommCommandLog::stopReplay()
{
    if (m_replaying) {
        if (m_file.pointer != NULL)
            m_file = NULL;
        m_replaying = false;
    }
}

// 0x5a6ec0
// At the file's end (its size, kept as m_logStart and written as its
// first word): the version, the interval of the sync checks, whether the
// options are of a multiplayer game, the viewed player, the options'
// visibility, whether entries are numbered (LC_SEQUENCE) and the number of
// chapters. A failure stops the recording, but for the numbering's.
int TCommCommandLog::writeHeader()
{
    int size = static_cast<int>(m_file.pointer->m_size);
    if (!m_file.pointer->Seek(0))
        return STATUS_FAILED;
    if (!writeBytes(m_file.pointer, &size, 4))
        return STATUS_FAILED;
    m_logStart = size;
    if (!m_file.pointer->Seek(size))
        return STATUS_FAILED;
    m_nextChapter = 0;
    m_version = 4;
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&m_version), 4))) {
        stopRecord();
        return STATUS_FAILED;
    }
    if (!FILE_OK(m_file.pointer->Write(static_cast<const void *>(&s_checkInterval), 4))) {
        stopRecord();
        return STATUS_FAILED;
    }
    m_isMultiplayer = g_game->getGameOptions().pointer->mMultiPlayerKind == 1;
    if (!m_file.pointer->Write(&m_isMultiplayer)) {
        stopRecord();
        return STATUS_FAILED;
    }
    m_recordedPlayerIndex = g_game->world.get() != NULL ? g_game->world.get()->m_localPlayerIndex : g_nullWorldPlayerIndex.m_value;
    int player = m_recordedPlayerIndex;
    if (!m_file.pointer->Write(&player)) {
        stopRecord();
        return STATUS_FAILED;
    }
    int visibility = g_game->getGameOptions().pointer->mVisibility;
    if (!m_file.pointer->Write(&visibility)) {
        stopRecord();
        return STATUS_FAILED;
    }
    m_sequence = 0;
    m_sequenced = s_lcSequence.m_set;
    if (!m_file.pointer->Write(&m_sequenced))
        return STATUS_FAILED;
    if (!m_file.pointer->Write(&m_chapterCount)) {
        stopRecord();
        return STATUS_FAILED;
    }
    m_checkCountdown = 500;
    m_checkInterval = 500;
    if (m_flush)
        m_file.pointer->Flush();
    m_headerSize = static_cast<int>(m_file.pointer->m_position) - m_logStart;
    return STATUS_OK;
}
