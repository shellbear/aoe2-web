// world.h: the world of a game of this game (World, by RTTI; the old
// TRIBE_World), derived from BaseWorld (game/baseworld.h). Partly
// reconstructed: the class, its constructor and destructor, the reset of a
// game's data (slot 9), the function that adds its command-line options, and
// the small functions of the file that new_game calls (areAllies, the players'
// end and last index, 0x68ddb0, 0x689f90), and new_game itself (slot 2,
// 0x68ffd0, 27.8 KB of code). Not
// reconstructed yet: slot 15 (0x699f60) and its other slots.
//
// Original path: game/world.cpp is the path the file's checks pass; that it
// has this header is assumed.
//
// The layout is the constructor's (0x6889b0) and the destructor's
// (0x688ed0): 0x2dc bytes, the size World's deleting destructor (0x6892f0)
// frees. Game::createWorld makes one with new, which /sdl zeroes first.

#pragma once

#include <stddef.h>

#include <array>

#include "game/ai/aiexpert.h"
#include "game/ai/taiactns.h"
#include "game/ai/taiscript.h"
#include "engine/core/rect.h"
#include "game/baseworld.h"
#include "terraintables.h"

class CommandLine;

// Not reconstructed yet: what World owns (classes not known). +0x1f8 (0x1b0
// bytes, destructor 0x688e90); +0x204 (0xc bytes, 0x84cad0); +0x208 (deleted
// through its virtual destructor, slot 0); +0x20c (one byte, 0x4ed3a0);
// +0x2a4 (0x30 bytes, 0x864010); +0x2a8 (0x2c bytes, 0x84f060); +0x2ac
// (deleted through its slot 1).
class World;
class WorldPlayerKinds;
class TechTree;
class TechTreeLayout;
class TribeScenario;
class FilePath;
class RgeFile;
class TChat;
class CommHandler;
// The treaty: while it lasts every player is allied with every other; what
// they were is kept and given back when it ends (class name not known: the
// Definitive Edition's code for it lies in game/timermonitor.cpp, under no
// recovered name; ours is TreatyTimer). 0x1b0 bytes, at the world's +0x1f8.
// Its code here lies in game/world.cpp's.
class TreatyTimer {
public:
    // 0x688940: a treaty of a number of minutes, not begun.
    explicit TreatyTimer(int minutes);
    // 0x688e90: empties the views' shared records (RGE_View's 0x879470)
    // when +0x88 is set.
    ~TreatyTimer();
    // 0x689320: whether two places are allied, by the relations kept (a place
    // with itself always).
    bool areAllied(WorldPlayerIndexIncludingGaia a, WorldPlayerIndexIncludingGaia b);
    // 0x689560: whether each place from 1 to 8 is allied with a place, into
    // `allied` by the place's index.
    void getAllies(WorldPlayerIndexIncludingGaia player, int *allied);
    // 0x6894e0: getAllies for the place of the player the game views.
    void getViewedPlayerAllies(int *allied);
    // 0x6894b0: the time of its next warning: five minutes before its end,
    // then one minute before, then the end.
    int getNextWarningTime(int now);
    // 0x689860: begins it for the players at a time (milliseconds): keeps
    // each player's relations and flag at +0xf8, then makes every player
    // allied with every other; begun again (2), only the alliances.
    void begin(WorldPlayerKinds *players, int now);
    // 0x689620: ends it for the players: each player's flag at +0xf8 and
    // relations given back as kept, the views' shared records cleared when
    // asked and +0x88 is set; to begin again (2).
    void end(WorldPlayerKinds *players, bool clearRecords);
    // 0x689360: each player's town areas, once the game's screen has its
    // main view: 20 tiles about its first town centre (+0x8c) and, when
    // one player has two, about its second (+0x11c), each kept by the views
    // as a shared record; false, with nothing done, without the view.
    bool setUpTownAreas();
    // 0x6895c0: the area 20 tiles about an object, within the map's bounds.
    void getTownArea(Bounds *area, RGE_Static_Object *center, const Bounds *map);
    // 0x6896d0: whether a rectangle (a place and its half sizes, each
    // rounded down) meets the town area of a player not allied with a
    // player (the master objects' slot 9 asks it during a treaty).
    bool isInEnemyTownArea(int player, float x, float y, float radiusX, float radiusY);
    // 0x6899e0: its turn at the world's time (milliseconds), for the players:
    // the time left, the town areas once, then the warnings to the chat and
    // its end (state 3, when the world deletes it).
    void update(int now, WorldPlayerKinds *players);

