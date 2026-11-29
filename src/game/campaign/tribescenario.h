// tribescenario.h: the game's scenario (TribeScenario, by RTTI, derived from
// BaseScenario, game/campaign/basescenario.h): what the game's options read
// of it, whether it locks the teams, its victory, and the choices of its
// players' teams and colours.
//
// Original path: not known; game/campaign/tribescenario.h is provisional,
// after the class and the Definitive Edition's Game/Campaign/TribeScenario.h.
// Partly reconstructed: the constructor and its resets, and the methods the
// game's options call; the layout is from the constructor (the size is the
// deleting destructor's).

#pragma once

#include <stddef.h>

#include "game/campaign/basescenario.h"

class Difficulty;
class GameOptions;
class PlayerChoices;
class WorldPlayer;

// One of a player's individual victory conditions, 0x3c bytes (the
// Definitive Edition's has the same members, with eight-byte pointers: its
// TYPE_1030ea1fc; the scenario file's "SP_Victory_Info"). The names are ours.
class ScenarioVictoryCondition {
public:
    int m_count;                // +0x0, how many (of objects, of a kind)
    int unk_0x4;                // +0x4
    int m_player;               // +0x8, a player's number, 0 for none
    int unk_0xc;                // +0xc
    float m_x1;                 // +0x10, with the next three an area
    float m_y1;                 // +0x14
    float m_x2;                 // +0x18
    float m_y2;                 // +0x1c
    int m_type;                 // +0x20, 0 for none
    int m_amount;               // +0x24
    int m_kind;                 // +0x28
    int m_object;               // +0x2c, the id of an object plus 1, 0 for none
    int m_target;               // +0x30, the same for a second object
    int unk_0x34;               // +0x34
    int unk_0x38;               // +0x38
};

class DlcOptions;

// A player's start in the scenario (0x1c bytes; the scenario's resources
// and colour). The names are ours.
struct ScenarioPlayerStart {
    int m_resources[6];         // +0x0, 100, 200, 200, 200, 100, 0
    int m_color;                // +0x18, the place's own
};

