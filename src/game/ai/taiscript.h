// taiscript.h: the globals the AI scripts' facts and actions work with: the
// world, the script reader, the version of the scripts' language, and the
// tables of the scripts' shared values. World::createAi makes the one-byte
// object that sets them (its +0x20c) with the reader.
//
// Original path: not known; game/ai/taiscript.h is provisional. The code,
// from 0x4ed2c0, lies behind the game's construction AI (0x4ebce0) and in
// front of the facts' functions (0x4ed520 on) and the tables of the scripts'
// names (0x4f1f20 on), which may be the same file. The class has no virtual
// function: its name and every other name here are ours.

#pragma once

#include "game/ai/aitimer.h"
#include "engine/result.h"

class Stream;

class AIExpert;
class World;

// 1 byte: it only sets the globals below.
class AIScriptGlobals {
public:
    // A saved game's: what the save writes. The globals' second version
    // decides what is there: to 0.13 no first version (the second's
    // taken), to 0.14 none of the game's settings, to 0.12 no timers (a
    // new game's), to 0.09 no shared goals (-1), to 0.08 no signals,
    // events and taunts (0); a game older than 10.82 has a second version
    // of 0.02, one older than 12.3 no ending age.
    AIScriptGlobals(Result *result, Stream *stream, World *world, AIExpert *expert);  // 0x4eca80
    AIScriptGlobals(World *world, AIExpert *expert);    // 0x4ed2c0
    ~AIScriptGlobals();                                 // 0x4ed3a0
    // The scripts' globals' part of a saved game (called by the
    // world's save).
    Result save(Stream *outfile);                       // 0x4f9910
};

// The version of the scripts' language the actions and facts check before
// defining themselves (0.29), and a second one (0.14).
extern float g_aiScriptVersion;         // 0xadc818
extern float g_aiScriptVersion2;        // 0xadc81c
extern World *g_aiWorld;                // 0xaddca0
extern AIExpert *g_aiExpert;            // 0xaddca4
extern AITimers *g_aiTimers;             // 0xadc844: the scripts' timers
// The scripts' signals (set-signal: 1 to 256 at 0 to 255), the events
// the scenario's triggers send them (0 to 255; acknowledge-event clears
// one), the taunts each player (1 to 8) was sent (a bit by its sender,
// 1 to 8 at bit 0 to 7, of each taunt 1 to 256; acknowledge-taunt clears
// one), and the shared goals (set-shared-goal; -1 when not set). The
// constructor clears the taunts as 0x200 ints.
extern int g_aiSignals[0x100];          // 0xadc848
extern int g_aiEvents[0x100];           // 0xadcc48
extern unsigned char g_aiTaunts[8][0x100];  // 0xadd048
extern int g_aiSharedGoals[0x100];      // 0xadd848
// A signal's value (the scenario's AI-signal condition).
int getAISignal(int signal);                    // 0x4f9490
// A taunt (1 to 256) a player (1 to 8) sent another remembered for the
// other's taunt facts (the comm handler's chat).
void sendAITaunt(int from, int to, int taunt);  // 0x4f94a0
// An event (0 to 255) set for the scripts (WorldPlayer's slot 87, the
// scenario's AI-script-goal effect).
void sendAIEvent(int event);                    // 0x4f94d0

