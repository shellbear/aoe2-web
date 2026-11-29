// savegamefileinfo.cpp: a saved game's info (SaveGameFileInfo, declared in
// game/filetypes/gamefiletype.h): the constructor (0x5e7420), the
// destructor (0x5e76d0 is the deleting one, the compiler's), slot 2
// (0x5e77a0), the extension's getter (0x5e77d0), the opening for reading
// (0x5e77e0) and slot 3, the opening for writing (0x5e7980).
//
// Original path: not known; game/filetypes/savegame/savegamefileinfo.cpp is
// provisional, after the class (RTTI). The code lies among the saved games'
// files, after the headers' (0x5e60b0 on) and in front of the single player
// saved games' kind (0x5e7d90). In front of the constructor, 0x5e7160; behind
// GameFileInfo's destructor's copy the compiler kept (0x5e7640).
//
// Written here too: the header's write (0x5e7160, the first function of
// this span, SaveGameFileHeader's: savegamefileheader.h).

#include "game/filetypes/gamefiletype.h"

#include <array>
#include <utility>
#include <vector>

#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/savegamefileheader.h"
#include "game/settings/gameoptions.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "game/settings/gameoptionsplayer.h"
#include "keptoutofline.h"

// The extension a kind's extension is known to be (the template
// singleplayersavegamefiletype.cpp writes: every instance is the same code,
// folded at 0x426d40).
template <class T, class U>
T *extensionCast(U *extension);

template <class T, class U>
T *extensionCast(U *extension)
{
    return static_cast<T *>(extension);
}

#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// The game options written by their own writer (0x5a06e0,
// game/comm/commpregamehoststate.cpp, which no header declares yet).
Result SWrite(const char *file, int line, const char *expression, Stream *stream, GameOptions *value);

// The saved games' version and format the header writes (0x9ca4b4 and
// 0x9ca4c4; the names are the texts of the writes).
static const char SAVE_VERSION[8] = "VER 9.4";
static const float CURRENT_SAVE_GAME_VERSION = 12.5f;

// 0x5e7160
// The version is written through the writer of an eight chars' text
// (0x5e5f40, savegamefileheader.cpp: each char in turn, the first failure
// handed on).
Result SaveGameFileHeader::write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "SAVE_VERSION", stream, &SAVE_VERSION));
    RESULT_CHECK(SWrite("", 0, "CURRENT_SAVE_GAME_VERSION", stream, &CURRENT_SAVE_GAME_VERSION));
    RESULT_CHECK(SWrite("", 0, "*mrefGameOptions", stream, m_gameOptions.pointer));
    RESULT_CHECK(SWrite("", 0, "mSaveGameName", stream, &m_saveGameName));
    RESULT_CHECK(SWrite("", 0, "mRandomSeed", stream, &m_randomSeed));
    return Result("", 0);
}

// 0x5e7420
SaveGameFileInfo::SaveGameFileInfo(ref_ptr<GameFileExtension> extension, FilePath path,
                                   std::vector<ref_ptr<DlcPackage>> packages, TFileDetails details,
                                   const SaveGameFileHeader &header)
    : GameFileInfo(std::move(packages), std::move(path), extension, details), m_header(header)
{
}

// 0x5e7640
// GameFileInfo's destructor, the compiler's, kept out of line for the
// constructor's unwinding.
KEPT_OUT_OF_LINE_CALLED(GameFileInfo::~GameFileInfo);

// 0x5e76d0 (deleting)
// The compiler's destructor (not declared), the header's and GameFileInfo's
// expanded in it.
KEPT_OUT_OF_LINE_CALLED(SaveGameFileInfo::~SaveGameFileInfo);

// 0x5e77a0
void SaveGameFileInfo::getDetails(std::vector<std::pair<String, String>> *details)
{
    GameFileInfo::getDetails(details);
    if (!m_header.m_optionsNotSaved)
        m_header.getDetails(details);
}

// 0x5e77d0
SaveGameFileExtension *SaveGameFileInfo::getSaveGameExtension()
{
    return extensionCast<SaveGameFileExtension>(m_extension.pointer);
}

// 0x5e77e0
// The file opened for reading at the info's path through its extension,
// read to the end of the header; the info the extension makes of it again
// is let go.
Result SaveGameFileInfo::openForReading(ref_ptr<RgeFile> *file)
{
    ref_ptr<GameFileInfo> info;
    RESULT_CHECK(getSaveGameExtension()->openSavedGame(m_path, &info, file));
    return Result("", 0);
}

// 0x5e7980
// The file opened for writing at the info's path, then, through a stream
// of its bytes as they are (mode 1), two zeros ("pos") for a recording or a
// multiplayer save (the extension's kind 2 or 3), and the header through
// the compressor (the stream's mode set to 0 first, as the
// executable's store at 0x5e7c61 does); the file is handed back only
// when all went well.
// Same 0.64: the calls, their arguments and the writes are the
// executable's, in order (open, the extension's kind, the two zeros for
// kinds 2 and 3, the header, the file stored); the executable destroys the
// results out of line (0x42bab0, and the stream once, 0x500560) where this
// build expands them, which makes it a third longer. One attempt; left
// (the bytes written match).
Result SaveGameFileInfo::openForWriting(ref_ptr<RgeFile> *file)
{
    ref_ptr<RgeFile> opened;
    RESULT_CHECK(RgeFile::openWrite(&opened, m_path));
    RgeStream stream(opened, 1);
    int kind = getSaveGameExtension()->getSaveFileType();
    std::array<int, 2> positioned = {2, 3};
    for (std::array<int, 2>::iterator it = positioned.begin(); it != positioned.end(); ++it) {
        if (kind == *it) {
            int pos = 0;
            RESULT_CHECK(SWrite("", 0, "pos", &stream, &pos));
            RESULT_CHECK(SWrite("", 0, "pos", &stream, &pos));
            break;
        }
    }
    stream.m_mode = 0;
    RESULT_CHECK(m_header.write(&stream));
    *file = opened;
    return Result("", 0);
}
