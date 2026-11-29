// savegamefileextension.h: the extensions of saved and recorded games. Each
// says where its files are (SAVEGAMES or MP_SAVEGAMES) and three numbers:
// whether its files are saved games (1) or recordings (0) and two more
// (single player saves 0 and 0, recordings 0 and 2, multiplayer saves 1 and
// 1).
//
// Original path: game/filetypes/savegame/savegamefileextension.cpp (the
// Definitive Edition's binary passes Game/FileTypes/SaveGame/
// SaveGameFileExtension.cpp). The class name is from RTTI. Partly
// reconstructed (savegamefileextension.cpp says what).

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/gamefileextension.h"

class GameFileType;
class RgeFile;
class SaveGameFileInfo;
class SaveGameFileHeader;

class SaveGameFileExtension : public GameFileExtension {
public:
    SaveGameFileExtension(GameFileType *type, String extension, LocalizedString description, StoragePoint point,
                          int m_isMultiplayer, int m_isSavedGame, int m_saveFileType);            // 0x5e4d60

    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;                       // slot 2, 0x5e4ee0
    bool isSavedGame() override;                                                // slot 3, 0x5e4ed0
    // The game's data packages a file of this extension needs.
    virtual Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) = 0;  // slot 5
    // Slot 6 (0x5e5080): a saved game's file opened for reading at a path:
    // the file system's details of it, the file, a recording's two
    // positions, the header; its info (a SaveGameFileInfo) into *info and
    // the file, read to the end of the header, into *file.
    virtual Result openSavedGame(const FilePath &path, ref_ptr<GameFileInfo> *info, ref_ptr<RgeFile> *file);

    // 0x5e5670: the information of a saved game to write: the name with
    // this extension in its storage point, the packages the header's game
    // options use and the header (the game's save and autosave call it).
    // The info comes back through a std::reference_wrapper, passed by value
    // (the callers build it in place on the stack, as for TShape::LoadShared).
    // The name is ours.
    void makeSaveInfo(std::reference_wrapper<ref_ptr<SaveGameFileInfo> > file, String name,
                      const SaveGameFileHeader &settings);                             // 0x5e5670
    // 0x5e5650: the kind of saved game (+0x48: 1 multiplayer, 2 a
    // recording; the world's save asks for it).
    int getSaveFileType();
    // 0x5e5660: whether the saved game is a single player game's (+0x44
    // is 0; the multiplayer saves' extensions have 1). Game::loadGame
    // asks for it.
    bool isSinglePlayer();

    int m_isSavedGame;   // +0x40, 1 for saved games, 0 for recordings
    int m_isMultiplayer;   // +0x44, 0 for a single player game's saves, 1 for a multiplayer one's
    int m_saveFileType;   // +0x48
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SaveGameFileExtension, m_isSavedGame) == 0x40, "");
static_assert(sizeof(SaveGameFileExtension) == 0x4c, "");
#endif
