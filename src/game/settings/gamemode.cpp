// gamemode.cpp: the game modes (gamemode.h), which the engine creates as its
// seventeenth subsystem.
//
// Original path: not known (provisional, after its header's). The file runs
// from 0x6088e0 to 0x60a2b0. The compiler emits a file's functions in the
// order of their decorated names, templates first: the two members of
// std::vector<int> it is the first file to need start it, right behind
// game/settings/difficulty.cpp (0x6088e0), and the next file starts
// at 0x60a2b0. Its static initialisers are 353 (0x41e460: the key of
// s_retailCampaignName, whose other members the compiler initialises
// statically) and 354 (0x41e400: the table, whose elements are constructed
// one by one); the compiler emits them in the order of their names, the
// table's first.
//
// Not written here, as they come from templates or from the compiler:
//   0x6088e0               std::vector<int>::_Range_construct_or_tidy for
//                          const int *, instantiated by the constructor from
//                          an initializer list
//   0x608980               std::vector<int>'s copy constructor
//   0x608b40               GameMode's deleting destructor
//
// GameMode::create makes its texts with LocalizedString's constructors
// (engine/reflect/pending.h): LocalizedString() (false and -2), and those
// of a text's number (true and the number: the braced ones here) and of a
// key (true and -2).
// Made by constructors, each text the call passes is one object to clean up,
// and the compiler makes the texts written as a call of the constructor (the
// keys') and the default argument after the lists of victories, as the
// binary does; made as aggregates (as long as LocalizedString has no
// constructors), each text is two (its String, then itself), all of them are
// made in the order of the arguments, and the function scores same 0.81.

#include "game/settings/gamemode.h"

#include <array>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "keptoutofline.h"

// Defined here.

// 0x41e460 (static initialiser 353)
// The name of the campaigns that came with the game ("Retail Campaign"),
// looked up by its key (0xaadca8).
static LocalizedString s_retailCampaignName("IDS_GAME_MODE_RETAIL_CAMPAIGN");

// The keys of the texts of the two newest modes, and the numbers of the
// rollover texts of the others. They are variables: the code reads them from
// memory (0xaadcbc to 0xaadce8, in this order).
static const char *s_suddenDeathKey = "SUDDEN_DEATH_MODE";
static const char *s_relicKey = "RELIC_MODE";
static int s_randomMapRollover = 30170;
static int s_turboRandomMapRollover = 30177;
static int s_regicideRollover = 30171;
static int s_deathMatchRollover = 30172;
static int s_scenarioRollover = 30173;
static int s_kingOfTheHillRollover = 30174;
static int s_wonderRaceRollover = 30175;
static int s_defendTheWonderRollover = 30176;
static int s_captureTheRelicRollover = 30178;
static const char *s_suddenDeathRolloverKey = "SUDDEN_DEATH_MODE_ROLLOVER";

// 0x41e400 (static initialiser 354)
std::array<ref_ptr<const GameMode>, 12> g_gameModes;

// 0x608a30
GameMode::GameMode(int id, int usesScenario, int unk, int randomMap, int ranked,
                   const std::vector<int> &victoryTypes, const std::vector<int> &multiplayerVictoryTypes,
                   const LocalizedString &name, const LocalizedString &rollover)
    : m_id(id),
      m_name(name),
      m_rollover(rollover),
      m_usesScenario(usesScenario),
      m_ranked(ranked),
      m_randomMap(randomMap),
      unk_0x40(unk),
      m_victoryTypes(victoryTypes),
      m_multiplayerVictoryTypes(multiplayerVictoryTypes)
{
}

// 0x608bf0
// The names are the texts 9653 ("Random Map"), 9753 ("Regicide"), 9751
// ("Death Match"), 13540 ("Scenario ..."), 9229 ("Custom Campaign"), 9762
// ("King of the Hill"), 9761 ("Wonder Race"), 9763 ("Defend the Wonder") and
// 9764 ("Turbo Random Map"), and those of the keys.
Result GameMode::create()
{
    // Random Map.
    g_gameModes[0] = new GameMode(0, 0, 1, 1, 1, {9, 1, 7, 8, 11}, {9, 1, 7, 8, 11}, {9653},
                                  {s_randomMapRollover});
    // Regicide.
    g_gameModes[1] = new GameMode(1, 0, 1, 1, 1, {}, {9, 11}, {9753},
                                  {s_regicideRollover});
    // Death Match.
    g_gameModes[2] = new GameMode(2, 0, 1, 1, 2, {9, 1, 7, 8, 11}, {9, 1, 7, 8, 11}, {9751},
                                  {s_deathMatchRollover});
    // Scenario.
    g_gameModes[3] = new GameMode(3, 1, 2, 0, 0, {}, {}, {13540},
                                  {s_scenarioRollover});
    // Custom Campaign.
    g_gameModes[4] = new GameMode(4, 1, 2, 0, 0, {}, {}, {9229});
    // The retail campaigns.
    g_gameModes[5] = new GameMode(5, 1, 2, 0, 0, {}, {}, s_retailCampaignName);
    // King of the Hill.
    g_gameModes[6] = new GameMode(6, 0, 1, 1, 1, {9, 11}, {9, 11}, {9762},
                                  {s_kingOfTheHillRollover});
    // Wonder Race.
    g_gameModes[7] = new GameMode(7, 0, 0, 1, 1, {}, {}, {9761},
                                  {s_wonderRaceRollover});
    // Defend the Wonder.
    g_gameModes[8] = new GameMode(8, 0, 1, 1, 1, {}, {}, {9763},
                                  {s_defendTheWonderRollover});
    // Turbo Random Map.
    g_gameModes[9] = new GameMode(9, 0, 1, 1, 1, {9, 1, 7, 8, 11}, {9, 1, 7, 8, 11}, {9764},
                                  {s_turboRandomMapRollover});
    // Capture the Relic.
    g_gameModes[10] = new GameMode(10, 0, 1, 1, 1, {}, {9}, LocalizedString(s_relicKey),
                                   {s_captureTheRelicRollover});
    // Sudden Death.
    g_gameModes[11] = new GameMode(11, 0, 1, 1, 1, {1, 11}, {1, 11}, LocalizedString(s_suddenDeathKey),
                                   LocalizedString(s_suddenDeathRolloverKey));
    return Result();
}

// 0x60a200
Result GameMode::destroy()
{
    g_gameModes.fill(ref_ptr<const GameMode>());
    return Result();
}

// 0x608b40 (deleting)
KEPT_OUT_OF_LINE_CALLED(GameMode::~GameMode);
