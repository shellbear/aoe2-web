// steam_com_common.cpp: what the game's Steam code shares
// (steam_com_common.h). Partly reconstructed: only the "+connect_lobby"
// option's class, whose parse() the command line runs at start-up.
//
// Original path: not known (provisional). The file runs from 0x5b08d0
// to 0x5b0c00: in front of it the four interfaces of the network code have a
// file each (IComm_Matchmaking from 0x5afed0, IComm_Provider from 0x5b04a0,
// IComm_Stats from 0x5b0820, IComm_Workshop from 0x5b0880, each running
// from its constructor through its destructors to its methods); at 0x5b08d0
// the order starts over with an instance of a template
// (std::vector's _Range_construct_or_tidy), and at 0x5b0c00 again with the
// instances of templates in front of TComm_Matchmaking_Steam's constructor
// (0x5b1d00, game/comm/providers/steam/steam_com_matchmaking.cpp). It holds,
// besides the handler's two functions:
//   0x5b08d0   std::vector<unsigned long long>::_Range_construct_or_tidy,
//              which its static initialiser (282, 0x418a20) calls to fill a
//              list of one Steam id (0x011000011086b31e) at 0xaf1ef4
//              (s_listedSteamIds below)
//   0x5b09e0   whether a Steam id is in that list (TComm_Matchmaking_Steam
//              at 0x5b3bbc and the Steam provider at 0x5bbd49 ask)
// Neither is reconstructed yet.

#include "game/comm/providers/steam/steam_com_common.h"

#include <stdlib.h>

#include <algorithm>
#include <vector>

#include "engine/core/indent.h"

// 0x418a20 (static initialiser 282)
// The listed Steam ids (0xaf1ef4): one. Whether an id is among them is the
// question of 0x5b09e0 (not reconstructed yet).
static std::vector<unsigned long long> s_listedSteamIds = {0x011000011086b31eULL};

// 0x5b0a30
// As ValueCommandLineHandler::help, with the value described by its own text.
String SteamLobbyConnectCommandLineHandler::help(int depth) const
{
    String text = CommandLineHandler::help(depth);
    text += Indent(depth + 1) + m_name + " <64-bit lobby id>\n";
    return text;
}

// 0x5b0b20
// The lobby is the word after the first that is the option's name; without
// one the option counts as not given. The executable's conversion
// (0x8e4b0e) is atoll or _atoi64, which have the same code.
void SteamLobbyConnectCommandLineHandler::parse(const std::vector<String> &arguments)
{
    std::vector<String>::const_iterator argument = std::find(arguments.begin(), arguments.end(), m_name);
    if (argument != arguments.end() && argument + 1 < arguments.end()) {
        String lobby = argument[1];
        m_lobbyId = atoll(lobby.cString());
        m_set = true;
    }
}
