// steam_com_common.h: what the game's Steam code shares: the option Steam
// starts the game with when the player accepts an invitation to a lobby.
// Partly reconstructed: only that option's class.
//
// Original path: not known; game/comm/providers/steam/steam_com_common.h is
// provisional, as is its file's name (steam_com_common.cpp).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/commandline.h"
#include "engine/strings/strings.h"

// "+connect_lobby <id>": the lobby Steam asks the game to join, given as the
// word after the option's own (the class name is from RTTI). Game's file
// makes the one there is (game/game.cpp); the game reads the lobby there
// (0x62ce60). Its deleting destructor (0x62be30) is the compiler's.
class SteamLobbyConnectCommandLineHandler : public CommandLineHandler {
public:
    // Inlined where the static handler is made (0x4220b0); the lobby is
    // left as it is.
    SteamLobbyConnectCommandLineHandler(CommandLineCategory *category, const char *name, const char *description)
        : CommandLineHandler(category, name, description), m_set(false)
    {
    }

    void parse(const std::vector<String> &arguments) override;
    // The linker folded it with the game's other empty functions (0x44a090).
    void apply() const override {}
    String help(int depth) const override;

    unsigned long long m_lobbyId;   // +0x40, the lobby's Steam id
    bool m_set;                     // +0x48, the option was given with a lobby
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(SteamLobbyConnectCommandLineHandler, m_lobbyId) == 0x40, "");
static_assert(offsetof(SteamLobbyConnectCommandLineHandler, m_set) == 0x48, "");
static_assert(sizeof(SteamLobbyConnectCommandLineHandler) == 0x50, "");
#endif
