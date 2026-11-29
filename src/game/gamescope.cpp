// gamescope.cpp: the comm handler set up for a game's options while a
// GameScope lives (gamescope.h).
//
// Original path: not known; game/gamescope.cpp is provisional (the two
// functions lie from 0x5ed370 to 0x5ed3d0, between game/settings/
// dlcoptionsexchange.cpp and game/filetypes/fileupgrade.cpp).

#include "game/gamescope.h"

#include "game/comm/commhandler/commhandler.h"

// 0x5ed370
GameScope::GameScope(CommHandler *commHandler, const ref_ptr<GameOptions> &options,
                     const ref_ptr<GameFileInfo> &restoreFile)
    : m_commHandler(commHandler)
{
    commHandler->applyGameOptions(options, restoreFile, false);
}

// 0x5ed390
GameScope::~GameScope()
{
    m_commHandler->resetForNewGame();
}