class TribeScenario : public BaseScenario {
public:
    // A new scenario of the content (the world makes one for each random
    // map, 0x72d610).
    TribeScenario(const ref_ptr<const DlcOptions> &dlcOptions);    // 0x564df0
    // Its destructor is the compiler's (implicit; the deleting one, slot 1,
    // is claimed in tribescenario.cpp).
    Result load(Stream *stream) override;   // slot 2, 0x567630
    Result write(World *world, Stream *outfile) override;  // slot 3, 0x569bf0
    // The constructor's resets: the players' entries (0x565070: the disabled
    // lists; 0x5655a0: postures, types, civilizations, starts), the victory
    // conditions (0x565640) and the diplomacy (0x565580).
    void resetDisabledLists();  // 0x565070
    // 0x567050: the disabled technologies given to the world's players
    // (the save calls it first).
    void applyDisabledTechs(World *world);
    void resetDiplomacy();      // 0x565580
    void resetPlayers();        // 0x5655a0
    void resetVictoryConditions();  // 0x565640
    // 0x567410: the choices of the teams' and colours' buttons the scenario
    // makes (the form of GameOptions::getPlayerChoices).
    PlayerChoices getPlayerChoices();
    // 0x565340, 0x5653c0, 0x5653d0: its multiplayer victory's kind, score
    // and time (the Definitive Edition's mp_victory_type, victory_score,
    // victory_time).
    int getVictoryType();
    int getVictoryScore();
    int getVictoryTime();
    // 0x565400, 0x565410, 0x565420, 0x565570: its victory's relics,
    // conquest, exploration and "all" settings (+0x18e4, +0x18dc, +0x18ec,
    // +0x4a34).
    int getVictoryRelics();
    int getVictoryConquest();
    int getVictoryExploration();
    int getVictoryAll();
    // 0x565160, 0x5651c0, 0x565220: a player's disabled buildings, techs
    // and units emptied; 0x566580, 0x5665d0, 0x566620: an id added to one
    // (30 at most; 0 when not).
    void clearDisabledBuildings(int player);
    void clearDisabledTechs(int player);
    void clearDisabledUnits(int player);
    int addDisabledBuilding(int player, int id);
    int addDisabledTech(int player, int id);
    int addDisabledUnit(int player, int id);
    // The id at an index of a player's disabled buildings (0x565280), techs
    // (0x5652c0) and units (0x565300); -1 out of range (the editor's options
    // tab calls them).
    int getDisabledBuilding(int player, int index);
    int getDisabledTech(int player, int index);
    int getDisabledUnit(int player, int index);
    // 0x566670, 0x5666d0, 0x5666e0: the setters; a kind other than 4 (a
    // custom victory) sets the general condition of conquest too.
    void setVictoryType(int type);
    void setVictoryScore(int score);
    void setVictoryTime(int time);
    // 0x565370: one of its rules (+0x51c4 on).
    int getRule(int rule);
    // 0x565350, 0x565550: a player's allied victory (+0x49f4), its stance
    // toward another (m_diplomacy: 0 allied, 1 neutral, 3 enemy). 0x566690,
    // 0x566810: the setters (a stance only of 0, 1 or 3, toward one of the
    // 16 others).
    int getAlliedVictory(int player);
    int getDiplomacy(int player, int other);
    void setAlliedVictory(int player, int value);
    void setDiplomacy(int player, unsigned int other, int stance);
    // 0x566710 to 0x566780: the general victory conditions (the Definitive
    // Edition's Victory_StartInfo, six ints, named in the order of the
    // scenario format's conditions); conquest also goes to the base's
    // (0x566720). 0x566850: whether all of them must be met, held to 0 and
    // 1 (victory_all_flag).
    void setVictoryRelics(int value);
    void setVictoryConquest(int value);
    void setVictoryDiscoveries(int value);
    void setVictoryExploration(int value);
    void setVictoryGold(int value);
    void setVictoryRuins(int value);
    void setVictoryAll(int value);
    // 0x566070: the victory conditions it gives the world's players: their
    // points cleared, then (for its custom victory, 4) the general
    // conditions, each to be met by all or by any, then each player's
    // individual ones. `reset` first applies the players' starts
    // (applyPlayerStarts).
    void applyVictoryConditions(class BaseWorld *world, int reset);
    // 0x565e60: each player given its place's starting resources,
    // diplomacy, allied victory and byte at +0x1704.
    void applyPlayerStarts(class BaseWorld *world);
    // 0x5675c0: the world's object of an id plus 1 (0: none). A method,
    // though it reads nothing of the scenario (`ret 8` with `this` in ecx).
    class RGE_Static_Object *getObject(class BaseWorld *world, int id);
    // 0x565390: the kind of a player's individual victory condition of an
    // index (0 to 11), 0 for none.
    int getIndividualConditionType(int player, int index);
    // 0x5675e0: whether a player who plays has an individual victory
    // condition.
    bool hasIndividualConditions();
    // 0x5671a0: the options of a game of the scenario: a mode, a difficulty,
    // whether it is recorded; animals, predators, cheats and the fog of war
    // on, trading on, the rest of the rules at their least, 75 people, and
    // the scenario's players.
    ref_ptr<GameOptions> createGameOptions(int mode, const ref_ptr<const Difficulty> &difficulty, bool recordGame);
    // 0x5666b0: one of the scenario's rules (m_rules; the editor's options
    // tab sets 2 from its check box).
    void setRule(int index, int value);
    // 0x5673d0: a place's starting age (+0x51d0 on).
    int getPlayerStartingAge(int index);
    // 0x5653e0: a byte a place (+0x1704; the world's scenario read gives each
    // player its own, its +0x2d7).
    char getPlayerBasePriority(ScenarioPlayerIndexNoGaia index);
    // 0x569a50: what the scenario takes from a player: its disabled
    // technologies, units and buildings (a town centre, 0x6d, leaves its
    // attribute 48 at 1), and what its starting age (+0x51d0 on) touches.
    void applyToPlayer(WorldPlayer *player);
    // 0x5673f0: the colour the scenario gives a place (its +0x1734, one
    // 0x1c-byte entry a place; not reconstructed yet).
    int getPlayerColor(int place);
    // 0x569a30: sets the colour of a place (the editor's constructor gives 0
    // to a place whose colour has no table).
    void setPlayerColor(int place, int color);
    // The scenario editor's accessors of a place's start: its starting age
    // (0x569a10), its resources (m_resources 0 gold, 1 wood, 2 food, 3 stone,
    // as the editor gives them to the player's attributes 3, 1, 0 and 2;
    // the getters give 0 for a place outside 0 to 15) and its byte at
    // +0x1704 (0x5666f0).
    void setPlayerStartingAge(int index, int age);
    int getPlayerFood(int place);                                       // 0x565430
    int getPlayerGold(int place);                                       // 0x565460
    int getPlayerOre(int place);                                        // 0x565490
    int getPlayerStone(int place);                                      // 0x5654c0
    int getPlayerTradeGoods(int place);                                 // 0x5654f0
    int getPlayerWood(int place);                                       // 0x565520
    void setPlayerBasePriority(ScenarioPlayerIndexNoGaia index, char value);
    void setPlayerFood(int place, int amount);                          // 0x566790
    void setPlayerGold(int place, int amount);                          // 0x5667b0
    void setPlayerStone(int place, int amount);                         // 0x5667d0
    void setPlayerWood(int place, int amount);                          // 0x5667f0

