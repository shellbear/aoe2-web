// commcommandlog.h: the log of the game's commands that recorded games and
// out-of-sync checks are made from (TCommCommandLog, the name of its
// options' category). Reconstructed (game/comm/commcommandlog.cpp).
//
// Original path: not known; game/comm/commcommandlog.h is provisional (the
// Definitive Edition's file is Game/Comm/CommCommandLog.cpp).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"

class CommandLine;
class TFile;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// The comm handler holds one (+0x9f4). It writes the commands of a game into
// a file (a recorded game) or reads them back from one. 0x70 bytes; no
// virtual functions, so RTTI does not name it: TCommCommandLog is its
// options' category. The names of its functions are ours, chosen to sort
// as the functions lie (the compiler emits a file's functions in the order
// of their decorated names).
//
// The file: a saved game, then from m_logStart the log's header (the
// version 4, the interval of the sync checks, the kind of game, the viewed
// player, the visibility, whether entries carry a sequence number, the
// number of chapters), then the entries, each its kind (0 a sync check, 1 a
// command, 2 a turn, 3 the view, 4 a chat line), its sequence number when
// sequenced, and its values. The file's first word is m_logStart, its second
// the place of the first chapter: a chapter is a saved game written into
// the log (saveChapter) followed by the place of the next one.
class TCommCommandLog {
public:
    // What the functions return. The names are ours.
    enum Status {
        STATUS_FAILED = -1,         // a read, a write or a seek failed
        STATUS_OK = 1,
        STATUS_OUT_OF_SEQUENCE = 2, // replaySequence: not the next number
        STATUS_OUT_OF_SYNC = 3,     // checkSync: a sum or the time differs
        STATUS_OTHER_ENTRY = 4,     // the next entry is of another kind (the file goes back)
        STATUS_NOT_REPLAYING = 6,
        STATUS_NOT_RECORDING = 7,
    };

    // Neither recording nor replaying, with a buffer of ten numbers
    // (0x5a3ee0).
    TCommCommandLog();
    // Closes the file either way, and frees the buffer (0x5a4000).
    ~TCommCommandLog();

    // While replaying, a sync check read and compared with the game's sums
    // (BaseGame's 0x53f4f0) and the world's time with `elapsed` added
    // (0x5a40b0); IGNORE_REPLAY_DESYNC lets them differ.
    int checkSync(unsigned int elapsed);
    // While replaying, the next entry when it is of its kind: a chat line
    // into a buffer with its sender (0x5a4400), a command with its size,
    // made with malloc (0x5a4610), a turn's time (0x5a4820: every
    // m_checkInterval turns a sync check follows), the view's place and its
    // player (0x5a4a00).
    int getChat(char *text, CommPlayerIndexIncludingGaia *from);
    int getCommand(void **command, int *size);
    int getTurn(unsigned int *time);
    int getView(float *x, float *y, int *player);
    // Closes the file either way and starts again from nothing (0x5a4c10;
    // the main menu's constructor calls it).
    void init();
    // The file's path (0x5c1e30: an inline function the compiler kept out
    // of line, among the Steam statistics' code; the game's restart, Game's
    // command 0x17a8, calls it).
    FilePath getPath() const { return m_path; }
    // Whether a chapter follows the one replayed (0x5a4c70), and whether
    // one is before it (0x5a4c80).
    int isNextChapterKnown();
    int isPreviousChapterKnown();
    // The game restored from the chapter at m_nextChapter, and the log
    // read on from behind it (0x5a4c90): the next chapter, or with
    // `backward` the one m_chapter goes back to. Recording or replaying.
    Result loadChapter(int backward);
    // While recording, an entry written: a chat line (0x5a52f0; `unk` is
    // written after the kind's number), a command (0x5a54c0), the sequence
    // number of the next entry (0x5a56a0), a sync check (0x5a57a0), a turn
    // (0x5a5a70: every m_checkInterval turns a sync check follows), the view
    // (0x5a5c00).
    int recordChat(const char *text, int unk);
    int recordCommand(void *command, int size, unsigned long time);
    int recordSequence();
    int recordSync();
    int recordTurn(unsigned int elapsed, unsigned int time);
    int recordView(float x, float y, WorldPlayerIndexIncludingGaia player);
    // While replaying, the game moved to the next chapter (0x5a5df0) or
    // the previous one (0x5a5f00).
    Result replayNext();
    Result replayPrevious();
    // The log's header read and the chapters' places gathered (0x5a6010);
    // FORCEREPLAYLOAD reads a log of another version.
    int replayReadHeader();
    // While replaying, the next entry's sequence number read and checked
    // (0x5a6540): 2 when it is not the next one.
    int replaySequence();
    // While recording, the game saved as a chapter into the log, and read
    // back from it (0x5a6630).
    Result saveChapter();
    // The recording started on a file of a path (0x5a6b00, the world's save
    // of a recorded game's file); 0 when it could not be.
    int startRecord(const FilePath &path);
    // The replay started on a file of a path (0x5a6c60, the world's load
    // of a saved game with its replay flag; a recording or replay going on
    // is ended first); 1 when it was.
    int startReplay(const FilePath &path);
    // Ends the recording: the count at +0x40 goes to the file's start and
    // the file is let go (0x5a6db0).
    void stopRecord();
    // Ends the replay: the file is let go (0x5a6e90).
    void stopReplay();
    // The log's header written at the file's end (0x5a6ec0).
    int writeHeader();

