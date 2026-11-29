// steam_com_matchmaking.cpp: the lobbies of multiplayer games, through Steam
// (steam_com_matchmaking.h). Partly reconstructed: only its command-line
// options: the category "TComm_Matchmaking_Steam", its two options and the
// function that adds the category, which Engine::create calls twelfth.
//
// Original path: not known (provisional). The file runs from 0x5b0c00
// to 0x5b7900:
// - at 0x5b0c00 the order starts over after the "+connect_lobby" option's
//   functions (game/comm/providers/steam/steam_com_common.cpp): from there
//   to 0x5b1bc0 lie instances of templates that this file's methods call,
//   then TComm_Matchmaking_Steam's constructor (0x5b1d00), destructor
//   (0x5b2690), deleting destructor (0x5b2f80) and methods.
// - the instances of engine/serialize/serializers/stdserializer.h at
//   0x5b7400 and 0x5b7750 are the file's (its templates call them); at
//   0x5b7900 begin those of game/comm/providers/steam/msgp2psendingticket.cpp.
// Its static initialisers are 283 to 285 (0x418a60 to 0x418ba0); its data
// holds the lobby's keys (0xaad53c to 0xaad5bc in .data, "ReadyToJoin" to
// "RestoreGameFileName"), the category (0xaf1f00) and the options (0xaf1f40
// to 0xaf2020).
//
// The adder lies between two of the class's virtual functions, slots 27
// (0x5b6120) and 5 (0x5b6320). Their names are not known. The adder's name
// is ours, of the form all the adders take: in BaseWorld's and World's files
// the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp).
//
// Not reconstructed: everything else from 0x5b0c00 to 0x5b7900.

#include "game/comm/providers/steam/steam_com_matchmaking.h"

#include "engine/core/commandline.h"

// The key of the lobby's data that says whether it is public. Only the
// option below is made of it here; the other keys are not reconstructed yet.
static const char *s_lobbyKeyPublic = "PUBLIC";   // 0xaad590

// 0x418a60 (static initialiser 283)
// The options. The game reads DELAY_LOBBY_DATA's m_set (+0x40) where it
// needs it, in functions not reconstructed yet (the class's slots 3 and
// 26, 0x5b3280 and 0x5b5930); nothing reads PUBLIC, whose name is the lobby's
// key. The names sort as the addresses of their static initialisers do: the
// compiler emits a file's initialisers (??__E<name>) in the order of their
// decorated names; s_createPublicLobby is ours, chosen to sort there.
static CommandLineCategory s_commandLineOptions("TComm_Matchmaking_Steam");   // 0xaf1f00
// 0x418b20 (static initialiser 284)
static FlagCommandLineHandler s_createPublicLobby(&s_commandLineOptions, s_lobbyKeyPublic, "???");   // 0xaf1f40
// 0x418ba0 (static initialiser 285)
static FlagCommandLineHandler s_delayLobbyData(&s_commandLineOptions, "DELAY_LOBBY_DATA",
                                               "Force a 10 second delay before all lobby data is populated");   // 0xaf1fb0

// 0x5b6300
void installSteamMatchmakingOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
