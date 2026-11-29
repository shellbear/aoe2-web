// gamescope.h: the comm handler set up for a game's options for as long as an
// object lives (GameScope, by RTTI: std::_Ref_count_obj<GameScope>, the
// scenario editor's std::make_shared).
//
// Original path: not known; game/gamescope.h is provisional. Its two
// functions lie between game/settings/dlcoptionsexchange.cpp and
// game/filetypes/fileupgrade.cpp (0x5ed370, 0x5ed390); the file of them is
// ours too (game/gamescope.cpp).

#pragma once

#include "engine/core/refcounted.h"

class CommHandler;
class GameFileInfo;
class GameOptions;

class GameScope {
public:
    // 0x5ed370: the comm handler set up with the options (and a saved game
    // to restore, none by default), its player kept as it is not.
    GameScope(CommHandler *commHandler, const ref_ptr<GameOptions> &options,
              const ref_ptr<GameFileInfo> &restoreFile = ref_ptr<GameFileInfo>());
    // 0x5ed390: the comm handler reset for a new game.
    ~GameScope();

    CommHandler *m_commHandler;     // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(GameScope) == 0x4, "");
#endif
