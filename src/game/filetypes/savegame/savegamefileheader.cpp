// savegamefileheader.cpp: the header of a saved game (savegamefileheader.h):
// the constructor (0x5e60b0, in the saved games' code; the destructor is
// the compiler's, implicit, savegamefileheader.h), the details (0x5e6620) and the read
// (0x5e6730) with the readers it uses (0x5e5ca0 to 0x5e6140), the writer of
// the version's text (0x5e5f40, 0x5e62d0) and the extension search's
// instance for the saved games' extensions (0x5e6460). The write is
// savegamefileinfo.cpp's (0x5e7160). The executable's copy of the String's
// reader (0x5e5e70) lies here too; it is written where it is declared.

#include "game/filetypes/savegame/savegamefileheader.h"

#include <stdlib.h>
#include <string.h>

#include <array>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/guid.h"
#include "engine/core/mainthread.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "game/settings/settingsexchange.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "game/settings/gameoptions.h"

// 0x41d480 (static initialiser 324)
// The label of the saved game's name in its details (0xaadaf4, made by the
// static initialiser 324, 0x41d480).
static LocalizedString s_gameTitleLabel("IDS_MP_GAME_FIELD_GAME_TITLE");

#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// The versions' texts a saved game may have (0x9ca4b4, the save's own, and
// 0x9ca4bc, the header's first), and the list of them the read accepts
// (0xaf2728, made by the static initialiser 325, 0x41d4e0).
static const char s_saveVersion[8] = "VER 9.4";
static const char s_firstVersion[8] = "VER 9.3";
// 0x41d4e0 (static initialiser 325)
// Same 0.76: the executable reads the two versions' bytes from the arrays
// (four loads), ours takes them as one constant; not const, the arrays give
// 0.44 (TODO(decomp)).
static std::vector<std::array<char, 8> > s_knownVersions = {
    {{s_saveVersion[0], s_saveVersion[1], s_saveVersion[2], s_saveVersion[3], s_saveVersion[4],
      s_saveVersion[5], s_saveVersion[6], s_saveVersion[7]}},
    {{s_firstVersion[0], s_firstVersion[1], s_firstVersion[2], s_firstVersion[3], s_firstVersion[4],
      s_firstVersion[5], s_firstVersion[6], s_firstVersion[7]}}};

// The text of a localized string (gamefileextension.cpp's helper). Inline.
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x5e5ca0
// Whether a known version is the header's text (its eight bytes).
// 0.885: the executable keeps a stack cookie (a
// local copy whose address it took, gone in its code); the known version
// copied into a local brings the cookie, but this build keeps the copy on
// the stack (the header's copied instead: the same 0.885; a one-element
// array of the pointer: no cookie). Two attempts; left.
static bool isVersion(const std::array<char, 8> &known, const SaveGameFileHeader *header)
{
    std::array<char, 8> version = known;
    return memcmp(version.data(), header->m_gameVersion, 8) == 0;
}

static Result readVersionText(Stream *stream, char (*text)[8]);

// 0x5e5cf0
// The version's text through its reader (the instance of SRead for an
// array of eight chars; the result handed on as the caller's). The game
// options' read calls it too (game/settings/gameoptions.cpp declares it).
Result SRead(const char *file, int line, const char *expression, Stream *stream, char (*text)[8])
{
    Result result = PassOn(readVersionText(stream, text));
    return result;
}

// 0x5e5db0
// A Guid through its reader (StreamSerializer<Guid>, 0x56ea00).
static Result SRead(const char *file, int line, const char *expression, Stream *stream, Guid *value)
{
    Result result = PassOn(StreamSerializer<Guid>::Read(stream, value));
    return result;
}

static Result writeVersionText(Stream *stream, const char (*text)[8]);

// 0x5e5f40
// The version's text through its writer (the result handed on as the
// caller's), as SRead's (0x5e5cf0).
Result SWrite(const char *file, int line, const char *expression, Stream *stream, const char (*text)[8])
{
    return PassOn(writeVersionText(stream, text));
}

// 0x5e60b0
// The version text is copied as two words from a constant ("VER 9.3",
// 0x9ca4bc).
SaveGameFileHeader::SaveGameFileHeader() : m_saveVersion(12.5f), m_randomSeed(0), m_optionsNotSaved(true)
{
    memcpy(m_gameVersion, s_firstVersion, sizeof(m_gameVersion));
}

// 0x5e6140
// Each char in turn; the first failure ends it.
static Result readVersionText(Stream *stream, char (*text)[8])
{
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SRead("", 0, "& ((*pA)[ i ])", stream, &(*text)[i]));
    return Result("", 0);
}

// 0x5e62d0
// Each char in turn; the first failure ends it (readVersionText's write).
static Result writeVersionText(Stream *stream, const char (*text)[8])
{
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SWrite("", 0, "a[ i ]", stream, &(*text)[i]));
    return Result("", 0);
}

