// savegamefileheader.h: the header of a saved game (SaveGameFileHeader: no virtual
// table, so no class name; the Definitive Edition's binary passes
// Game/FileTypes/SaveGame/SaveGameFileHeader.cpp for the same header, whose
// read names its first member mGameVersion): the game's version text, the
// version of the saved game's format, the game's options and seed. The
// comm handler makes one of the game it runs (CommHandler::createSaveGameHeader);
// a saved game's info keeps a copy (SaveGameFileInfo, +0x50).
//
// Original path: not known; game/filetypes/savegame/savegamefileheader.h is
// provisional (after the Definitive Edition's file). The constructor lies in
// the saved games' code (0x5e60b0, savegamefileheader.cpp); the destructor
// is the compiler's (0x57d280, the copy kept in the comm handler's file;
// most callers expand it). The type keeps its placeholder name: the
// header's class name is not known.

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class GameOptions;
class Stream;

// 0x5e5f40: an eight chars' version text written through its writer (each
// char in turn, the first failure handed on: 0x5e62d0, in
// savegamefileheader.cpp); the header's write writes SAVE_VERSION with it.
Result SWrite(const char *file, int line, const char *expression, Stream *stream, const char (*text)[8]);

class SaveGameFileHeader {
public:
    // "VER 9.3", the format 12.5, no options, an empty text, the seed 0 and
    // m_optionsNotSaved set.
    SaveGameFileHeader();                      // 0x5e60b0
    // The destructor is the compiler's, implicit: most callers expand it,
    // and 0x57d280 is its copy kept out of line (in the comm handler's
    // file's span) where the compiler calls it. Measured: the
    // declared one against the implicit one over the tree: 6 functions
    // raised (BaseWorld::autoSave 0.79 to 0.89, GameScreen's save lambda
    // 0.75 to 0.82), CommHandler::saveMultiplayerGame lowered 0.84 to 0.81
    // by its frame's offsets only.
    // 0x5e6620: the header's details added to a saved game's
    // (SaveGameFileInfo's slot 2): the options', then the name's.
    void getDetails(std::vector<std::pair<String, String>> *details);
    // 0x5e7160: the header written to a stream: the save version
    // ("VER 9.4", SAVE_VERSION, not the header's own), the format
    // (CURRENT_SAVE_GAME_VERSION, 12.5), the game options, the save's name
    // and the random seed. The first failure is handed on.
    Result write(Stream *stream);
    // 0x5e6730: the header read from a stream, what write writes, with the
    // forms of older saves (savegamefileheader.cpp says which); `extension`
    // is the text of the file's extension, which finds an old save's
    // packages.
    Result read(const String &extension, Stream *stream);

    char m_gameVersion[8];              // +0x0, "VER 9.3"
    float m_saveVersion;                // +0x8, 12.5
    ref_ptr<GameOptions> m_gameOptions;       // +0xc, the game options
    String m_saveGameName;                    // +0x10
    unsigned int m_randomSeed;              // +0x1c, the random seed
    bool m_optionsNotSaved;                      // +0x20, true at first
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SaveGameFileHeader, m_saveVersion) == 0x8, "");
static_assert(offsetof(SaveGameFileHeader, m_gameOptions) == 0xc, "");
static_assert(offsetof(SaveGameFileHeader, m_saveGameName) == 0x10, "");
static_assert(offsetof(SaveGameFileHeader, m_randomSeed) == 0x1c, "");
static_assert(offsetof(SaveGameFileHeader, m_optionsNotSaved) == 0x20, "");
static_assert(sizeof(SaveGameFileHeader) == 0x24, "");
#endif
