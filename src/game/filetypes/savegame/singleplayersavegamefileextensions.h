// singleplayersavegamefileextensions.h: the extensions of single player
// saved games: ".gam", ".gax", ".gax2" and ".aoe2spgame".
//
// Original path: game/filetypes/savegame/singleplayersavegamefileextensions.cpp
// (the Definitive Edition's binary passes Game/FileTypes/SaveGame/
// SinglePlayerSaveGameFileExtensions.cpp). The class names are from RTTI.

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"

class GameFileType;

// The unified single player saved game: its dependencies are in the file.
class SaveGameExtension_Aoe2SpGame : public SinglePlayerSaveGameFileExtension {
public:
    SaveGameExtension_Aoe2SpGame(GameFileType *type);                         // 0x5e58c0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e5c40
};

class SaveGameExtension_Gam : public SinglePlayerSaveGameFileExtension {
public:
    SaveGameExtension_Gam(GameFileType *type);                                // 0x5e59a0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e41b0
};

class SaveGameExtension_Gax2 : public SinglePlayerSaveGameFileExtension {
public:
    SaveGameExtension_Gax2(GameFileType *type);                               // 0x5e5a80
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e3100
};

class SaveGameExtension_Gax : public SinglePlayerSaveGameFileExtension {
public:
    SaveGameExtension_Gax(GameFileType *type);                                // 0x5e5b60
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e42a0
};
