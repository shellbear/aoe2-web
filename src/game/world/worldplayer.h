// worldplayer.h: a player of a world of this game (WorldPlayer, by RTTI; the
// old TRIBE_Player), derived from WorldPlayerBase
// (game/world/worldplayerbase.h); WorldPlayerComputer, WorldPlayerGaia,
// WorldPlayerHumanOrCoop and WorldPlayerScenarioEditorPhantom derive from
// it (game/world/worldplayerfactory.h makes them). Partly reconstructed: the
// class, its constructor and destructor, and the small functions the world's
// new game calls (the computer's setup for the content, the diplomacy, the
// attributes it passes on, the search for an object of a kind).
//
// Original path: game/world/worldplayer.cpp is the path the file's checks
// pass (0x73c6b0, 0x741070 and on); that it has this header is assumed. Its
// code runs from about 0x73a9f0 to 0x74a7c0.
//
// The class is abstract (slots 84 and 85 are pure: each kind of player has
// its own). Its constructor is 0x73c6b0 (the base's, then the lists of its
// objects, the computer player's AI when a computer plays it on the host,
// and its diplomacy with every other player), its destructor 0x73d250;
// 0x73a9f0 (7,360 bytes, written) reads a saved player. The
// layout is the constructor's: 0x270c bytes (WorldPlayerGaia, made with
// std::make_shared, is 0x29b0; its constructor 0x7589c0 writes from +0x270c
// on). Only the members a written function or a caller reaches are named.
//
// The virtual functions: the slots it overrides, then the slots it adds (82
// to 102), each under the address of this class's code; their signatures
// are not known yet.

#pragma once

#include <stddef.h>

#include <unordered_set>
#include <vector>

#include "engine/result.h"
#include "game/ai/taimdmd.h"
#include "game/world/worldplayerbase.h"
#include "playerhistory.h"
#include "techtree.h"

class DlcOptions;
class RGE_Object_List;
class RGE_Static_Object;
class TechTreeLayout;
class World;
class WorldPlayer;

// Not reconstructed yet.

// The computer player's AI (TribeMainDecisionAIModule): game/ai/taimdmd.h.

// What the player's +0x1b18 lists (class not known; 0x1c bytes): an object
// of the player under attack, told on the player's turn while bit 4 of its
// flags is set (a sound, the minimap's flare, and a chat line naming the
// attacking player unless bit 8 is set), and kept for as many turns as
// +0x4 counts; the next at +0x18.
struct AttackAlert {
    int m_objectId;                     // +0x0
    int m_turns;                        // +0x4, taken off each turn, the entry freed below 0
    int m_player;                       // +0x8, the attacking player's index in the world
    float m_x;                          // +0xc, the attacked object's place
    float m_y;                          // +0x10
    // +0x14: 4 to be told; 1 the sound 0x10, 8 the sound 0x2f and the text
    // 0x912d, else the sound 0xf and the text 0x9128 with the player.
    unsigned char m_flags;
    char unk_0x15[0x3];
    AttackAlert *m_next;           // +0x18
};

// What a place of training makes, one entry for each master (class name not
// known; 0x38 bytes, a calloc'd array that the caller frees): the master's
// name, number and icon, its cost as shown (getDisplayCost), its help and
// its hotkey.
struct TrainableUnit {
    const char *m_name;                 // +0x0, the master's name's text
    short m_master;                     // +0x4
    short m_iconId;                     // +0x6
    short m_costType1;                  // +0x8
    float m_costAmount1;                // +0xc
    short m_costType2;                  // +0x10
    float m_costAmount2;                // +0x14
    short m_costType3;                  // +0x18
    float m_costAmount3;                // +0x1c
    LocalizedString m_help;             // +0x20
    int m_hotkeyId;                     // +0x34
};

// A diplomacy offer between the player and another (0x80 bytes; the
// Definitive Edition's names, from its save's "&(offer[i].sequence)" and
// the ones that follow). The constructor clears it word by word.
struct PlayerOffer {
    union {
        int m_words[0x20];
        struct {
            unsigned char m_sequence;           // +0x0
            unsigned char m_startedBy;          // +0x1
            char unk_0x2[0x6];
            unsigned int m_gameTime;            // +0x8
            unsigned char m_declare;            // +0xc
            unsigned char m_oldDiplomacy;       // +0xd
            unsigned char m_newDiplomacy;       // +0xe
            unsigned char m_oldIntelligence;    // +0xf
            unsigned char m_newIntelligence;    // +0x10
            unsigned char m_oldTrade;           // +0x11
            unsigned char m_newTrade;           // +0x12
            unsigned char m_demand;             // +0x13
            int m_gold;                         // +0x14
            char m_message[0x64];               // +0x18, saved with its length
            unsigned char m_status;             // +0x7c
        };
    };
};

