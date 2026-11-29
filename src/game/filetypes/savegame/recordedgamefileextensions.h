// recordedgamefileextensions.h: the extensions of recorded games: ".mgx",
// ".mgx2" and ".aoe2record".
//
// Original path: game/filetypes/savegame/recordedgamefileextensions.cpp (the
// Definitive Edition's binary passes Game/FileTypes/SaveGame/
// RecordedGameFileExtensions.cpp). The class names are from RTTI.

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"

class GameFileType;

class SaveGameExtensionRecordedGame : public SinglePlayerSaveGameFileExtension {
public:
    SaveGameExtensionRecordedGame(GameFileType *type, String extension, LocalizedString description); // 0x5e4890
    bool isMultiplayer() override;                                              // slot 4, 0x49b080: true
};

// The unified recording: its dependencies are in the file.
class SaveGameExtension_Aoe2SpRecord : public SaveGameExtensionRecordedGame {
public:
    SaveGameExtension_Aoe2SpRecord(GameFileType *type);                       // 0x5e49e0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e4d00
};

class SaveGameExtension_Mgx2 : public SaveGameExtensionRecordedGame {
public:
    SaveGameExtension_Mgx2(GameFileType *type);                               // 0x5e4ab0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e3100
};

class SaveGameExtension_Mgx : public SaveGameExtensionRecordedGame {
public:
    SaveGameExtension_Mgx(GameFileType *type);                                // 0x5e4b80
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e42a0
};
