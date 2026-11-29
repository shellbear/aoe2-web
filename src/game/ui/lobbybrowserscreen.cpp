// lobbybrowserscreen.cpp: the multiplayer games' browser (LobbyBrowserScreen,
// by RTTI; its slot 0 at 0x6d74f0).
//
// Original path: not known; game/ui/lobbybrowserscreen.cpp is provisional.
// Partly reconstructed: only the text the static initialiser 437 (0x422f00)
// makes. The screen's code is the multiplayer lobbies', which the browser
// replaces with none (offline).

#include "engine/reflect/pending.h"

// 0x422f00 (static initialiser 437)
// At 0xaae1d4, in front of the game list's column labels (0xaae1e8 on); read
// by 0x6dd6b0.
static LocalizedString s_refreshingText("IDS_BROWSER_REFRESHING_GAME_LIST");