// The tables of the scripts' names, which World::createAi makes in turn
// (__cdecl, given the world and the reader; the world is not used): the
// language's operators, constants and facts (0x4f1f20), and the names the
// data set 1 adds (0x4f53b0: the Forgotten's civilizations and
// technologies; 0x4f4f90: the African Kingdoms' and Rise of the Rajas').
void defineAIScriptLanguage(World *world, AIExpert *ai);       // 0x4f1f20
// The data's names: the symbols of a population cap above 200 and of the
// game, the data's constants (units, buildings, technologies, maps...) and
// the UserPatch facts that follow them (0x4f7310).
void defineAIScriptDataNames(World *world, AIExpert *ai);      // 0x4f7310
void defineAIScriptExpansionNames2(World *world, AIExpert *ai); // 0x4f4f90
void defineAIScriptExpansionNames1(World *world, AIExpert *ai); // 0x4f53b0
// The game's settings into the globals above; then, unless `globalsOnly`,
// each computer player's own names (my-player-number, my-civ, its unique
// unit and research, its civilization's symbol) into its table in the
// reader, and the game's symbols (DEATH-MATCH, the map's size and kind, the
// victory, the ages, the difficulty, POPULATION-CAP-<n>, the resources...).
// A computer player's table is its strategy AI's; with `indicesGiven`, the
// tables are `expertIndices`' instead, by player (-1 for none). __cdecl.
void defineAIScriptPlayerNames(int globalsOnly, int indicesGiven, int *expertIndices);  // 0x4f5960
// The walls the computer players' information AIs are told of, once the
// world's new game has made the villagers' map of regions: two rings around
// each town centre (10 to 20 tiles, then 18 to 30), each tried at up to six
// widths until every computer has a stretch of more than 3 tiles on land.
void findAIWalls();             // 0x4f70a0
void findAIWallRing(class TerrainRegionMap *map, int ring, int inner, int outer, int step, int shift); // 0x4f70f0

// The player whose rules the facts test next, and its AI's build,
// information and tactical modules (0xaddca8 to 0xaddcb4); set by
// setAIFactPlayer before each pass of the player's rules (the strategy AI's
// update), which also forgets the facts' 11 cached pairs (0xaddc48).
struct AIFactCacheEntry {
    int m_player;                       // +0x0, -1
    int m_rule;                         // +0x4, -1
};
extern AIFactCacheEntry g_aiFactCache[11];  // 0xaddc48
extern class WorldPlayer *g_aiFactPlayer;   // 0xaddca8
extern class TribeBuildAIModule *g_aiFactBuildAI;   // 0xaddcac
extern class TribeInformationAIModule *g_aiFactInformationAI;   // 0xaddcb0
extern class TribeTacticalAIModule *g_aiFactTacticalAI; // 0xaddcb4
void setAIFactPlayer(WorldPlayer *player);  // 0x4f9430 (__cdecl)

// The game's settings as the facts give them, set by the players' names'
// table (0x4f5960): whether it is a death match (game mode 2) or regicide
// (1), the map's size and type, the resources, the starting and ending ages
// (2 dark to 6 post-imperial; 2 and 5 when not set), whether cheats are on
// (cheats-enabled), the difficulty (0 hardest to 4 easiest).
extern int g_aiDeathMatch;              // 0xadc820
extern int g_aiRegicide;                // 0xadc824
extern int g_aiMapSize;                 // 0xadc828
extern int g_aiMapType;                 // 0xadc82c
extern int g_aiResourceLevel;           // 0xadc830
extern int g_aiStartingAge;             // 0xadc834
extern int g_aiEndingAge;               // 0xadc838
extern int g_aiCheatsEnabled;           // 0xadc83c
extern int g_aiDifficulty;              // 0xadc840

// The fact cheats-enabled.
int factCheatsEnabled();        // 0x4f08d0

