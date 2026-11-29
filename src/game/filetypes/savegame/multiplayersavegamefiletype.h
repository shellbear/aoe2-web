// multiplayersavegamefiletype.h: the kind of file of multiplayer saved
// games. Its extensions are multiplayersavegamefileextensions.h's; the
// default one is ".aoe2mpgame".
//
// Original path: not known; game/filetypes/savegame/
// multiplayersavegamefiletype.cpp after its class (RTTI) and its
// neighbours. Reconstructed (multiplayersavegamefiletype.cpp).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"
#include "game/filetypes/savegame/savegamefiletype.h"

class Guid;
class MultiPlayerSaveGameFileExtension;
class SaveGameExtension_Aoe2MpTempSaveGame;

class MultiPlayerSaveGameFileType : public SaveGameFileType {
public:
    // Makes its seven extensions. (The deleting destructor, 0x5e46e0, is the
    // compiler's.)
    MultiPlayerSaveGameFileType();                                  // 0x5e4410
    // The extension new multiplayer saved games get (the kind's default
    // one, ".aoe2mpgame"; CommHandler's save).
    MultiPlayerSaveGameFileExtension *getDefaultSaveExtension();    // 0x5e4740
    // The name a multiplayer game is saved under while it is restored
    // ("<MP_SAVE> - <text 9955> - <the game's identifier>"; the comm
    // handler's 0x585630). The name is ours.
    String getTemporarySaveName(const Guid &guid);                  // 0x5e4750

    int unk_0x34;                                               // +0x34, not set by the constructor
    SaveGameExtension_Aoe2MpTempSaveGame *m_temporaryExtension; // +0x38, ".aoe2mptemp"
};

// The kind (0xaf2724), made by Engine::create.
extern ref_ptr<MultiPlayerSaveGameFileType> g_multiPlayerSaveGameFileType;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MultiPlayerSaveGameFileType, m_temporaryExtension) == 0x38, "");
static_assert(sizeof(MultiPlayerSaveGameFileType) == 0x3c, "");
#endif
