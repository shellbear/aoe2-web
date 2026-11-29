// singleplayersavegamefiletype.h: the kind of file of single player saved
// games and recordings, and the base of their extensions (all in
// SAVEGAMES). The extensions are singleplayersavegamefileextensions.h's
// (".gam", ".gax", ".gax2", ".aoe2spgame", the default one) and
// recordedgamefileextensions.h's (".mgx", ".mgx2", ".aoe2record").
//
// Original path: not known; game/filetypes/savegame/
// singleplayersavegamefiletype.cpp after its class (RTTI). The extensions'
// base lies in the same file as the kind (its constructor at 0x5e7d90, in
// front of the kind's). Partly reconstructed: the constructors
// (singleplayersavegamefiletype.cpp).

#pragma once

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/savegamefiletype.h"

class GameFileType;
class SaveGameExtension_Aoe2SpRecord;

class SinglePlayerSaveGameFileExtension : public SaveGameFileExtension {
public:
    SinglePlayerSaveGameFileExtension(GameFileType *type, String extension, LocalizedString description,
                                      int unk_0x40, int unk_0x48);  // 0x5e7d90

    int unk_0x4c;   // +0x4c, not set by the constructor
};

class SinglePlayerSaveGameFileType : public SaveGameFileType {
public:
    // Makes its seven extensions. (The deleting destructor, 0x5e8170, is
    // the compiler's.)
    SinglePlayerSaveGameFileType();                                 // 0x5e7ef0
    // The extension new saved games get (the kind's default one).
    SaveGameFileExtension *getDefaultSaveExtension();               // 0x5e81d0
    // The extension of new recorded games (".aoe2record"; Game's
    // startRecordedGame). Its code is 0x4db340: the linker folded it with
    // UnitAIModule::getCurrentTarget, which is the same code.
    SaveGameExtension_Aoe2SpRecord *getRecordingExtension();

    SaveGameExtension_Aoe2SpRecord *m_recordingExtension;   // +0x34, ".aoe2record"
};

// The kind (0xaf2734), made by Engine::create.
extern ref_ptr<SinglePlayerSaveGameFileType> g_singlePlayerSaveGameFileType;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(SinglePlayerSaveGameFileExtension) == 0x50, "");
static_assert(sizeof(SinglePlayerSaveGameFileType) == 0x38, "");
#endif