// A fact's comparison (`(food-amount > 100)`): the operator (0 to 5: <, <=,
// >, >=, ==, !=; 6 to 23 their s:, g: and c: forms) applied to the two
// values, each of a typed operator taken first as a strategic number (s:)
// or a goal (g:) unless it is given as a value. 0 for an unknown operator.
int compareAIFactValues(int op, int a, int b, char aIsValue, char bIsValue);  // 0x4ed520
// An operator's operand kind: 1 a strategic number (6 to 11), 2 a goal (12
// to 17), else 0.
int aiOperandKind(int op);                  // 0x4ed670
// An operand of a kind: the strategic number or goal it names, or itself.
int aiOperandValue(int kind, int operand);  // 0x4ed6c0
// A typed operator's base operator (0 to 5).
int aiBaseOperator(int op);                 // 0x4ed700
// Whether an operator is a typed one (6 to 23).
int isAITypedOperator(int op);              // 0x4efb90
// Whether a gate may be built in a ring of wall (1 or 2), and a wall of
// a type (72, 117, 155 or the group -399), the escrow kept unless
// `lessEscrow` is 0 (the facts can-build-gate, can-build-wall and their
// with-escrow forms).
int aiCanBuildGate(int ring, int lessEscrow);               // 0x4ed3d0
int aiCanBuildWall(int ring, int type, int lessEscrow);     // 0x4ed470
// The objects of a type under way: a unit's in its buildings' queues, a
// building's (class 3 or 49) as the build AI placed them.
int aiPendingObjectCount(int type);                         // 0x4efb10
// A player's objects of a type (a master below 900, a class's 900 to 999;
// the farms count the other farm's, 1187, too), all of them or only the
// finished ones; 0 without a player. A type below 0 or from 1000 reads
// the masters' table as it is (TODO(decomp), as in the executable).
short aiFinishedObjectCount(WorldPlayer *player, int type); // 0x4f9f60
short aiObjectCount(WorldPlayer *player, int type);         // 0x4f9fe0
// The seconds the player has been in its age (__cdecl).
unsigned int aiAgeTime(class WorldPlayer *player);         // 0x4ed600
// A player's buildings, and its finished units, of a type (or of a
// group) compared with a value: all of them when the player is the facts'
// player or allied with it both ways, or with `cheat`; else the
// information AI's count of what it saw.
int compareAIPlayerBuildingCount(int player, int type, int op, int value, int cheat);  // 0x4efbb0
int compareAIPlayerUnitCount(int player, int type, int op, int value, int cheat);      // 0x4efce0
// A type's kind: 0 a master (0 to 899), 1 a class (900 to 999), 2 other.
int aiObjectTypeKind(int type);             // 0x4fa060

