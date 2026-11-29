// steam_com_stats.cpp: the player's statistics and achievements, through
// Steam (steam_com_stats.h). Partly reconstructed: only its command-line
// options: the category "TComm_Stats_Steam", its three options and the
// function that adds the category, which Engine::create calls thirteenth.
//
// Original path: not known (provisional). The file runs from about 0x5bc630
// to 0x5c2780:
// - in front of it, game/comm/providers/steam/steam_com_provider.cpp (its
//   path at 0x5bb1f0 and 0x5bc160) ends with 0x5bc5a0, which only the
//   provider calls. 0x5bc630 and 0x5bc820, which this file's static
//   initialiser 286 calls, open the instances of templates that come first
//   in a file; then TComm_Stats_Steam's constructor (0x5bd0c0), destructor
//   (0x5bd940), deleting destructor (0x5bda80) and methods.
// - from 0x5c2780 lie the instances of templates that
//   TComm_Workshop_Steam's file calls, in front of its constructor
//   (0x5c2ce0).
// Its static initialisers are 286 to 290 (0x418c20 to 0x41c750); its data
// holds the names of the statistics (from 0xaad5c0, "STAT_TOTAL_GAMES" on),
// the category (0xaf202c) and the options (0xaf2068 to 0xaf21b8).
//
// The adder lies between two methods of the class, 0x5c1eb0 (which slots 28
// and 29 call) and 0x5c1fa0 (which slot 1 calls); their names are not known.
// The adder's name is ours, of the form all the adders take: in BaseWorld's
// and World's files the adder sorts between the methods init_sprites and
// loadDatFile (game/baseworld.cpp).
//
// Not reconstructed: everything else from 0x5bc630 to 0x5c2780.

#include "game/comm/providers/steam/steam_com_stats.h"

#include <map>

#include "engine/core/commandline.h"
#include "engine/strings/strings.h"