// 0x5e6460
// Same 0.885, as the scenarios' instance (0x5ea5b0, 0.87): the same calls
// and stores; the checked result and the found extension lie in other
// frame slots (the template's, gamefiletype.h, which both share).
template
Result GameFileType::FindExtension<SaveGameFileExtension>(const String &text,
                                                          ref_ptr<SaveGameFileExtension> *extension);

// 0x5e6620
// The game options' details, then the saved game's name when it has one
// (through addDetail, engine/core/mainthread.h).
void SaveGameFileHeader::getDetails(std::vector<std::pair<String, String>> *details)
{
    m_gameOptions.pointer->getDetails(details);
    if (m_saveGameName.Length() > 0)
        addDetail(*details, String(localizedText(s_gameTitleLabel)), String(m_saveGameName));
}

// 0x5e6730
// 0.691 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// The version's text (one of the known ones, or "Invalid save game file
// version") and the format's version (from 0 to 12.5, or "Invalid save
// game version %f"). Before 12.35 the file holds no options: they are made
// of the extension's packages (a single player kind's extension, else a
// multiplayer one's: "Invalid file extension"), of the kind 0 or 1 as the
// extension's was found, and the header keeps m_optionsNotSaved set; from 12.35 the
// options are read (GameOptions::readNew, made valid) and m_optionsNotSaved is
// cleared. A format before 12.37 ends there. 12.37 has a GUID the read
// drops; from 12.37 the save's name follows; before 12.38 a date and a
// checksum the read drops; then the random seed. SaveGameFileHeader::write writes
// the 12.5 form: the texts, the options, the name and the seed.
// Same 0.68: the reads, their texts, the version tests and the stores are
// the executable's, in order; the executable destroys the checked results
// out of line (0x42bab0) and shares the failures' returns, where this build
// expands each (as openForWriting, savegamefileinfo.cpp). The String's
// reader is the executable's copy at 0x5e5e70 (defined in
// gameoptionsplayer.cpp), the extension search the template's instance at
// 0x5e6460 (gamefiletype.h). Two attempts; left.
// Causes in order: (1) the prologue and the known
// versions' search: the executable keeps `this` and the iterator in frame
// slots and reloads them, this build keeps them in registers (register
// choice); (2) the dependencies' vector (std::vector<ref_ptr<DlcPackage>>)
// destroyed with _Tidy expanded at both its exits there (the loop releasing
// each package and the sized delete), called here (the inlining budget; no
// header forces the call); (3) the success's constructor (0x4327c0) called
// there, expanded here. Not tried further.
Result SaveGameFileHeader::read(const String &extension, Stream *stream)
{
    RESULT_CHECK(SRead("", 0, "& mGameVersion", stream, &m_gameVersion));
    RESULT_CHECK(SRead("", 0, "& mSaveGameVersion", stream, &m_saveVersion));
    std::vector<std::array<char, 8> >::iterator known = s_knownVersions.begin();
    for (; known != s_knownVersions.end(); ++known) {
        if (isVersion(*known, this))
            break;
    }
    if (s_knownVersions.end() == known)
        return Result("", 0, "Invalid save game file version");
    if (m_saveVersion < 0.0f || m_saveVersion > 12.5f)
        return Result(0, "", 0, "Invalid save game version %f", (double)m_saveVersion);
    if (m_saveVersion < 12.35f) {
        ref_ptr<SaveGameFileExtension> found;
        int kind = 0;
        Result result = g_singlePlayerSaveGameFileType.pointer->FindExtension(extension, &found);
        if (!result) {
            kind = 1;
            result = g_multiPlayerSaveGameFileType.pointer->FindExtension(extension, &found);
            if (!result)
                return Result("", 0, "Invalid file extension");
        }
        std::vector<ref_ptr<DlcPackage> > dependencies;
        RESULT_CHECK(found.pointer->resolveDependencies(&dependencies));
        ref_ptr<DlcOptions> dlcOptions;
        RESULT_CHECK(DlcOptions::createFromPackages(dependencies, &dlcOptions));
        m_gameOptions = new GameOptions(kind, ref_ptr<const DlcOptions>(dlcOptions.pointer), NULL);
        m_optionsNotSaved = true;
    } else {
        RESULT_CHECK(GameOptions::readNew(&m_gameOptions, stream, true));
        m_optionsNotSaved = false;
    }
    if (m_saveVersion >= 12.37f) {
        if (m_saveVersion < 12.38f) {
            Guid guid;
            RESULT_CHECK(SRead("", 0, "& guid", stream, &guid));
        }
        RESULT_CHECK(SRead("", 0, "& mSaveGameName", stream, &m_saveGameName));
        if (m_saveVersion < 12.38f) {
            String dateTime;
            RESULT_CHECK(SRead("", 0, "& dateTime", stream, &dateTime));
            unsigned int saveGameChecksum;
            RESULT_CHECK(SRead("", 0, "& saveGameChecksum", stream, &saveGameChecksum));
        }
        RESULT_CHECK(SRead("", 0, "& mRandomSeed", stream, &m_randomSeed));
    }
    return Result("", 0);
}