    unsigned char m_relations[9][9];    // +0x0, each player's with each other
    int m_flags[9];                     // +0x54, each player's +0xf8
    int m_length;                       // +0x78, in seconds
    int m_nextWarning;                  // +0x7c
    int m_remaining;                    // +0x80, its length less the time it began at
    int m_state;                        // +0x84, 0 not begun, 1 on, 2 to begin again
    bool m_townAreasSet;                      // +0x88
    // +0x8c, +0x11c: the town areas, the player's index less one.
    Bounds m_townAreas[9];              // +0x8c
    Bounds m_secondTownAreas[9];        // +0x11c
    bool m_hasSecondTownAreas;          // +0x1ac
};
// The computer players' shared AI at +0x208 is the script reader
// (AIExpert, game/ai/aiexpert.h), and the one-byte object at +0x20c made
// with it sets up the scripts' globals (AIScriptGlobals,
// game/ai/taiscript.h). World's 0x6990c0 makes them on a host with a
// computer player, from the world's four numbers at +0x2b0, then sets the
// AI up.
// The AI's setup steps, each given the world and its shared AI (__cdecl),
// are in game/ai/taiscript.h and game/ai/taiactns.h.
class WorldPlayer;

// The sync log (0xaf53e8): the world's destructor tells it the world is gone
// (0x76e1b0).
class SyncLogger;
extern SyncLogger *g_syncLogger;

// The text of a key in the player's language, or "" (0x5554a0, __cdecl; in
// game/campaign/newdlccampaign.cpp's code; "SUDDEN_DEATH_MODE").
const char *GetString(const char *key);

class World : public BaseWorld {
public:
    // 0x68bcf0: a copy of the tech tree's layout with the places and statuses
    // for a civilization, null for a civilization past the data set's.
    TechTreeLayout *makeTechTreeLayout(int civilization);
    // 0x6889b0
    World();
    // 0x688ed0; slot 0 is the deleting destructor (0x6892f0).
    ~World() override;
    Result new_game(const ref_ptr<GameOptions> &options, bool unk, WorldPlayerIndexIncludingGaia player) override; // 0x68ffd0
    // Slot 5, 0x68d7f0: the base's, then the wonder's countdown and flags
    // reset, each player's first resources (200 food and wood, 100 stone
    // and gold, 100 of attribute 56) and its population room (the game
    // options' when below 25), the computers set up for the content (as
    // 0x68ddb0), and the terrain tables made when there are none.
    Result loadOrCreateScenarioEditorScenario(const ref_ptr<GameOptions> &options, unsigned int seed,
                                              unsigned char baseTerrain) override;
    // Slot 6 (0x68df70): the world's part of a saved game read back, what
    // save writes: the computer players' AI (made from the stream and set
    // up again), BaseWorld's, then World's own, each later field only from
    // the version that added it (older saves get defaults); the game
    // options' values set from it, the treaty begun again, the chat's lines.
    Result load(Stream *stream, int mpSave) override;
    // Slot 7 (0x68c110; BaseWorld's is empty): the treaty ended for the
    // players and let go of, and +0x1f4 (whether the game was cheated)
    // cleared.
    void vfunc_7() override;
    // Slot 9 (0x68bfb0): BaseWorld's, with what World owns at +0x208,
    // +0x20c and +0x2a4.
    void resetGame() override;
    // Slot 10 (0x699d30): the world's turn: BaseWorld's, then, when time
    // went on, the treaty's and the terrain tables'; a recorded game's
    // chapter written; then slot 15. Returns +0x78.
    int update(int unk) override;     // 0x699d30
    Result autoSave() override;         // 0x696c70
    int checkGameOver() override;            // 0x68af60
    void updatePlayerVisibility() override;           // 0x699f60
    Result loadScenario(const ref_ptr<ScenarioServer> &server, bool unk) override;  // 0x68dc00
    Result initPlayerType(Stream *stream, short index, int type) override;  // 0x68ceb0
    // 0x68d6e0: the map of the data file (a TRIBE_Map of the world's terrains
    // and sounds) at +0x84; its result.
    Result createMap(Stream *stream) override;
    Result initEffects(Stream *stream) override;    // 0x68c030, a TRIBE_Effects
    void createCommands(CommHandler *comm) override;  // 0x68bc40
    Result loadDatFile(Stream *stream, CommHandler *comm, bool unk) override;   // 0x68d100
    // 0x698e90: each player of the settings, made by the factory of its
    // kind, into the world's players; a second Gaia (the settings' first)
    // at +0x164; on a host whose players include a computer, the computer
    // players' AI first (0x6990c0); then +0xac's count of them (0x7d4890).
    void createPlayers(const std::vector<WorldPlayerSettings> &settings) override;
    // Slot 31: a scenario with a starting age for Gaia (its rule, 8): Gaia
    // given that civilization's masters (a new copy, or its own updated and
    // its objects told; those of the classes 0x72ed70 lists kept but for the
    // first civilization), and the age's technology.
    bool setupGaiaForScenario() override;           // 0x68fde0
    // Slot 33 (0x697800): the world's part of a saved game: whether the
    // computer players' AI is there (and then its two parts), BaseWorld's,
    // then World's own: the market, the time limit's clock, the teams, the
    // game options' values a saved game shows, and the chat's lines (none
    // in a multiplayer save).
    Result save(Stream *outfile, int mpSave) override;
    Result readScenario(Stream *infile, int version, bool forRandomMap) override;  // 0x696d10
    void writeAILog(FILE *file, int first) override; // 0x68fbc0