// 0x418de0 (static initialiser 286)
// The statistic of each map type, by the map type's number (at 0xaf2024): a
// map of the file's, read by the code that records a game's statistics
// (not reconstructed yet). The name sorts between s_dumpStats and
// s_resetStats, as the initialiser lies. Checked against the executable: 105
// entries, in its order, numbers from its stores.
static std::map<int, String> s_mapTypeStatNames = {
    {9, String("MAPTYPE_ARABIA")},
    {10, String("MAPTYPE_ARCHIPELAGO")},
    {11, String("MAPTYPE_BALTIC")},
    {12, String("MAPTYPE_BLACKFOREST")},
    {13, String("MAPTYPE_COASTAL")},
    {14, String("MAPTYPE_CONTINENTAL")},
    {15, String("MAPTYPE_CRATERLAKE")},
    {16, String("MAPTYPE_FORTRESS")},
    {17, String("MAPTYPE_GOLDRUSH")},
    {18, String("MAPTYPE_HIGHLAND")},
    {19, String("MAPTYPE_ISLANDS")},
    {20, String("MAPTYPE_MEDITERRANEAN")},
    {21, String("MAPTYPE_MIGRATION")},
    {22, String("MAPTYPE_RIVERS")},
    {23, String("MAPTYPE_TEAMISLANDS")},
    {25, String("MAPTYPE_SCANDINAVIA")},
    {26, String("MAPTYPE_MONGOLIA")},
    {27, String("MAPTYPE_YUCATAN")},
    {28, String("MAPTYPE_SALTMARSH")},
    {29, String("MAPTYPE_ARENA")},
    {31, String("MAPTYPE_OASIS")},
    {32, String("MAPTYPE_GHOSTLAKE")},
    {33, String("MAPTYPE_NOMAD")},
    {49, String("MAPTYPE_REALWORLDSPAIN")},
    {50, String("MAPTYPE_REALWORLDENGLAND")},
    {51, String("MAPTYPE_REALWORLDMIDEAST")},
    {52, String("MAPTYPE_REALWORLDTEXAS")},
    {53, String("MAPTYPE_REALWORLDITALY")},
    {54, String("MAPTYPE_REALWORLDCARIBBEAN")},
    {55, String("MAPTYPE_REALWORLDFRANCE")},
    {56, String("MAPTYPE_REALWORLDJUTLAND")},
    {57, String("MAPTYPE_REALWORLDNIPPON")},
    {58, String("MAPTYPE_REALWORLDBYZANTIUM")},
    {62, String("MAPTYPE_REALWORLDRANDOM")},
    {34, String("MAPTYPE_CUSTOMENSEMBLECANALS")},
    {35, String("MAPTYPE_CUSTOMENSEMBLECAPRICIOUS")},
    {36, String("MAPTYPE_CUSTOMENSEMBLEDINGOS")},
    {37, String("MAPTYPE_CUSTOMENSEMBLEGRAVEYARDS")},
    {38, String("MAPTYPE_CUSTOMENSEMBLEMETROPOLIS")},
    {39, String("MAPTYPE_CUSTOMENSEMBLEMOATS")},
    {40, String("MAPTYPE_CUSTOMENSEMBLEPARADISEISLAND")},
    {41, String("MAPTYPE_CUSTOMENSEMBLEPILGRIMS")},
    {42, String("MAPTYPE_CUSTOMENSEMBLEPRAIRIE")},
    {43, String("MAPTYPE_CUSTOMENSEMBLESEASONS")},
    {44, String("MAPTYPE_CUSTOMENSEMBLESHERWOODFOREST")},
    {45, String("MAPTYPE_CUSTOMENSEMBLESHERWOODHEROES")},
    {46, String("MAPTYPE_CUSTOMENSEMBLESHIPWRECK")},
    {47, String("MAPTYPE_CUSTOMENSEMBLETEAMGLACIERS")},
    {48, String("MAPTYPE_CUSTOMENSEMBLETHEUNKNOWN")},
    {67, String("MAPTYPE_FORGOTTENACROPOLIS")},
    {68, String("MAPTYPE_FORGOTTENBUDAPEST")},
    {69, String("MAPTYPE_FORGOTTENCENOTES")},
    {70, String("MAPTYPE_FORGOTTENCITYOFLAKES")},
    {71, String("MAPTYPE_FORGOTTENGOLDENPIT")},
    {72, String("MAPTYPE_FORGOTTENHIDEOUT")},
    {73, String("MAPTYPE_FORGOTTENHILLFORT")},
    {74, String("MAPTYPE_FORGOTTENLOMBARDIA")},
    {75, String("MAPTYPE_FORGOTTENSTEPPE")},
    {76, String("MAPTYPE_FORGOTTENVALLEY")},
    {77, String("MAPTYPE_FORGOTTENMEGARANDOM")},
    {78, String("MAPTYPE_FORGOTTENHAMBURGER")},
    {79, String("MAPTYPE_FORGOTTENCTRRANDOM")},
    {80, String("MAPTYPE_FORGOTTENCTRMONSOON")},
    {81, String("MAPTYPE_FORGOTTENCTRPYRAMIDDESCENT")},
    {82, String("MAPTYPE_FORGOTTENCTRSPIRAL")},
    {83, String("MAPTYPE_DLC2KILIMANJARO")},
    {84, String("MAPTYPE_DLC2MOUNTAINPASS")},
    {86, String("MAPTYPE_DLC2SERENGETI")},
    {87, String("MAPTYPE_DLC2SOCOTRA")},
    {85, String("MAPTYPE_DLC2NILEDELTA")},
    {88, String("MAPTYPE_DLC2REALWORLDAMAZON")},
    {89, String("MAPTYPE_DLC2REALWORLDCHINA")},
    {90, String("MAPTYPE_DLC2REALWORLDHORNOFAFRICA")},
    {91, String("MAPTYPE_DLC2REALWORLDINDIA")},
    {92, String("MAPTYPE_DLC2REALWORLDMADAGASCAR")},
    {93, String("MAPTYPE_DLC2REALWORLDWESTAFRICA")},
    {94, String("MAPTYPE_DLC2REALWORLDBOHEMIA")},
    {95, String("MAPTYPE_DLC2REALWORLDEARTH")},
    {96, String("MAPTYPE_DLC2SPECIALMAPCANYONS")},
    {97, String("MAPTYPE_DLC2SPECIALMAPENEMYARCHIPELAGO")},
    {98, String("MAPTYPE_DLC2SPECIALMAPENEMYISLANDS")},
    {99, String("MAPTYPE_DLC2SPECIALMAPFAROUT")},
    {100, String("MAPTYPE_DLC2SPECIALMAPFRONTLINE")},
    {101, String("MAPTYPE_DLC2SPECIALMAPINNERCIRCLE")},
    {102, String("MAPTYPE_DLC2SPECIALMAPMOTHERLAND")},
    {103, String("MAPTYPE_DLC2SPECIALMAPOPENPLAINS")},
    {104, String("MAPTYPE_DLC2SPECIALMAPRINGOFWATER")},
    {105, String("MAPTYPE_DLC2SPECIALMAPSNAKEPIT")},
    {106, String("MAPTYPE_DLC2SPECIALMAPTHEEYE")},
    {112, String("MAPTYPE_DLC3BOGISLANDS")},
    {113, String("MAPTYPE_DLC3MANGROVEJUNGLE")},
    {114, String("MAPTYPE_DLC3PACIFICISLANDS")},
    {115, String("MAPTYPE_DLC3SANDBANK")},
    {116, String("MAPTYPE_DLC3WATERNOMAD")},
    {107, String("MAPTYPE_DLC3REALWORLDAUSTRALIA")},
    {108, String("MAPTYPE_DLC3REALWORLDINDOCHINA")},
    {109, String("MAPTYPE_DLC3REALWORLDINDONESIA")},
    {110, String("MAPTYPE_DLC3REALWORLDMALACCA")},
    {111, String("MAPTYPE_DLC3REALWORLDPHILIPPINES")},
    {117, String("MAPTYPE_DLC3SPECIALJUNGLEISLANDS")},
    {118, String("MAPTYPE_DLC3SPECIALHOLYLINE")},
    {119, String("MAPTYPE_DLC3SPECIALBORDERSTONES")},
    {120, String("MAPTYPE_DLC3SPECIALYINYANG")},
    {121, String("MAPTYPE_DLC3SPECIALJUNGLELANES")},
    {59, String("MAPTYPE_CUSTOM")},
};

// 0x418ca0 (static initialiser 287)
// The options. The game reads RESET_STATS's m_set (+0x40) where it needs it,
// in a function not reconstructed yet (0x5beba0); nothing reads DUMPSTATS
// or ALLOWCHEATSTATS. The names sort as the addresses of their static
// initialisers do: the compiler emits a file's initialisers (??__E<name>) in
// the order of their decorated names.
static CommandLineCategory s_commandLineOptions("TComm_Stats_Steam");   // 0xaf202c
// 0x41c750 (static initialiser 288)
static FlagCommandLineHandler s_resetStats(&s_commandLineOptions, "RESET_STATS", "???");   // 0xaf2068
// 0x418d60 (static initialiser 289)
static FlagCommandLineHandler s_dumpStats(&s_commandLineOptions, "DUMPSTATS", "???");   // 0xaf20d8
// 0x418c20 (static initialiser 290)
static FlagCommandLineHandler s_allowCheatStats(&s_commandLineOptions, "ALLOWCHEATSTATS", "???");   // 0xaf2148

// 0x5c1f80
void installSteamStatsOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