// A fact of one player asked of the players of a set (any-ally,
// every-enemy, focus-player...: -207 to -101): the facts' answer for the
// set (__cdecl).
int aiPlayerSetFact(int players, int (*fact)(int player));     // 0x4ed770
// The same of a fact with one, two or three arguments more.
int aiPlayerSetFact1(int players, int (*fact)(int player, int), int argument);     // 0x4eded0
int aiPlayerSetFact2(int players, int (*fact)(int player, int, int), int argument1, int argument2);    // 0x4ee630
int aiPlayerSetFact3(int players, int (*fact)(int player, int, int, int), int argument1, int argument2, int argument3);  // 0x4ef080
// The facts written, with their arguments (the rule engine passes them as
// ints, __cdecl): each is the fact's value.
int factBuildingTypeCount(int type, int op, int value);     // 0x4eff60
int factBuildingTypeCountTotal(int type, int op, int value); // 0x4efff0
int factCanBuild(int type);                                 // 0x4f03c0
int factCurrentAge(int op, int age);                        // 0x4f0990
int factFoodAmount(int op, int value);                      // 0x4f0d50
int factGameTime(int op, int value);                        // 0x4f0d80
int factGoal(int goal, int value);                          // 0x4f0e70
int factGoldAmount(int op, int value);                      // 0x4f0e90
int factPopulation(int op, int value);                      // 0x4f1840
int factStoneAmount(int op, int value);                     // 0x4f1b50
int factStrategicNumber(int number, int op, int value);     // 0x4f1b80
int factUnitTypeCount(int type, int op, int value);         // 0x4f1dc0
int factUnitTypeCountTotal(int type, int op, int value);    // 0x4f1df0
int factWoodAmount(int op, int value);                      // 0x4f1ef0
int factUpCompareGoal(int goal, int op, int value);         // 0x4f9780
int factUpTimerStatus(int timer, int op, int value);        // 0x4f98d0
int factCanResearch(int tech);                              // 0x4f0650
int factCanTrain(int type);                                 // 0x4f07d0
int factCivSelected(int civ);                               // 0x4f08e0
int factPlayerInGame(int player);                           // 0x4f1060
int factResearchAvailable(int tech);                        // 0x4f1910
int factCcPlayersUnitTypeCount(int player, int type, int op, int value);   // 0x4f0220
int factCurrentAgeTime(int op, int value);                  // 0x4f09f0
int factMilitaryPopulation(int op, int value);              // 0x4f0f80
int factPlayersBuildingCount(int player, int op, int value);    // 0x4f1180
int factPlayersBuildingTypeCount(int player, int type, int op, int value); // 0x4f11f0
int factPlayersCiv(int player, int civ);                    // 0x4f1230
int factPlayersCurrentAge(int player, int op, int age);     // 0x4f1300
int factPlayersUnitTypeCount(int player, int type, int op, int value); // 0x4f1800
int factRandomNumber(int op, int value);                    // 0x4f18d0
int factTauntDetected(int player, int taunt);               // 0x4f1bb0
int factTimerTriggered(int timer);                          // 0x4f1c40
int factAttackSoldierCount(int op, int value);              // 0x4efe50
int factCanAffordBuilding(int type);                        // 0x4f0260
int factPlayersCivilianPopulation(int player, int op, int value);   // 0x4f1290
int factBuildingAvailable(int type);                        // 0x4efeb0
int factCanAffordUnit(int type);                            // 0x4f0370
int factCanBuildGate(int ring);                             // 0x4f0490
int factCanBuildGateWithEscrow(int ring);                   // 0x4f04b0
int factCanBuildWall(int ring, int type);                   // 0x4f04d0
int factCanBuildWallWithEscrow(int ring, int type);         // 0x4f04f0
int factCanBuildWithEscrow(int type);                       // 0x4f0510
int factCanBuyCommodity(int resource);                      // 0x4f05e0
int factCanResearchWithEscrow(int tech);                    // 0x4f06b0
int factCanSellCommodity(int resource);                     // 0x4f0710
int factCanTrainWithEscrow(int type);                       // 0x4f0850
int factCommodityBuyingPrice(int resource, int op, int value);// 0x4f0930
int factCommoditySellingPrice(int resource, int op, int value);// 0x4f0960
int factDifficulty(int op, int value);                      // 0x4f0ae0
int factEscrowAmount(int resource, int op, int value);      // 0x4f0d00
int factHousingHeadroom(int op, int value);                 // 0x4f0ee0
int factIdleFarmCount(int op, int value);                   // 0x4f0f10
int factMapSize(int size);                                  // 0x4f0f40
int factMapType(int type);                                  // 0x4f0f60
int factPlayerNumber(int player);                           // 0x4f10c0
int factPlayerResigned(int player);                         // 0x4f10e0
int factPlayerValid(int player);                            // 0x4f1130
int factPlayersCurrentAgeTime(int player, int op, int value);// 0x4f13b0
int factPlayersMilitaryPopulation(int player, int op, int value);// 0x4f1420
int factPlayersPopulation(int player, int op, int value);   // 0x4f1490
int factPlayersTributeMemory(int player, int resource, int op, int value);// 0x4f16c0
int factPopulationHeadroom(int op, int value);              // 0x4f18a0
int factResearchCompleted(int tech);                        // 0x4f1950
int factResourceFound(int resource);                        // 0x4f1990
int factSoldierCount(int op, int value);                    // 0x4f1a30
int factStartingAge(int op, int age);                       // 0x4f1ac0
int factStartingResources(int op, int value);               // 0x4f1b30
int factUnitAvailable(int type);                            // 0x4f1c70
int factWallCompletedPercentage(int ring, int op, int value);// 0x4f1e40
int factWarboatCount(int op, int value);                    // 0x4f1ec0
int factUpAlliedResourceAmount(int player, int resource, int op, int value);// 0x4f9570
int factUpPendingObjects(int kind, int type, int op, int value);// 0x4f97b0
int factUpResearchStatus(int kind, int tech, int op, int value);// 0x4f9890
int factAttackWarboatCount(int op, int value);              // 0x4efe80
int factBuildingCount(int op, int value);                   // 0x4efef0
int factBuildingCountTotal(int op, int value);              // 0x4eff20
int factCcPlayersBuildingCount(int player, int op, int value); // 0x4f0100
int factCcPlayersBuildingTypeCount(int player, int type, int op, int value); // 0x4f0170
int factCcPlayersUnitCount(int player, int op, int value);  // 0x4f01b0
int factCanAffordCompleteWall(int ring, int type);          // 0x4f02b0
int factCanAffordResearch(int tech);                        // 0x4f0350
int factCanSpy();                                           // 0x4f0750
int factCanSpyWithEscrow();                                 // 0x4f0790
int factCivilianPopulation(int op, int value);              // 0x4f0900
int factCurrentScore(int op, int value);                    // 0x4f0a20
int factDeathMatchGame();                                   // 0x4f0a50
int factDefendSoldierCount(int op, int value);              // 0x4f0a60
int factDefendWarboatCount(int op, int value);              // 0x4f0aa0
int factDoctrine(int doctrine);                             // 0x4f0b00
int factEndingAge(int op, int age);                         // 0x4f0be0
int factEnemyBuildingsInTown();                             // 0x4f0c40
int factEnemyCapturedRelics();                              // 0x4f0c60
int factEventDetected(int kind, int event);                 // 0x4f0d30
int factGateCount(int ring, int op, int value);             // 0x4f0e30
int factHoldKohRuin();                                      // 0x4f0ec0
int factHoldRelics();                                       // 0x4f0ed0
int factPlayerComputer(int player);                         // 0x4f0fb0
int factPlayerHuman(int player);                            // 0x4f1000
int factPlayersScore(int player, int op, int value);        // 0x4f1500
int factPlayersTribute(int player, int resource, int op, int value); // 0x4f15f0
int factPlayersUnitCount(int player, int op, int value);    // 0x4f1790
int factRegicideGame();                                     // 0x4f1900
int factSharedGoal(int goal, int value);                    // 0x4f19f0
int factSheepAndForageTooFar();                             // 0x4f1a20
int factTownUnderAttack();                                  // 0x4f1c60
int factUnitCount(int op, int value);                       // 0x4f1cb0
int factUnitCountTotal(int op, int value);                  // 0x4f1ce0
int factVictoryCondition(int condition);                    // 0x4f1e20
int factWallInvisiblePercentage(int ring, int op, int value); // 0x4f1e80
int factUpAlliedResourcePercent(int player, int resource, int op, int value); // 0x4f95f0
int factUpCanBuild(int escrowGoal, int kind, int type);     // 0x4f9700
int factUpCompareConst(int a, int op, int value);           // 0x4f9750
int factUpRemainingBoarAmount(int op, int value);           // 0x4f9850
// FACTS-WRITTEN-END

// More facts written (every fact's function is now: each is declared with
// as many ints as the fact is defined with, as the script engine calls
// them; in the browser a call through a pointer must match its type).
int factDropsiteMinDistance(int resource, int op, int value);   // 0x4f0b20
int factGameType(int op, int value);   // 0x4f0db0
int factPlayersStance(int player, int stance);   // 0x4f1570
int factPopulationCap(int op, int value);   // 0x4f1870
int factStanceToward(int player, int stance);   // 0x4f1a60
int factUpAlliedGoal(int player, int goal, int op, int value);   // 0x4f94f0
int factUpAlliedSn(int player, int number, int op, int value);   // 0x4f9680
// The linker's one body for functions that return 1 (the facts "true" and
// "trace-fact") and for those that return 0 (the fact "false").
// trace-fact and players-achievements are kind-1 facts of one and four
// arguments, called with them: each count has its own declaration.
int FUN_0043eb40();
int FUN_00439d50();
int FUN_0043eb40(int unk);
int FUN_00439d50(int unk1, int unk2, int unk3, int unk4);

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AIScriptGlobals) == 1, "");
#endif