    // 0x689fd0: whether the players of two places are allied: what the
    // object at +0x1f8 says when there is one, else whether each player
    // counts the other as an ally.
    bool areAllies(WorldPlayerIndexIncludingGaia a, WorldPlayerIndexIncludingGaia b);
    // 0x68ac70: the ground cleared for an object of a player's master made
    // at a place (a building's init, a cliff): the objects within 4 tiles
    // whose masters overlap it and can be built on (or are walls under a
    // gate or class 52, or trees with at most 1 hit point left) are told to
    // go (slot 29), or with `remove` (or in program mode 4) deleted off
    // their tiles; but for masters other than 50 and 0x4a3, the first
    // class 37 object of 0x165 or 0x4a4 is kept.
    void clearUnderObject(WorldPlayerIndexIncludingGaia player, short masterId, float x, float y, bool remove);
    // 0x698e40: sends a cheat (kind 103's 6) from the world's own player.
    void sendCheat(short cheat);
    // 0x68a170: a cheat of a number for a player (TRIBE_Command::executeGame
    // calls it).
    void doCheat(WorldPlayerIndexIncludingGaia player, short cheat);
    // 0x697620: the players' teams made anew after a change of diplomacy
    // (TRIBE_Command::executeGame), unless the game's options lock them:
    // all to 1, then each player still in team 1 with players in team 1 it
    // is allied with both ways (both with +0xf8 set) gets a new team with
    // them, 2 to 5 then 1 again.
    void remakeTeams();
    // 0x68ca30, 0x698e70: a player's team (+0x2bc, by its place without
    // Gaia's); the setter returns 1.
    int getPlayerTeam(WorldPlayerIndexIncludingGaia player);
    int setPlayerTeam(WorldPlayerIndexIncludingGaia player, int team);
    // 0x68a070: each player's alliance with a player under the treaty
    // (from 1; the treaty's getAllies), when there is a treaty.
    void getTreatyAllies(WorldPlayerIndexIncludingGaia player, int *allied);
    // 0x68a050: the same for the player the game views, when there is a
    // treaty.
    void getViewedTreatyAllies(int *allied);
    // 0x68a0a0: the market's next adjustment of a price from the last one
    // (3 more) and the change of the price that follows (the difference's
    // whole part, a hundredth). Always 1. The trades counted are not used.
    int computePriceAdjustment(int trades, float adjustment, float *newAdjustment, float *change);
    // 0x68a100: whether a player's master of a number (an action master)
    // has a task of an action for a class of objects: 1 or 0.
    int masterHasTask(int player, int masterId, unsigned char action,
                      unsigned char objectGroup);
    // 0x68ca50: the market's price of a resource into `price` (-1 for one
    // it does not trade); raised after a buy (0x68cd50, to the maximum)
    // and lowered after a sale (0x68be50, to the minimum), back to the
    // start price when its trades are even, and the game told when it
    // changes.
    void getPrice(unsigned char attribute, float *price);
    // 0x699210: what a game's end records for the statistics and
    // achievements, once (Game's 0x639de0 calls it: at the end, and before a
    // restart): the players all of whose comm players left are told so, the
    // report made and handed to the provider's statistics.
    void reportGameEnd();
    // 0x68cb20: a player's total of the statistics' amounts 0x1f and 0x50
    // (it also asks for 0 and 1, unused); -1 for no such player.
    int getPlayerStatTotal(WorldPlayerIndexIncludingGaia player);
    // 0x68cb90: whether a player (with a team) has its team's highest total,
    // the first of its team who has it (1 or 0: an int, the executable's
    // callers store it as one).
    int isTopOfTeam(WorldPlayerIndexIncludingGaia player);
    // 0x68ccb0: a number of the market's for a
    // resource (0 +0x270, 1 +0x26c, 2 +0x274, 0x38 +0x278; 0 for another).
    int getWorldInventory(unsigned char attribute);
    void raisePrice(unsigned char attribute);
    void lowerPrice(unsigned char attribute);
    // 0x68c9f0: the index of the last player (the number of the world's
    // players, Gaia's place included, less one).
    WorldPlayerIndexIncludingGaia getLastPlayerIndex();
    // 0x68ca10: the index past the last player (the number of the world's
    // players, Gaia's place included).
    WorldPlayerIndexIncludingGaia getPlayerEnd();
    // 0x68ddb0: after 0x4f5960(0, 0, 0), each player for whom 0x74e020 says
    // so (a computer's) is set up for the game's content (0x743610); the
    // first failure is returned.
    Result setupComputerPlayersAi();
    // 0x68c170: next to a file, one of the same name ending in ".exp" (in
    // the saved games): the map's size, each terrain's name (a byte 1 then
    // its 13 characters; a 0 for one not loaded), each tile's terrain, the
    // heights as a grid a tile wider and higher than the map (each row's
    // last again, then the last row), and Gaia's trees (class 15) of its
    // two lists, counted, then each one's y and x. What the writes return
    // is let go.
    void exportMap(const char *name);
    // 0x698be0: the scenario written into a file (Game::saveScenario): the
    // file opened for writing and writeScenario's; with the option
    // EXPORTMAP the map is exported next to it (exportMap).
    Result saveScenario(const FilePath &path);
    // 0x69a0a0: the world's scenario written into an open file (the
    // editor's save), what readScenario and the scenario server read: the
    // version "1.21" and the header (ScenarioFileHeader) as they are; then
    // through the compressor the next object's id, the scenario's own part
    // (through a SerializeStream on a stream of its own), the map's part,
    // the player count and each player's slot 19 (from 1), each player's
    // objects of its lists +0x18 and +0x1c but dopplegangers (class 25)
    // and annexes (class 80 with a head building): x, y, z, id, master id
    // (2 bytes), state (1), facing (a moving object's, else its frame), its
    // frame (2: the sprite list's for its sprite when both are set) and its
    // carrier's id or -1; the player count again, each player's slot 21,
    // the triggers; then the AI scripts each player's rules file loads,
    // found by an expert set up as createAi does for the time it takes
    // (maxFacts m_aiExpertLimits[4] when g_readVersion < 12.4, the expansions'
    // names when the data set has package 3) and deleted after: whether
    // there are any, a parser's error flag (always 0: a script that fails
    // fails the write) and each file's name and bytes.
    Result writeScenario(const ref_ptr<RgeFile> &file);
    // 0x689ee0: adds a file to the CRC at +0x4 (the CRC carries on from
    // the value there).
    void addFileCrc(const FilePath &file);
    // 0x6990c0: the computer players' shared AI (+0x208), its one-byte
    // companion (+0x20c), and the AI's setup.
    void createAi();
    // 0x699d10: whether a treaty is on (+0x1f8, begun).
    int isTreatyOn();
    // 0x6899c0: the seconds left of the treaty (its m_remaining), 0 when
    // none is on (GameScreen's update shows them).
    int getTreatyRemaining();
    // The game's scenario at +0x1e4 (the world's new game reads it through
    // this cast; the member's type is not settled).
    TribeScenario *scenario() { return m_scenario.pointer; }