    bool m_recording;           // +0x0, a game is being written to m_file
    // +0x1, a recorded game is being read from m_file. While it is, the
    // game's update does not wait for the tick's time to be over
    // (Game::update reads the comm handler's +0x9f5).
    bool m_replaying;
    FilePath m_path;            // +0x4
    ref_ptr<TFile> m_file;      // +0x14
    int m_checkCountdown;       // +0x18, turns to the next sync check
    int m_checkInterval;        // +0x1c, turns between sync checks (500)
    unsigned char m_sequence;   // +0x20, the last entry's sequence number
    int m_sequenced;            // +0x24, entries carry a number (LC_SEQUENCE)
    int m_version;               // +0x28, the log's version (4)
    int m_isMultiplayer;               // +0x2c, the options' kind of game is 1 (a multiplayer game)
    int m_viewLock;               // +0x30
    int unk_0x34;               // +0x34, the options' visibility, read back
    int m_recordedPlayerIndex;               // +0x38, the viewed player's place
    int m_replaySpeed;               // +0x3c
    int m_logStart;             // +0x40, where the log starts: the file's first word
    int m_headerSize;           // +0x44, of the log's header
    bool m_flush;               // +0x48, the file flushed after each entry
    int m_time;                 // +0x4c, the turns' times added up
    int m_lastElapsed;          // +0x50, the last turn's time
    unsigned int m_capacity;    // +0x54, of m_chapters
    int m_chapterCount;         // +0x58
    // +0x5c, the chapters' places, made with new[] and freed with a scalar
    // delete of 4 bytes (as the executable does).
    int *m_chapters;
    int m_chapter;              // +0x60, the chapter replayed
    int m_chapterPosition;      // +0x64, its place
    int m_previousChapter;      // +0x68, the place of the one before, 0 for none
    int m_nextChapter;          // +0x6c, the place of the next one, 0 for none
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TCommCommandLog, m_replaying) == 0x1, "");
static_assert(offsetof(TCommCommandLog, m_path) == 0x4, "");
static_assert(offsetof(TCommCommandLog, m_file) == 0x14, "");
static_assert(offsetof(TCommCommandLog, m_sequence) == 0x20, "");
static_assert(offsetof(TCommCommandLog, m_version) == 0x28, "");
static_assert(offsetof(TCommCommandLog, m_recordedPlayerIndex) == 0x38, "");
static_assert(offsetof(TCommCommandLog, m_logStart) == 0x40, "");
static_assert(offsetof(TCommCommandLog, m_flush) == 0x48, "");
static_assert(offsetof(TCommCommandLog, m_capacity) == 0x54, "");
static_assert(offsetof(TCommCommandLog, m_chapters) == 0x5c, "");
static_assert(offsetof(TCommCommandLog, m_nextChapter) == 0x6c, "");
static_assert(sizeof(TCommCommandLog) == 0x70, "");
#endif

// Adds the category of the command log's options to the command line
// (0x5a4c50).
void installCommandLogOptions(CommandLine *commandLine);