    // Each player's disabled technologies, units and buildings (the
    // buildings' list lies at +0x4a44, behind the others): a count and 30
    // ids each (the Definitive Edition's num_disabled_techs and the rest).
    int m_disabledTechCounts[16];               // +0x744
    int m_disabledTechs[16][30];                // +0x784, -1
    int m_disabledUnitCounts[16];               // +0xf04
    int m_disabledUnits[16][30];                // +0xf44, -1
    int m_disabledBuildingCounts[16];           // +0x16c4
    char m_basePriorities[16];                        // +0x1704
    int m_viewX;                             // +0x1714, -1
    int m_viewY;                             // +0x1718, -1
    ScenarioPlayerStart m_playerStarts[16];     // +0x171c
    int m_victoryConquest;                      // +0x18dc
    int m_victoryRuins;                         // +0x18e0
    int m_victoryRelics;                        // +0x18e4
    int m_victoryDiscoveries;                   // +0x18e8
    int m_victoryExploration;                   // +0x18ec
    int m_victoryGold;                          // +0x18f0
    ScenarioVictoryCondition m_individualConditions[16][12];   // +0x18f4
    int m_diplomacy[16][16];                    // +0x45f4, 3 (enemies)
    int m_alliedVictory[16];                         // +0x49f4
    int m_victoryAll;                           // +0x4a34
    int unk_0x4a38;                             // +0x4a38
    int unk_0x4a3c;                             // +0x4a3c
    char m_teamsLocked;                         // +0x4a40, a char: the game's start tests it (cmp, setne)
    // +0x4a41: the players of a team are allies in a game of the scenario of
    // more than three players (GameOptions' 0x60e580); +0x4a42: a team's
    // players are placed together (the world's new game). A byte, not a
    // bool: createGameOptions (0x5671a0) turns it into the options' bool
    // with cmp/setne, so a saved byte other than 0 and 1 becomes 1
    // there.
    bool m_playersChooseTeams;
    unsigned char m_randomStartPoints;
    char m_maxTeams;                            // +0x4a43, 4
    int m_disabledBuildings[16][30];            // +0x4a44, -1
    int m_rules[19];                            // +0x51c4
    int m_victoryType;                          // +0x5210
    int m_victoryAmount;                        // +0x5214, the score
    int m_victoryTime;                          // +0x5218
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ScenarioVictoryCondition) == 0x3c, "");
static_assert(offsetof(TribeScenario, m_individualConditions) == 0x18f4, "");
static_assert(offsetof(TribeScenario, m_teamsLocked) == 0x4a40, "");
static_assert(offsetof(TribeScenario, m_victoryType) == 0x5210, "");
static_assert(sizeof(TribeScenario) == 0x521c, "");
static_assert(sizeof(ScenarioPlayerStart) == 0x1c, "");
static_assert(offsetof(TribeScenario, m_disabledTechCounts) == 0x744, "");
static_assert(offsetof(TribeScenario, m_playerStarts) == 0x171c, "");
static_assert(offsetof(TribeScenario, m_diplomacy) == 0x45f4, "");
static_assert(offsetof(TribeScenario, m_disabledBuildings) == 0x4a44, "");
static_assert(offsetof(TribeScenario, m_victoryConquest) == 0x18dc, "");
static_assert(offsetof(TribeScenario, m_victoryAll) == 0x4a34, "");
static_assert(offsetof(TribeScenario, m_rules) == 0x51c4, "");
#endif