    int m_cheatCodesUsed;                      // +0x1f4
    TreatyTimer *m_treatyTimer;             // +0x1f8
    char m_version[5] = "1.21";         // +0x1fc
    TechTree *m_techTree;               // +0x204, the technologies (techtree.h)
    AIExpert *m_aiExpert;                // +0x208
    AIScriptGlobals *m_aiScriptGlobals;         // +0x20c
    int m_victoryType;                      // +0x210
    int m_artifactCount;                      // +0x214
    int m_ruinCount;                      // +0x218
    bool m_isCountdownVictory;                     // +0x21c
    float m_countdownClock;                    // +0x220, the time limit's seconds left (new_game)
    bool m_scoreDisplayOn;                     // +0x224
    bool m_timeDisplayOn;                     // +0x225, mTimeDisplayOn
    char m_controllingComputerPlayer;                     // +0x226, -1
    // +0x228 to +0x268: the market (the Definitive Edition's world_*_price,
    // *_price_delta and old_*_price_adj), which the constructor and the
    // resets set through the arrays: the start price, the bounds, the
    // step, the four prices (wood, food, stone, gold: the attributes 1, 0,
    // 2 and 0x38), then for each the trades counted (a buy up, a sale
    // down) and the last adjustment (0x68a0a0's).
    union {
        float m_marketPrices[8];             // +0x228, 1, 0.2, 99.99, 0.01, 1, 1, 1.3, 1
        struct {
            float m_startDefaultPrice;  // +0x228
            float m_minPrice;           // +0x22c
            float m_maxPrice;           // +0x230
            float m_priceDelta;         // +0x234
            float m_woodPrice;          // +0x238
            float m_foodPrice;          // +0x23c
            float m_stonePrice;         // +0x240
            float m_orePrice;           // +0x244
        };
    };
    union {
        int m_marketTradeCounts[9];               // +0x248
        struct {
            int m_woodPriceDelta;       // +0x248
            float m_oldWoodPriceAdj;    // +0x24c
            int m_stonePriceDelta;      // +0x250
            float m_oldStonePriceAdj;   // +0x254
            int m_foodPriceDelta;       // +0x258
            float m_oldFoodPriceAdj;    // +0x25c
            int m_orePriceDelta;        // +0x260
            float m_oldOrePriceAdj;     // +0x264
            int m_lastTradeUpdateTime;  // +0x268
        };
    };
    int m_worldInventory[4];                   // +0x26c, 2000 each
    int m_timeSlice;                      // +0x27c, 25
    int m_unitKillRate;                      // +0x280, 3
    int m_unitKillTotal;                      // +0x284, 6
    int m_unitHitPointRate;                      // +0x288, 300
    int m_unitHitPointTotal;                      // +0x28c, 600
    int m_razingKillRate;                      // +0x290, 3
    int m_razingKillTotal;                      // +0x294, 6
    // +0x298, zeroed as one word; its last byte (+0x29b) is a flag the map
    // in the corner reads (with it, a building of master 0x68 whose +0x228
    // is above 0 gets the largest mark: TRIBE_Diamond_Map_View's slot 56).
    union {
        int unk_0x298;
        struct {
            char unk_0x298_0[3];
            bool unk_0x29b;             // +0x29b
        };
    };
    // +0x29c: the time limit's two warnings given, which the constructor and the
    // new game zero as one word.
    union {
        int unk_0x29c;
        struct {
            bool m_scoreBelow500;       // +0x29c
            bool m_scoreBelow1000;      // +0x29d
            // +0x29e: the wonder's notices at 500 and 1000 given, zeroed
            // as one short (checkGameOver).
            union {
                short m_wonderNoticesGiven;
                struct {
                    bool m_wonderBelow500;      // +0x29e
                    bool m_wonderBelow1000;     // +0x29f
                };
            };
        };
    };
    float m_wonderCountdown;                    // +0x2a0, 5500, the wonder's countdown
    TriggerSystem *m_triggerSystem;             // +0x2a4
    TechTreeLayout *m_techTreeHelp;     // +0x2a8, the tech tree's layout (techtreelayout.h)
    RGE_Object_List *m_wonders;         // +0x2ac
    short m_aiExpertLimits[5] = {2500, 125, 100, 8, 120};  // +0x2b0
    std::array<int, 8> m_playerTeams;       // +0x2bc, 1 each; the players' teams (new_game)
};

// 0x689f90: a master's base armour and each of its armours' amounts set to
// 1000 (new_game calls it four times, for the monasteries of Capture the
// Relic).
void makeIndestructible(class RGE_Master_Combat_Object *master);

// Adds the category "World" and its options to the command line (0x68d0e0).
// The name is ours (game/world.cpp says what it must sort between).
void installWorldOptions(CommandLine *commandLine);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(World, m_version) == 0x1fc, "");
static_assert(offsetof(World, m_scoreDisplayOn) == 0x224, "");
static_assert(offsetof(World, m_marketPrices) == 0x228, "");
static_assert(offsetof(World, m_worldInventory) == 0x26c, "");
static_assert(offsetof(World, m_wonderCountdown) == 0x2a0, "");
static_assert(offsetof(World, m_aiExpertLimits) == 0x2b0, "");
static_assert(offsetof(World, m_playerTeams) == 0x2bc, "");
static_assert(sizeof(World) == 0x2dc, "");
#endif