// A number of another file's data: whether a computer may build a town
// centre at once (0xdd9f8c).
extern bool DAT_00dd9f8c;

// Defined in game/world/worldplayer.cpp.

class WorldPlayer : public WorldPlayerBase {
public:
    // 0x73c6b0: the base's, then the lists of its objects, the computer
    // player's AI when a computer plays it on the host, and an enemy of
    // every other player.
    WorldPlayer(World *world, const WorldPlayerSettings &settings);
    // 0x73a9f0: a player read back from a saved game: the base's part, then
    // what save (0x746100) wrote after it, every version's fields, and the
    // computer's AI its save holds.
    WorldPlayer(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index);
    ~WorldPlayer() override;                        // slot 0, 0x73d4c0 (deleting); 0x73d250
    void setGameStatus(int state) override;              // 0x748a40
    const char *vfunc_3(int unk) override;         // 0x73dc50
    void setDiplomacy(int player, int stance) override;   // 0x748980
    // Slot 6 (0x742b50): the computer player's AI set up, for a player
    // that has one (the world's new game calls it directly on each player):
    // its information AI's map size; its script (the scenario's for its
    // place, else its comm player's, the game's first for none or for
    // "random") given to the strategy AI; the difficulty logged; the town's
    // place; its feelings for each other player (itself, an enemy, an ally)
    // and whether they are unbounded (neither); the scenario's posture as
    // its personality; what it learnt of a named scenario read back. The
    // random numbers are held unsafe meanwhile.
    Result setupAI() override;
    int getStrategicNumber(int number) override;   // 0x748f90
    int processAIMessage(int from, int kind, int value1, int value2, int value3) override;  // 0x748940
    void tileExplored(int x, int y) override;          // 0x7489b0
    int getTotalDisplayCost(short master) override;           // 0x745060
    void resourceDroppedOff(int unit, int resource, int amount) override; // 0x7496a0
    RGE_Static_Object *placeObject(float x, float y, float z, short master, unsigned char state, float facing) override; // 0x7440e0
    Result scenario_save(Stream *outfile) override;  // 0x7484b0
    Result scenario_load(Stream *infile, float version, bool runningScenarioEditor) override;  // 0x747ce0
    Result scenario_postload(Stream *infile, TribeScenario *scenario, float version) override;  // 0x7482c0
    Result loadObjects(Stream *infile) override;   // 0x742160
    void setAttributeValue(short attribute, float value) override;         // 0x744400
    void setAttribute(short attribute, float amount, char collected) override;  // 0x73d7e0
    // Slot 26, its turn: once a second of the world's, its timeline's
    // point, its exploration and score attributes (22, 44), the attacks to
    // tell of, and whether it is out of the game (no object that keeps it
    // in; in a regicide game, no king), then the base's turn and, with the
    // random numbers kept, its AI's.
    void update() override;                      // 0x749750
    void updateDopplegangers() override;                      // 0x749f90
    Result save(Stream *outfile) override;         // 0x746100
    // A town centre (a nomad's cart, 0x1bc, for a human with attribute 82)
    // placed for a player that plays and has no objects, or none and a
    // start in a scenario that places teams together: at that start, else
    // at a random place 15 tiles at least from the edges (5000 draws at
    // most), finished at once; with no objects at all, a scout (the
    // civilization's) and attribute 84 villagers (male or female by a draw)
    // each at a random free place about it. The view put on the town
    // centre (or on the cart, or the first object), and player 1's on the
    // scenario's view in a scenario mode without teams placed together.
    void placeStart() override;                    // 0x7453a0
    // Slots 32 (0x744250) and 36 (0x73fc60): the base's, between the
    // garrison bonuses of its combat objects and buildings taken off
    // (0x8c7ad0) and given again (0x8c32d0; after slot 32 also the ships'
    // 0x8c7120), so that they follow the change.
    void ModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute) override;
    void ModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute) override;  // 0x7442e0
    void ModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute) override; // 0x744370
    void upgradeMasterObject(short id, short newId) override;                                   // 0x73f3d0
    void modifyResource(short resource, float amount, unsigned char add) override;
    void multiplyResource(short resource, float amount) override;                               // 0x73fcf0
    RGE_Static_Object *createObject(int id, float x, float y, float z, int announce) override; // 0x743f50
    void updateSelectionAbilities() override;                      // 0x73dc60
    // 0x7403b0: the cursor and help line of the game's modes that set
    // their own (placing, the orders' modes: by Game's +0xb8), else those
    // of the object under the pointer, from the game's interface tables
    // (with a selection the action table, else the select one) by its class
    // and its owner's relation, narrowed by what the selection can do
    // (+0x250): gathering, building, repairing, garrisoning, healing,
    // converting, unloading. With a selection that can do nothing there,
    // the select table again.
    int getPointerCursorAndHelp(int overObject, int object, int overTile, int tileX, int tileY, int *cursor,
                 int *text) override;
    // 0x742120: whether a master is 0x165 or 0x4a4 (a farm's other kinds
    // beside 0x32 and 0x4a3, FUN_004aa9c0's).
    static bool isDeadFarm(int id);
    // Slot 44 (0x73eba0): an order on a farm (masters 0x116, 0x165,
    // 0x4a4) rebuilds it where it stands (as 199, 0x32 and 0x4a3) when it
    // can pay, else the game tells why (0x7e); any other is the base's.
    bool orderSelection(RGE_Static_Object *target, float x, float y) override;
    // A trade ship's routes off the map
    // (TRIBE_Action_Offboard_Trade): 0x741070 a free route drawn for the
    // unit, -1 for none; 0x7412d0 a route's time (a random draw by the route);
    // 0x741190 and 0x744d40 its coming back, on a chosen route (paid) and on
    // a drawn one (marked taken, +0x266a).
    int pickFreeOffboardRoute(RGE_Static_Object *unit);
    int getOffboardRouteTime(int route);
    void sellOffboardCargo(int route, RGE_Static_Object *unit);
    void markOffboardRouteExplored(RGE_Static_Object *unit, int route);
    // What the game screen's commands 0xa3
    // (0x73fbd0) and 0xab (0x73f8c0) ask of the viewed player, with its
    // selected object.
    void toggleSelectionTownBell();
    void sendSelectionBackToWork();
    // What the commands 0x19 to 0x1b and 0x96 (the
    // units of level 4 and class 5 slot 39 finds, with a value: 0x813200)
    // and 0xa0 (0x73e820, the units of level 4) ask of the viewed player.
    bool sendSelectionTradeAttribute(int value);
    bool sendSelectionToDropOff();
    // 0x73ec70: the units of level 4 slot 39 finds ordered on a target by
    // the order 5 (0x8132b0), the first one's master for it acknowledging
    // it (slots 51 and 12); the main view's order
    // when the object under the point is the action 3's. Whether it was.
    bool FUN_0073ec70(RGE_Static_Object *target);
    // The main view's game modes' orders of the
    // selection, whether they were sent: 0x73e660 to a place (0x812150;
    // mode 0x64), 0x73eed0 to a place (0x813390 kind 0; modes 0x69, 0x7d),
    // 0x73f140 on a target (its units of class 4, master 0x39, by
    // 0x813030; mode 0x6e), 0x73ed40 on a target (its units of level 4 and
    // class 4, by 0x812cb0; mode 0x68).
    bool attackGroundWithSelection(float x, float y);
    bool unloadSelection(float x, float y);
    bool FUN_0073f140(RGE_Static_Object *target);
    bool repairWithSelection(RGE_Static_Object *target);
    // 0x73ea50: a building of a master (when it may build it, or a town
    // centre) sent to be built at a place by its selected villagers (a
    // fish trap, 199, by its boats; 0x812210); whether it was. The main view's game mode 7.
    bool buildWithSelection(short master, float x, float y, short unk);
    // 0x73ef70: a line of wall of a master from one tile to another sent to
    // be built by its villagers (0x8123e0); whether it was.
    // The main view's game mode 0x15.
    bool buildWallWithSelection(short master, int x1, int y1, int x2, int y2);
    // 0x73d6e0, 0x745c80: the base's, then (but for class 11) the AI is told
    // and the objects of classes 42 and 43, and the buildings whose master's
    // +0x21e is set, go into or out of +0x2694 and +0x26bc.
    RGE_Static_Object **addObject(RGE_Static_Object *object, int alive, int doppleganger) override;
    void removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry) override;
    void logAI(const char *format, ...) override; // 0x743bf0
    void notify(int object, int to, int message, int value1, int value2, int value3) override; // 0x7445d0
    // Slot 71 (0x744d00): one of its objects attacked: its AI's
    // information module sees the attacker and notes the attack.
    void objectAttacked(int object, int attacker) override;
    int isInTacticalGroup(int object) override;             // 0x742140
    void writeAILog(FILE *file, int first) override; // 0x743c60
    Result load_victory(Stream *infile, int mapPlayers, int withVersion) override;  // 0x743b10
    // 0x743690: the game's kinds of master object read as the base's
    // (0x74fe00) are, 15 a tree, 70 a combat object and 80 a building;
    // every other kind by the base's. Here a failure is the result.
    Result loadMasterObject(Stream *stream, short id, unsigned char type, MasterSprites *sprites,
                            MasterSounds *sounds);
    // Slot 75 (0x744540): its victory conditions, the game's.
    void createVictoryConditions() override;
    void openGatesForPathing(WorldPlayerIndexIncludingGaia player) override; // 0x745260
    void closeGatesForPathing(WorldPlayerIndexIncludingGaia player) override; // 0x73e610
    int closeGateById(int object) override;             // 0x73e5a0
    // 0x73e5e0, 0x745210: a unit made into the master it transforms to, if
    // it is open or (a building's test, slot 187) not being locked, and
    // 0x745100, which does it, with the objects in a closing gate's way
    // killed.
    bool closeGate(RGE_Static_Object *object);
    bool openGate(RGE_Static_Object *object);
    void transformUnit(RGE_Static_Object *object);
    int openGateById(int object) override;             // 0x7450b0
    // Slot 82 (0x73e9f0): a tribute of an amount of an attribute to a
    // player, with a fee, sent as a command (its command object's slot 6);
    // none of attribute -1 or no amount. Whether it was sent.
    virtual bool sendTribute(int toPlayer, int attribute, float amount, float fee);
    // Slot 83 (0x745ea0): once a saved game is read, technology 0x243's
    // effect applied again when the player has it (state 3).
    virtual void reapplyLoadedTech();
    // Slots 84 and 85 (pure; each kind of player's own: worldplayercomputer.h,
    // worldplayergaia.h, worldplayerhumanorcoop.h,
    // worldplayerscenarioeditorphantom.h): its colour, set again by the world
    // twice during its new game (0x737ae0), and its place in the scenario.
    // A human's or a computer's are its first comm player's; Gaia's are the
    // colour 6 and no place; the scenario editor's phantom's are its index
    // less one.
    virtual void resetColor() = 0;
    virtual ScenarioPlayerIndexNoGaia getScenarioPlayerIndex() = 0;
    // Slot 86 (0x73d7a0): an amount added to one of its attributes, sent
    // as a command (the AI's cc-add-resource).
    virtual void addAttribute(int attribute, int amount);
    // 0x741540 (a trigger's effect): an amount of a resource given to a player
    // of the world, when it has that place and is not out of the game.
    bool tributeResource(int player, unsigned int resource, float amount, int unk1, float feeRate);
    // Slot 87 (0x745b90): an AI event (a scenario trigger's) signalled to
    // the AI scripts (sendAIEvent).
    virtual void signalAIEvent(int event);
    // Slot 88 (0x73ded0): a build command for one of its units (a master
    // at a place, the build list's unique number; 0x812310); the tactical
    // AI's builders.
    virtual void build(int unit, int master, float x, float y, int uniqueBuildId);
    // Slot 89 (0x73df40): a build-wall command for one of its units (-1
    // for none): a master from one tile to another (0x812530); the AI's
    // build-wall.
    virtual void buildWall(int unit, int master, int x1, int y1, int x2, int y2, int unk);
    // Slot 90 (0x73e330): told of a build command that could not be carried
    // out (why, and what stood in the way, -1 for a town centre too many;
    // the master, the place, the unique number and the builder), which its
    // AI hears of.
    virtual void buildFailed(int reason, int obstacle, int master, float x, float y, int uniqueBuildId, int unit);
    // Slot 91 (0x745b30): told of one of its buildings finished (with its
    // unique number), which its AI's build module hears of.
    virtual void buildingFinished(RGE_Static_Object *building, int uniqueBuildId);
    // Slot 92 (0x7496c0): a train command of a master at a building
    // (0x812a40); the AI's train.
    virtual void trainUnit(int master, int building, int unk);
    // Slot 93: told of a train command its building could not take (empty
    // here, 0x73e3a0, which slot 96 shares).
    virtual void trainUnitRefused(int unk1, int master, int building, int unk2) {}
    // Slot 94 (0x745b70): a unit of a master made at a building
    // (TRIBE_Action_Make_Obj's 0x4bf580: the master, the building's id, the
    // action's +0x48 and the unit's id); its AI detasks the building.
    virtual void unitTrained(int master, int building, int unk, int unit);
    // Slot 95 (0x745e50): a research command sent for a technology at a
    // building (0x812de0; the AI's research action).
    virtual void researchTech(int tech, int building, int unk);
    // Slot 96: told of a research command its building could not take
    // (empty here, slot 93's code).
    virtual void researchTechRefused(int tech, int building, int unk1, int unk2) {}
    // Slot 97 (0x745b50): a technology researched at a building
    // (TRIBE_Action_Make_Tech's update: the technology, the building's id
    // and the action's +0x44); its AI detasks the building.
    virtual void researchDone(int tech, int building, int unk);
    // Slot 98 (0x748f70): the spies bought, as a command (0x8130e0); the
    // AI's spy.
    virtual void buySpies();
    // Slot 99 (0x748fb0, the same code as slot 100's, folded): a unit
    // ordered to a target, as slot 100. No caller found.
    virtual void vfunc_99(int unit, int target, int targetPlayer, float x, float y);
    // Slot 100 (0x748fb0, slot 99's code): a unit
    // ordered to a target (by their ids; the target's player and place),
    // the order passed to its command log (command 2). The tactical AI's
    // gatherers and hunters are sent with it.
    virtual void orderUnit(int unit, int target, int targetPlayer, float x, float y);
    // Slot 101 (0x744940): a notification passed to the computer player's
    // AI (notify's arguments): its tactical, information and diplomacy AIs.
    virtual void notifyAI(int object, int to, int message, int value1, int value2, int value3);
    // Slot 102 (0x4b0440, the linker's one body of one argument that returns
    // -1). No caller found.
    virtual int vfunc_102(int unk) { return -1; }

    // 0x73f600: once out, the other player with the highest attribute 68
    // + its index recorded in the history (event 0x14); 1, else 0.
    int recordDefeat();
    // 0x73f850: the age technologies after an age's attribute (23, 25, 58)
    // disabled in its tech tree (+0x1ae8; the techs of attributes 23 to 25).
    void disableAgesAfter(int attribute);
    // 0x73ff80: an object of a kind: the first one of that kind with the
    // state below 3 after `after` in the list of its objects, else the first
    // of that kind whose state is 2; NULL for none.
    RGE_Static_Object *findNextObjectOfMaster(short kind, RGE_Static_Object *after);
    // 0x743610: the computer player's setup for the content the game may
    // use: a failure when it has no AI.
    Result setupAiForContent(const DlcOptions *dlcOptions);
    // 0x745ee0: the age technologies up to an age's attribute (58, 25, 23,
    // 24, 39) researched through its tech tree (+0x1ae8); attribute 99 cleared.
    void researchAgesUpTo(int attribute);
    // The commands' (tcommand.cpp): a building's villagers sent back
    // to their work (0x741900); the two changes of diplomacy or the team's
    // settings (0x748da0; 0x745e90 only returns 1).
    void releaseGarrisonedVillagers(RGE_Static_Object *unit);
    // 0x73f310 (the tactical AI's step 15): a unit of its own given a
    // resource to carry (TRIBE_Command::setTradeAttribute, from its index).
    bool setUnitTradeAttribute(int unit, int resource);
    // 0x740010 (the AI's chat actions): the comm player that plays it (its
    // first; 0 for Gaia).
    void getCommPlayerIndex(CommPlayerIndexIncludingGaia *player);
    // 0x73e7e0 (the AI's delete-unit and delete-building): one of its own
    // buildings or combat objects (masters of the classes 80 and 70)
    // deleted, through the cancel command; whether it was.
    bool deleteObject(RGE_Static_Object *object);
    // 0x745d10: a master's (0) or a technology's (1) cost taken back out of
    // the pending debits, once its command is carried out.
    void releasePendingDebit(short id, int isTech);
    // 0x745bb0: a number of a master's paid costs given back to the
    // attributes.
    void refundMasterCost(short master, int count);
    // 0x7496f0: the population a master holds, as a negative number (its
    // held attributes 4 taken from 0); 0 for none.
    float getMasterPopulation(int master);
    // 0x7452b0: a number of a master paid for, when it can be: each of its
    // three costs that is paid comes out of the attributes. False when it
    // cannot be paid.
    bool payMasterCost(short master, float count, int unk);
    // 0x740230: the four resources a master's (0) or a technology's (1)
    // cost takes, added to the four.
    void getCost(short id, int isTech, short *food, short *wood, short *stone, short *gold);
    // 0x73da70: a master's (0) or a technology's (1) cost added to the
    // pending debits (+0x1a9c); 0x73db80: an amount added to one
    // resource's.
    void addPendingDebit(short id, int isTech);
    void addPendingDebitAmount(unsigned char resource, float amount);
    // A resource bought (0x73dfa0) or sold (0x748810) at the market, a
    // number of times, each time the trade's volume (+0x26f8) for its price
    // in gold (attribute 3) and the commodity fee (attribute 78); a buy
    // costs at least 25 gold.
    bool buyResource(unsigned char attribute, int times);   // 0x73dfa0
    bool sellResource(unsigned char attribute, int times);  // 0x748810
    // 0x749050, 0x749420: the town bell rung or stopped at a town centre
    // (by its id): its villagers within 25 tiles sent to the nearest
    // shelter with room (town centres, towers, castles, and for the
    // civilization 0x1c houses), or let out and sent back.
    void ringTownBell(int building);
    void stopTownBell(int building);
    // 0x741a30: what a place of training (a train location's number; 0x76
    // the villagers' buildings) makes: the masters available and enabled
    // that train there, and for 0x76 a town centre (0x26d) to build when
    // it has none and may build one (its attribute 48 clear); a calloc'd
    // list (any list it held freed first) and its count.
    void getTrainableUnits(TrainableUnit **units, short *count, short location);
    // 0x741ea0 (the game screen's buttons of a building): the technologies
    // available (state 1) that are researched at a place, in the same
    // entries (their number in m_master; the hot key's place holds their
    // number in the tech tree screen); a calloc'd list and its count.
    void getResearchableTechs(TrainableUnit **techs, short *count, short location);
    // 0x744d60: a master's cost as shown, the amounts times `multiplier`:
    // when it can afford the master, each amount above what it holds is
    // shown as what it holds and the rest is shown in gold (added to the
    // gold or to a free place; the third place takes it in place of its
    // amount). A place left below 1 is none (-1). Its name's text into
    // `name` when that is not NULL.
    void getDisplayCost(short master, const char **name, short *type1, short *amount1, short *type2,
                        short *amount2, short *type3, short *amount3, float multiplier);
    // 0x744fc0: whether a master is available (it has one and its +0x5a
    // is set; a town centre, 109, always). 0x744ff0: a master's cost as
    // shown (getDisplayCost, times 1) added to a set of amounts; the second
    // and fourth arguments are not read.
    int isMasterAvailable(int master);
    void addDisplayCost(int master, int unused1, class ResourceItem *cost, int unused2);
    // 0x73f490: the villagers (attribute 37) of the players not allied
    // with it and still playing; the spies' cost is multiplied by it.
    int getEnemyVillagerCount();
    // 0x73e3b0: whether it can pay for a number of a master, its
    // population included unless told not to, its resources less the
    // pending debits and the escrow when told to; the attribute missing
    // written to `missing` (-1 for none or for an unknown master).
    bool canAfford(short master, short *missing, float count, int ignorePopulation, int lessPending,
                   int lessEscrow);
    int makeOffer(short toPlayer, char sequence, char declare, char diplomacy, char intelligence, char trade,
                     char demand, short gold, void *message);
    int FUN_00745e90(char unk1, char unk2, char unk3, short unk4, void *data);
    // 0x745e80 (the AI's up-research-status): its tech tree's state of a
    // technology (0x84dd30, a jump to it), as a byte (0xff out of range).
    unsigned char getTechState(short tech);
    // Not reconstructed yet: a trade of a unit with the outside (0x748d50;
    // the command Offboard_Trade).
    void setOffboardRoute(int unk, RGE_Static_Object *unit);
    // 0x73db30: records its attributes 37 and 40 (as whole numbers) in its
    // history, or 0 and 0 while its attribute 11 is below 0; the last of
    // World::new_game's setup of each player.
    void recordStartingHistory();
    // 0x749020: a technology disabled (TRIBE_Effects' command 102, `f`), or
    // with `enable` made not available yet again (its tech tree's); the
    // number comes as an int, given on as its low unsigned 16 bits.
    void disableTech(int tech, unsigned char enable);
    // 0x7489d0: its diplomacy towards a player (1 and 2 enemy, 3 neutral, 4
    // and 5 allied), and the relation that follows from it.
    void setDiplomacy(WorldPlayerIndexIncludingGaia player, unsigned char diplomacy);
    // 0x748960: the same towards a player given as itself (its index).
    void setDiplomacyTowards(WorldPlayer *player, unsigned char diplomacy);
    // TRIBE_Command::executeGame's kinds 10, 13 and
    // 14): a resource's pending debit (+0x1a9c) lowered by an amount
    // (0x745de0); 0x73f950; farms queued (0x73dbb0, the count asked, below
    // 40 queued) and taken out of the queue again (0x745e10).
    void reducePendingDebit(unsigned char resource, float amount);
    void buyTreason();
    int queueFarms(int count);
    int unqueueFarms(int count);
    // 0x743230: a computer player's AI set up again on this computer when
    // it becomes the host (the comm handler's 0x57ea40), told what the
    // player sees and has.
    void setupAiOnHost();
    // 0x7400f0: the world (the out-of-class template that returns its
    // argument).
    World *getWorld();
    // 0x740100, 0x740140: the tile of its town centre (object 0x6d, a built
    // one), or of its place on the map when it has none.
    int getTownCenterX();
    int getTownCenterY();
    // 0x740180 (the AI's fact values and the market's panel ask it): the
    // price of a resource at the market, in whole units: to buy (1, the
    // price and its fee, attribute 78, at least 25) or to sell (2, the
    // price less its fee); the bare price for another kind.
    int getMarketPrice(int resource, unsigned char kind);
    // The farms queued at its mills (+0x2708, 0x7403a0; the panel of the
    // selected object and the farm's reseeding), and one taken from them
    // (0x749fa0: 0 when there is none, 1 otherwise). The gold a trade unit brings from a market or dock to its own
    // (0x73e0e0, by the distance; 100 without one of its own).
    int getFarmQueueCount();
    int takeQueuedFarm();
    int getTradeProfit(RGE_Static_Object *market);
    // The game screen's market buttons (0x6cc070): whether it has 100 of a
    // resource to sell, less what two kinds of
    // escrow keep (0x73e2e0); whether its gold (less the same) pays for 100
    // of a resource at the market's price (0x73e270, the amount 100 into
    // *amount).
    int canSellCommodity(unsigned char resource, int lessEscrow1, int lessEscrow2);
    int canBuyCommodity(unsigned char resource, int *amount, int lessEscrow1, int lessEscrow2);
    // The AI's can-spy: whether its gold (attribute
    // 3), less what two kinds of escrow keep when told to, is 400 or more
    // (0x73e550).
    int canAffordSpies(int lessEscrow1, int lessEscrow2);
    // 0x73e590 (the AI's research): whether it can research a technology
    // (its tech tree's 0x84d040, with the arguments as given).
    // `missing` gets the attribute short (the game screen's research
    // button shows it).
    bool canResearch(int tech, short *missing, int lessPending, int lessEscrow);
    // 0x73e700: a technology researched at the selected object when it is
    // a building (0x812d60); whether it was.
    bool researchAtSelection(int tech);
    // 0x73e740, 0x73f0a0 (the AI's buy-commodity and sell-commodity, the
    // game screen's market buttons): an amount (in hundreds) of a resource
    // (food, wood, stone, or 0x38) bought and sold at the selected object
    // (-1 for none) by a command; false for another resource.
    bool sendBuyCommand(unsigned char resource, int amount);
    bool sendSellCommand(unsigned char resource, int amount);
    // 0x748d30, 0x748f50: its intelligence and its trade with a player.
    void setIntelligence(short player, unsigned char value);
    void setTrade(short player, unsigned char value);

    PlayerTechTree *m_techTree;         // +0x1ae8, its technologies (the Definitive Edition's tech_tree)
    // +0x1aec to +0x1b20: the Definitive Edition's names.
    int m_fogUpdate;                    // +0x1aec
    int m_updateCount;                  // +0x1af0
    int m_enemyAlertCount;              // +0x1af4
    int m_regularAttackCount;           // +0x1af8
    unsigned char m_regularAttackFlag;  // +0x1afc
    float m_regularAttackX;             // +0x1b00
    float m_regularAttackY;             // +0x1b04
    int m_townAttackCount;              // +0x1b08
    unsigned char m_townAttackFlag;     // +0x1b0c
    float m_townAttackX;                // +0x1b10
    float m_townAttackY;                // +0x1b14
    AttackAlert *m_attackAlerts;       // +0x1b18
    int m_updateCountNeedHelp;          // +0x1b1c
    float m_updateTime;                 // +0x1b20
    TribeMainDecisionAIModule *m_ai;    // +0x1b24, a computer's on the host
    char unk_0x1b28[0x600];
    float m_ruinHeldTime;                   // +0x2128, -1 at first (the ruins held)
    float m_artifactHeldTime;                   // +0x212c, -1 at first (the relics held)
    PlayerHistory *m_history;           // +0x2130
    int m_updateHistoryCount;           // +0x2134
    int m_oldKills;                     // +0x2138
    int m_oldHitPoints;                 // +0x213c
    int m_oldRazings;                   // +0x2140
    int m_battleFlag;                   // +0x2144
    int m_razingsFlag;                  // +0x2148
    int m_totalKills;                   // +0x214c
    int m_totalHitPoints;               // +0x2150
    int m_totalRazings;                 // +0x2154
    int m_oldPlayerKills[9];            // +0x2158
    TechTreeLayout *m_techTreeHelp;        // +0x217c
    unsigned char m_chanceToDodgeMissiles;              // +0x2180, 100
    unsigned char m_chanceForArchersToMaintainDistance; // +0x2181, 100
    unsigned char m_diplomacy[9];       // +0x2182
    unsigned char m_intelligence[9];    // +0x218b
    unsigned char m_trade[9];           // +0x2194
    PlayerOffer m_offer[9];             // +0x21a0, by player index
    int unk_0x2620[9];                  // +0x2620
    int unk_0x2644[9];                  // +0x2644
    short m_fealty;                     // +0x2668
    unsigned char m_offboardTradeRouteExplored[0x14];       // +0x266a (DE's name)
    unsigned char m_offboardTradeRouteBeingExplored[0x14];  // +0x267e (DE's name)
    RGE_Object_List *unk_0x2694;        // +0x2694
    // +0x2698: a second point shaped like the retreat point below (an object
    // and a place), which the game screen's commands 0x2f and 0x7d read;
    // only the constructor writes it (as four words).
    union {
        int m_otherPointWords[4];       // +0x2698
        struct {
            int m_otherPointFlag;       // +0x2698, its object, 0 for none
            float m_otherPointX;        // +0x269c
            float m_otherPointY;        // +0x26a0
            float m_otherPointZ;        // +0x26a4
        };
    };
    // +0x26a8: the retreat point's command keeps here its flag's object and
    // the place (the constructor clears the four words).
    union {
        int m_retreatPointWords[4];     // +0x26a8
        struct {
            int m_retreatFlag;          // +0x26a8, the flag's object, 0 for none
            float m_retreatX;           // +0x26ac
            float m_retreatY;           // +0x26b0
            float m_retreatZ;           // +0x26b4
        };
    };
    unsigned char m_prodQueueOn;        // +0x26b8
    RGE_Object_List *m_gates;        // +0x26bc
    // +0x26c0: a computer may not build a town centre at once (a nomad map).
    int m_cpNomadTcBuildLock;
    bool m_suddenDeathCanBeEliminated;  // +0x26c4
    int m_openGatesForPathingCount;     // +0x26c8
    std::vector<bool> m_tcFlared;       // +0x26cc, one for each player of the world
    int m_maxTradeAmount;               // +0x26dc
    int m_oldMaxTradeAmount;            // +0x26e0
    int m_maxTradeLimit;                // +0x26e4
    int m_currentWoodLimit;             // +0x26e8
    int m_currentFoodLimit;             // +0x26ec
    int m_currentStoneLimit;            // +0x26f0
    int m_currentOreLimit;              // +0x26f4
    int m_commodityVolumnDelta;         // +0x26f8
    float m_tradeVigRate;               // +0x26fc
    int m_tradeRefreshTimer;            // +0x2700
    int m_tradeRefreshRate;             // +0x2704
    int m_farmQueueCount;               // +0x2708
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(WorldPlayer, m_techTree) == 0x1ae8, "");
static_assert(offsetof(WorldPlayer, m_ai) == 0x1b24, "");
static_assert(offsetof(WorldPlayer, m_ruinHeldTime) == 0x2128, "");
static_assert(offsetof(WorldPlayer, m_diplomacy) == 0x2182, "");
static_assert(offsetof(WorldPlayer, m_updateTime) == 0x1b20, "");
static_assert(offsetof(WorldPlayer, m_oldPlayerKills) == 0x2158, "");
static_assert(offsetof(WorldPlayer, m_offer) == 0x21a0, "");
static_assert(offsetof(WorldPlayer, m_offboardTradeRouteExplored) == 0x266a, "");
static_assert(offsetof(WorldPlayer, unk_0x2694) == 0x2694, "");
static_assert(offsetof(WorldPlayer, m_prodQueueOn) == 0x26b8, "");
static_assert(offsetof(WorldPlayer, m_tcFlared) == 0x26cc, "");
static_assert(offsetof(WorldPlayer, m_farmQueueCount) == 0x2708, "");
static_assert(sizeof(WorldPlayer) == 0x270c, "");
#endif
