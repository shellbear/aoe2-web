// randommapfile.h: the kind of file of the random map scripts. Its
// extensions are ".rms" (the default one), ".rms2", ".def" and ".inc"
// (randommapfileextension.h).
//
// Original path: game/filetypes/randommap/randommapfile.cpp (the Definitive
// Edition's binary passes Game/FileTypes/RandomMap/RandomMapFile.cpp). The
// class name is from RTTI. Partly reconstructed: the constructor
// (randommapfile.cpp).

#pragma once

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "game/filetypes/gamefiletype.h"

class RandomMapFileType : public GameFileType {
public:
    // Makes its four extensions. (The deleting destructor, 0x5e1d10, is the
    // compiler's; the linker folded SaveGameFileType's and
    // ScenarioFileType's to it.)
    RandomMapFileType();                                // 0x5e1aa0

    // 0x5e1ef0: the random map files of a kind (the setup screen asks for
    // 3), each with the scenario it plays (none for most), from the
    // packages whose subscription state is at least the same number.
    std::vector<std::pair<ref_ptr<GameFileInfo>, ref_ptr<GameFileInfo>>> findMapsWithScenarios(int kind);
    // 0x5e21e0: the file of a script of the content by its name ("Empty
    // rms script name" for none; "No such map script" when no extension
    // finds it).
    Result findScriptFile(const DlcOptions *options, const char *name, FilePath *path);
};

// 0x5e24f0: the script of a name with one extension of the kind (__cdecl;
// the name is ours).
Result findScriptInExtension(const DlcOptions *options, const char *name, FilePath *path,
                             const ref_ptr<GameFileExtension> &extension);

// The kind (0xaf2720), made by Engine::create.
extern ref_ptr<RandomMapFileType> g_randomMapFileType;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RandomMapFileType) == 0x34, "");
#endif
