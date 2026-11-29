// multiplayersavegamefileextensions.h: the extensions of multiplayer saved
// games (".mgs", ".msx", ".msx2", ".aoe2mpgame") and of the temporary
// recordings of a multiplayer game (".tmsx", ".tmsx2", ".aoe2mptemp"), all
// in MP_SAVEGAMES.
//
// Original path: game/filetypes/savegame/multiplayersavegamefileextensions.cpp
// (the Definitive Edition's binary passes Game/FileTypes/SaveGame/
// MultiPlayerSaveGameFileExtensions.cpp). The class names are from RTTI.
// Reconstructed (multiplayersavegamefileextensions.cpp).

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/savegame/savegamefileextension.h"

class GameFileType;
class SaveGameFileHeader;

class MultiPlayerSaveGameFileExtension : public SaveGameFileExtension {
public:
    MultiPlayerSaveGameFileExtension(GameFileType *type, String extension, LocalizedString description); // 0x5e3610
    bool isMultiplayer() override;                                              // slot 4, 0x49b080: true
    // 0x5e3770: the information of a multiplayer saved game to write: as
    // SaveGameFileExtension's makeSaveInfo, the name with this extension in
    // its storage point, but the name changed to a free one when a file of
    // it is there already (FilePath::makeUnique); CommHandler's save calls
    // it. The name is ours.
    void makeUniqueSaveInfo(std::reference_wrapper<ref_ptr<SaveGameFileInfo> > file, String name,
                            const SaveGameFileHeader &settings);
};

// The unified multiplayer saved game: its dependencies are in the file.
class MultiPlayerSaveGameFileExtension_Aoe2MpGame : public MultiPlayerSaveGameFileExtension {
public:
    MultiPlayerSaveGameFileExtension_Aoe2MpGame(GameFileType *type);          // 0x5e39d0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e4150
};

class MultiPlayerSaveGameFileExtension_Mgs : public MultiPlayerSaveGameFileExtension {
public:
    MultiPlayerSaveGameFileExtension_Mgs(GameFileType *type);                 // 0x5e3aa0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e41b0
};

class MultiPlayerSaveGameFileExtension_Msx2 : public MultiPlayerSaveGameFileExtension {
public:
    MultiPlayerSaveGameFileExtension_Msx2(GameFileType *type);                // 0x5e3b70
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e3100
};

class MultiPlayerSaveGameFileExtension_Msx : public MultiPlayerSaveGameFileExtension {
public:
    MultiPlayerSaveGameFileExtension_Msx(GameFileType *type);                 // 0x5e3c40
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e42a0
};

// The temporary recordings: none of them can be read.
class SaveGameExtension_Aoe2MpTempSaveGame : public MultiPlayerSaveGameFileExtension {
public:
    SaveGameExtension_Aoe2MpTempSaveGame(GameFileType *type);                 // 0x5e3d10
    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;                       // 0x5e4030
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e43b0
};

class SaveGameExtension_Tmsx2 : public MultiPlayerSaveGameFileExtension {
public:
    SaveGameExtension_Tmsx2(GameFileType *type);                              // 0x5e3de0
    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;                       // 0x5e4090
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e3100
};

class SaveGameExtension_Tmsx : public MultiPlayerSaveGameFileExtension {
public:
    SaveGameExtension_Tmsx(GameFileType *type);                               // 0x5e3eb0
    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;                       // 0x5e40f0
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;  // 0x5e42a0
};
