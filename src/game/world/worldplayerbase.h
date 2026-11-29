// worldplayerbase.h: a player of a world (WorldPlayerBase, by RTTI; the old
// RGE_Player): its master objects, its objects, its attributes, its
// relations with the other players and what it sees of the map. The base of
// WorldPlayer (game/world/worldplayer.h). Partly reconstructed: the class,
// its constructor and destructor, the setters they call (the civilization,
// the view, the selection) and the small functions the world's new game calls
// (isComputer, the relations, the comm players that play it, 0x74e5c0).
//
// Original path: game/world/worldplayerbase.cpp is the path the file's checks
// pass (0x74e230); that it has this header is assumed. Its code runs from
// about 0x74a7c0 to 0x755df0, where game/world/worldplayerfactory.cpp starts.
//
// The class is abstract (slot 6 is pure). Its constructor is 0x74c420 (a
// player of a world from its setup: the world, then a setup whose +0x0 is
// the kind, +0x14 the civilization and +0x18 the index), its destructor
// 0x74c9d0, and 0x74a830 (7,152 bytes), the one that reads a saved
// player, are written. The layout below is the constructor's:
// 0x1ae8 bytes, where WorldPlayer's members start. The members are named
// where a written function or the Definitive Edition shows what they are. The Definitive Edition's WorldPlayerBase
// (Game/World/WorldPlayerBase.h: 107 slots against this build's 82, another
// layout) is a guide to names only.
//
// The virtual functions are declared in slot order, under the address of
// this class's code (0x8d6fc9, _purecall, for the pure slot). Many slots
// share small functions the linker folded with other classes' (0x43a3d0
// does nothing, 0x431a20 and 0x43c7b0 return a constant); their signatures
// are not known yet, so they are declared without arguments until written.

#pragma once

#include <stddef.h>
#include <stdio.h>

#include <vector>

#include "engine/reflect/pending.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "m_s_obj.h"
#include "colortable.h"
#include "masterplayer.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "victoryconditions.h"

// One of the comm players that play a player, as 0x74e9b0 and 0x74cbd0
// return it: a class of one pointer, which the executable returns in memory,
// as it does a class with a constructor. The class and its name are ours.
class CommPlayer;
class WorldPlayerCommPlayer {
public:
    WorldPlayerCommPlayer() {}

    CommPlayer *pointer;                // +0x0
};

class BaseWorld;
class Civilization;
class CommPlayer;
class RGE_Map;
class WorldPlayer;
class WorldPlayerBase;
struct WorldPlayerSettings;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// Not reconstructed yet.

// Two numbers of another file's data the constructor copies: the AI's
// pathing attempts (0xaad424, 6) and whether formations are automatic
// (0xaad448, 1).
extern int DAT_00aad424;
extern int DAT_00aad448;



// RGE_Master_Player, the template of a player of a civilization: masterplayer.h.

// The other objects a player owns (classes not known), each made by the
// constructor of WorldPlayerBase or of WorldPlayer and deleted by the
// destructor of WorldPlayerBase with its size.
// +0x24: the victory conditions (RGE_Victory_Conditions, victoryconditions.h).
// +0x28: what the player sees of the map (0x34 bytes; the old
// RGE_Visible_Map): made for the map and the player (0x881f10), destroyed
// by 0x882400. Every tile not seen yet (-1) explored (0x8824b0).
class RGE_Visible_Map {
public:
    // 0x881f10: a word for each tile of the map, each -1; the player's bit
    // (by its index) and its bit of the explored (16 higher), and their
    // complements. Its code lies in vismap.cpp.
    RGE_Visible_Map(RGE_Map *map, WorldPlayerBase *player);
    // 0x881fe0 (vismap.cpp; the players' loads, 0x742160 and
    // 0x74f540, make it so): read back what save wrote, its player by the
    // index read; before 11.8 the words were a byte each (0xff for -1).
    RGE_Visible_Map(Result *result, class Stream *stream, BaseWorld *world);
    // 0x883200 (vismap.cpp): what a saved game keeps of it (the player's
    // save, 0x751bd0, calls it): its size, the explored count (only while
    // the version read is 6.7 or more), its player's index (a short), then
    // its words when it has tiles.
    Result save(class Stream *stream);
    // 0x882400: the words let go of, the map and the player forgotten.
    ~RGE_Visible_Map();
    // 0x8824b0: every tile not seen yet explored, and the explored counted
    // again (0x882d40); the player's list of explored tiles marked (+0x4c).
    void explore_all();
    // 0x8834b0 (vismap.cpp): every tile in sight (its count the highest,
    // 0x7ffe) and explored, the player's bits or-ed into the tiles' rows
    // (g_unifiedVisMapRows), all of them counted explored.
    void see_all();
    // An object's sight added (the Definitive Edition's explore_terrain and
    // explore_terrain_sq), a circle of a radius (at most 20) about a tile,
    // or about its corner for an even object (0x882530), or a rectangle of
    // tiles (0x8827d0), with whether the world is seen from the player and
    // the object's number; the number of tiles explored for the first time
    // (RGE_Static_Object's slot 61 returns it). Each tile's word counts the
    // sights on it (at most 0x7ffe; -1 never seen); a tile seen for the
    // first time is added to the player's list of explored tiles (+0x40),
    // and to the viewed player's (+0x58) when it shares the player's sight;
    // the circle tells a computer player (slot 15) and explores the whole
    // of a building it finds (0x882e50).
    int explore_terrain(int x, int y, int radius, int even, int viewed, int objectId);
    int explore_terrain_sq(int left, int top, int right, int bottom, int viewed, int objectId);
    // 0x883540, 0x883690: a sight taken away again, the circle and the
    // rectangle (vismap.cpp).
    void unexplore_terrain(int x, int y, int radius, int even, int viewed, int objectId);
    void unexplore_terrain_sq(int left, int top, int right, int bottom, int viewed, int objectId);
    // 0x882a30: what the player sees of a tile, with those it shares sight
    // with: 15 in sight, -128 (0x80) explored, else 0.
    char get_visible(int x, int y);
    // 0x882d40: the tiles seen at least once counted (+0x18).
    void count_explored();
    // 0x882e50: each tile of a rectangle never seen explored but not in
    // sight (the building a sight finds); the number of them.
    int explore_terrain_sq_fogged(int left, int top, int right, int bottom, int viewed, int objectId);
    // 0x882d10: the share of the map explored (+0x18 over +0x1c).
    float explored_share();
    // 0x882df0 (the game's load, 0x631060, calls it): every tile explored
    // put on the player's list of explored tiles (+0x40), then the list's
    // +0xc set, as explore_all ends.
    void markExploredChanged();
    // 0x8829f0: the shape of a sight of a radius (clamped to 0 to 20), about
    // a tile or, `even`, about its corner (map.h's tables).
    struct TileSpan *getSightShape(int radius, int even);

    BaseWorld *m_world;                 // +0x0, the player's
    WorldPlayerBase *m_player;          // +0x4
    RGE_Map *m_map;                     // +0x8
    short *m_tiles;                     // +0xc, by row
    int m_width;                        // +0x10
    int m_height;                       // +0x14
    int m_exploredCount;                // +0x18, tiles seen at least once
    int m_tileCount;                    // +0x1c
    unsigned int m_bit;                 // +0x20
    unsigned int m_notBit;              // +0x24
    unsigned int m_exploredBit;         // +0x28
    unsigned int m_notExploredBit;      // +0x2c
    int unk_0x30;                       // +0x30
};
// +0x2c: the player's own buildings with the entry of the tiles' visibility
// rows each stands on (class name not known; 0x1c bytes; four parallel arrays
// of a capacity, the player's buildings only). Written in dopl_obj.cpp, where
// its code lies.
class BuildingTileList {
public:
    BuildingTileList(WorldPlayerBase *player, int capacity);   // 0x88b930
    ~BuildingTileList();                                        // 0x88c030
    // 0x88c170: a building added with its tile's entry (a wide combat
    // object's own +0x184 instead), the entry's players' bits 0x1ff01ff and
    // its id; 0 for another player's building or one already there.
    int addBuilding(class RGE_Static_Object *object, unsigned int *tile);
    // 0x88c220: the capacity grown by `more`, the entries kept.
    void grow(int more);
    // 0x88cb80: a building taken out (the last moved into its place), 0 for
    // one not there.
    int removeBuilding(class RGE_Static_Object *object);
    // 0x88c350: the world's turn's pass over the buildings' tiles: the
    // players that stopped seeing one get a doppleganger of it.
    void update();

    WorldPlayerBase *m_player;          // +0x0
    int m_capacity;                     // +0x4
    int m_count;                        // +0x8
    class RGE_Static_Object **m_objects; // +0xc
    unsigned int **m_tiles;             // +0x10, the entries of the visibility rows
    unsigned int *m_visibility;         // +0x14, the entries' bits when marked
    int *m_ids;                         // +0x18
};

// One of BuildingVisibilityList's buildings: where it stands (whole tiles)
// and the players' bits of its tiles' visibility when last seen. 0x10 bytes.
struct BuildingVisibilityEntry {
    class RGE_Static_Object *m_object;  // +0x0
    int m_x;                            // +0x4
    int m_y;                            // +0x8
    unsigned int m_visibility;          // +0xc
};

// +0x30: the player's buildings whose visibility to the others is followed
// (class name not known; 0x14 bytes): an array growing by 256, and for each
// whether the building is wider than a tile (its 2 by 2 tiles are then
// read). Written in comb_obj.cpp, where its code lies.
class BuildingVisibilityList {
public:
    explicit BuildingVisibilityList(WorldPlayerBase *player);  // 0x5a7460
    ~BuildingVisibilityList();                                  // 0x5a7540
    // 0x5a75b0: a building (a combat object) added where it stands, with
    // its last visibility (+0x184); wide when its radius is a tile or more.
    void addBuilding(class RGE_Static_Object *object);
    // 0x5a7640: each building's tiles' players' bits read again; a change
    // is told to the visible objects' table (0xde1164) and kept.
    void update();
    // 0x5a7710: a building taken out (the last moved into its place).
    void removeBuilding(class RGE_Static_Object *object);
    // 0x5a7770: the capacity made `capacity` (none for 0), the entries kept.
    void setCapacity(int capacity);

    WorldPlayerBase *m_player;          // +0x0
    int m_capacity;                     // +0x4
    int m_count;                        // +0x8
    BuildingVisibilityEntry *m_entries; // +0xc
    unsigned char *m_wide;              // +0x10
};
// +0x10c: 0x14 bytes (class not known), made by WorldPlayer's constructor
// for the player and 5: as many lists of 0xc-byte entries (as the unit
// manager's, map.h), 0x20 entries each to start with, with their
// capacities and counts. Its code lies in unitmanager.cpp.
class TileList;
class VisibleResourceLists {
public:
    // 0x8806b0 (unitmanager.cpp): the lists read back from a
    // saved game, what save wrote; the player kept once all are read.
    VisibleResourceLists(Result *result, class Stream *stream, WorldPlayerBase *player);
    VisibleResourceLists(WorldPlayerBase *player, int count);  // 0x880da0
    ~VisibleResourceLists();                                    // 0x880f00
    // 0x881070: an object (by its id) entered in the list of a resource
    // group, with its tile (WorldPlayer::createObject's for an object
    // tracked as a resource on a tile the player sees), the list doubled
    // when full.
    void addObject(int id, int group);
    // 0x881810: an object (by its id) taken off the list of a resource
    // group, the list's last entry moved into its place; its place, -1 when
    // it was not there, 0 when the list is empty.
    int removeObject(int id, int group);
    // 0x881730: the player's turn, with its list of the tiles it explored
    // (m_exploredTiles, +0x40): their objects tracked as resources entered
    // again (0x881070).
    void addObjectsOnTiles(TileList *changes);
    // 0x8815e0 (unitmanager.cpp): the nearest entry
    // of a resource group to a tile (in steps, the diagonal 1.4) that is
    // not among the ids given, its distance (255 at most) written into its
    // +0x4; NULL for none. The zone is passed but not used here
    // (UnitAIModule slot 16's search).
    struct UnitManagerEntry *findNearest(int x, int y, int zone, int group, int *exclude, int excludeCount);
    // 0x881a70 (unitmanager.cpp): what a saved game keeps of the lists (the
    // player's save, 0x751c32, calls it): their count, each one's capacity
    // and count, then each one's entries.
    Result save(class Stream *stream);

    struct UnitManagerEntry **m_lists; // +0x0
    int *m_capacities;                  // +0x4
    int *m_counts;                      // +0x8
    WorldPlayerBase *m_player;          // +0xc
    int m_listCount;                    // +0x10
};

// The two lists at +0x40 and +0x58 (class not known; 0x18 bytes; the
// Definitive Edition's is a list of pairs of ints behind a mutex): a
// capacity, a count and an array of as many pairs as the capacity, zeroed.
// Its constructor (0x74a7c0) and destructor (0x74c9b0) lie in this file.
struct TileListEntry {
    int m_x;
    int m_y;
};
class TileList {
public:
    TileList(unsigned int capacity);
    ~TileList();
    // 0x74d0c0: a pair added at the end (a tile's change of terrain passes
    // its place), the capacity doubled when it is full; +0x4 and +0x8 count
    // it.
    void add(int x, int y);
    // 0x74e550: empties the list, unless +0x10 is set; when +0xc was set,
    // also back to 512 pairs, zeroed, if it had grown larger, and +0xc
    // cleared (the world's turn, after each player's; the map in the corner
    // once it has drawn the changes).
    void clear();
    // 0x74ee30 (the information AI's update calls it on +0x40): the pairs
    // and their count (none while +0x10 is set).
    void getPairs(TileListEntry **pairs, int *count);
    // 0x74ee90: the number added since the last call, which it clears (0
    // while +0x10 is set).
    int takeAddedCount();

    unsigned int m_capacity;            // +0x0
    int m_count;                        // +0x4, the count
    int m_addedCount;                        // +0x8
    int m_shrinkOnClear;                        // +0xc
    int unk_0x10;                       // +0x10
    TileListEntry *m_pairs;          // +0x14
};

// A place the view was at (the old RGE_Player's view_stack: X and Y).
struct ViewPlace {
    float x;
    float y;
};

// Defined in game/world/worldplayerbase.cpp.

class WorldPlayerBase {
public:
    // 0x74c420: a player of a world from its setup (the kind, the
    // civilization, the index; the name its 0x6296b0 makes).
    WorldPlayerBase(BaseWorld *world, const WorldPlayerSettings &settings);
    // 0x74a830: a player read back from a saved game, what save (0x751f80)
    // wrote after the kind (which the factory reads), every version's
    // fields; the selection kept as ids until afterLoad (0x74fb20).
    WorldPlayerBase(Result *result, class Stream *stream, BaseWorld *world, WorldPlayerIndexIncludingGaia index);
    virtual ~WorldPlayerBase();                     // slot 0, 0x74cba0 (deleting); 0x74c9d0
    // Slot 1 (0x754f70; WorldPlayer's 0x748a40): told of a change of its
    // game's state (its turn passes 2 when its victory conditions are met).
    virtual void setGameStatus(int state);                  // 0x754f70
    // Slot 2 (0x74e700): the player resigns (RGE_Command 0x80d270 passes the
    // record's flag).
    virtual void resign(int unk);
    // Slot 3 (0x431a20 here, the linker's one body of one argument that
    // returns 0; WorldPlayer's 0x73dc50 gives an empty text): a text of the
    // player by a number. No caller found.
    virtual const char *vfunc_3(int unk) { return NULL; }
    // Slot 4 (0x74f230): whether it has the relation 1 (isNeutral, 0x74f440)
    // with every other player; the AI's update counts the computers that
    // pass as allied. TODO(decomp): this note or isNeutral's name is wrong.
    virtual int vfunc_4();
    // Slot 5 (0x43c7b0 here: nothing): its stance toward another player
    // set (WorldPlayer's sends it as a command; the AI's set-stance).
    virtual void setDiplomacy(int player, int stance) {}
    // Slot 6: the player's AI set up (0x742b50, WorldPlayer's).
    virtual Result setupAI() = 0;
    // Slot 7 (0x754cb0): an order to one of its units (the player, the
    // unit, the order's kind, its target and the target's player, a place
    // and a range, two flags and a priority: the unit AI's slot 4), passed
    // on to the command's queueAIOrder (0x808d10).
    virtual void unitOrder(int player, int unit, int kind, int target, int targetPlayer, float x, float y, float z,
                           float range, int isImmediate, int atFront, int priority);
    // Slot 8 (0x7511f0): an order of the player's AI to one of its units:
    // the unit, the order, its target and the target's player, a place, a
    // range, two flags and a priority (RGE_Command 0x80a2f0 carries them).
    virtual void aiOrder(int issuer, int unit, int order, int target, int targetPlayer, float x, float y, float z,
                         float range, int isImmediate, int atFront, int priority);
    // Slot 9 (0x43a3d0, the empty body of one argument; WorldPlayer keeps it).
    virtual void vfunc_9(int unk) {}
    // Slot 10 (0x4b0440 here: -1): one of its AI's strategic numbers.
    virtual int getStrategicNumber(int number) { return -1; }
    // Slot 11 (0x754c50): the same as slot 45 (an order of one of its units
    // on a target at a place; the tactical AI's villagers sent to drop off
    // what they carry).
    virtual bool vfunc_11(class RGE_Static_Object *unit, class RGE_Static_Object *target, float x, float y);
    // Slot 12 (0x754c20): waypoints (x, y, z, as shorts) of an object (its
    // number) passed to the command's 0x808c90 with the player's index
    // (the tactical AI's addWaypoint).
    virtual void sendAddWaypoints(int object, unsigned short (*waypoints)[3], int count);
    // Slot 13 (0x751280): waypoints (x, y, z, as shorts) added to an
    // object's way, by the object's number.
    virtual void addWaypoints(int object, unsigned short (*waypoints)[3], int count);
    // Slot 14 (0x4773d0 here, returns 0; WorldPlayer's 0x748940 passes it
    // to its AI, TribeMainDecisionAIModule's 0x515fe0): a message to the
    // player's AI from a player: its kind (6 a relation with a player, 7 a
    // tribute's amount...) and three values.
    virtual int processAIMessage(int from, int kind, int value1, int value2, int value3) { return 0; }  // 0x4773d0 (folded)
    // Slot 15 (0x43c7b0 here, nothing; WorldPlayer's 0x7489b0 passes it to
    // its AI's +0x2788, 0x50dd60): a tile the player explored for the first
    // time (vismap.cpp's explore_terrain tells a computer player).
    virtual void tileExplored(int x, int y) {}            // 0x43c7b0
    virtual int getTotalDisplayCost(short master) { return -1; }  // 0x4b0440 (folded)
    // Slot 17 (0x43c7a0 here, nothing; WorldPlayer's 0x7496a0 passes it
    // to its AI's tactical module, 0x535860): an amount of a resource one
    // of its units dropped off (TRIBE_Action_Build, a drop site built).
    virtual void resourceDroppedOff(int unit, int resource, int amount) {}
    // Slot 18 (0x750730): an object of a master placed from a scenario: when
    // the state is 7 or more it goes (its slot 29), 3 to 6 it dies (its slot
    // 30), else it is given its facing.
    virtual RGE_Static_Object *placeObject(float x, float y, float z, short master, unsigned char state, float facing);
    // Slots 19 to 22: a player's parts of a scenario file, not of a saved
    // game: BaseWorld's slots 34 and 35 call them (the Definitive Edition's
    // scenario_save, scenario_load, its leaveBuildingDopplegangers and scenario_postload).
    // Slot 19 (0x754770, the linker's one body: a success) writes nothing
    // here; slot 20 (0x753690) reads what versions up to 1.05 keep with the
    // player; slot 21 (0x754300) writes, and slot 22 (0x753c00) reads, the
    // part after the world's.
    virtual Result scenario_save(class Stream *outfile);
    virtual Result scenario_load(class Stream *infile, float version, bool runningScenarioEditor);
    virtual Result scenario_postsave(class Stream *outfile);
    virtual Result scenario_postload(class Stream *infile, class TribeScenario *scenario, float version);
    // Slot 23 (0x74f540; WorldPlayer's 0x742160): the second part of a
    // saved player read back, once its factory has made it from the
    // stream: its master objects (each by its kind, 0x74fe00), what it
    // sees of the map and its lists of objects.
    virtual Result loadObjects(class Stream *infile);
    // Slot 24 (0x750f70): an attribute set to a value; slot 25 (0x74cfe0):
    // an amount added to an attribute, with whether it was collected (1:
    // also counted in the totals collected, which only WorldPlayer's
    // override does; World::new_game passes 0).
    virtual void setAttributeValue(short attribute, float value);
    virtual void setAttribute(short attribute, float amount, char collected);
    // Slot 26 (0x755590; WorldPlayer's 0x749750): the player's turn (the
    // world's slot 10 has each player take it in order).
    virtual void update();                          // 0x755590
    virtual void updateDopplegangers();                          // 0x755710
    // Slots 28 to 30: the player's parts of a saved game, in the order the
    // world's save writes them (the Definitive Edition's save, save2 and
    // save_info): its own data and objects (0x751f80; WorldPlayer's
    // 0x746100), then more (0x7514f0), then, once every player has written
    // those, its information (0x753530).
    virtual Result save(Stream *outfile);             // 0x751f80
    virtual Result save2(Stream *outfile);            // 0x7514f0
    virtual Result save_info(Stream *outfile);        // 0x753530
    // Slot 31: what the world's new game has each player do once the
    // players are set up.
    // Slot 31 (empty here, 0x44a090): at the end of the world's new game,
    // the player's start: WorldPlayer places its town centre and first
    // units when it has none and puts its view on them.
    virtual void placeStart() {}
    // Slots 32 to 37, the effects' commands on the player (RGE_Effects'
    // slot 2): an attribute of its master objects of a number or a class set,
    // raised by or multiplied by an amount (the Definitive Edition's names);
    // a master object upgraded to another; a resource set or raised, and
    // multiplied.
    virtual void ModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute);       // 0x750970
    virtual void ModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute);  // 0x750b70
    virtual void ModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute); // 0x750d70
    virtual void upgradeMasterObject(short id, short newId);                                   // 0x74e030
    // Slot 36 (0x74e740): a resource set to an amount (slot 24), or with
    // `add` raised by it (slot 25).
    virtual void modifyResource(short resource, float amount, unsigned char add);
    virtual void multiplyResource(short resource, float amount);                               // 0x74e800
    // Slot 38 (0x7506e0): makes an object of a kind at a place (its master's
    // make_new_obj); the object, NULL without that master. `announce` is
    // WorldPlayer's: the world told of the new object (a building then
    // finished at once).
    virtual RGE_Static_Object *createObject(int id, float x, float y, float z, int announce);
    // Slot 39 (0x74ef20): the selection's objects that are alive (state
    // 2), its own (or anyone's with `anyOwner`), of a selection level of at
    // least `minLevel` (3 for -1; any for player 0), of a class, a master
    // and a unit level (-1 for any; the class and master compared by their
    // low byte), of masters from 0x28 on, not of class 0x3a with `filter`,
    // not busy in a group with `filter` 2, with one of `traits` (0 for
    // any): into the shared table g_foundSelectedObjects, *list and *count; whether
    // there were any.
    virtual bool findSelectedObjects(RGE_Static_Object ***list, short *count, short minLevel, short objectClass, short id,
                          short unitLevel, char anyOwner, char filter, unsigned int traits);
    virtual void updateSelectionAbilities() {}                        // 0x44a090
    // Slot 41 (0x74ee70): what the pointer is over, told each frame by the
    // view's drawing (0x87e9b0): an object (and its number), a tile; the
    // cursor to show and the number of the help line's string (-2 for
    // none). Whether it gave one: here none (cursor 0).
    virtual int getPointerCursorAndHelp(int overObject, int object, int overTile, int tileX, int tileY, int *cursor,
                         int *text);
    // Slot 42 (0x74da80): the units slot 39 finds sent to a place, or to a
    // target (RGE_Command::commandMove; the main view's order to a tile);
    // whether there were any.
    virtual bool moveSelection(RGE_Static_Object *target, float x, float y);
    // Slot 43 (0x74db80): the units slot 39 finds given an order (kind 2,
    // 0x809e50) on a target or a place (the first one's slot 51 asked
    // first, and what it gives told the player by its slot 12), and each
    // sent the player's notice 0x2bd of the target when there is one;
    // whether there were any (the diamond map's slot 60).
    virtual bool sendSelectionToWork(RGE_Static_Object *target, float x, float y);
    // Slot 44 (0x74d9a0): the units slot 39 finds ordered on a target at
    // a place (0x809900; the main view's order on an object); whether it
    // was.
    virtual bool orderSelection(class RGE_Static_Object *target, float x, float y);
    // Slot 45 (0x74db20): an order of one of its units on a target at a
    // place (0x809900; the tactical AI's task 16).
    virtual bool vfunc_45(class RGE_Static_Object *unit, class RGE_Static_Object *target, float x, float y);
    // Slot 46 (0x74dee0): its selection (findSelectedObjects from level 3) stopped:
    // the first object's slot 47, and a stop of them all sent (0x809cb0;
    // the game screen's command 5); false for no selection.
    virtual bool stopSelection();
    // Slot 47 (0x74dd90): an object of one of its masters placed at a
    // place (0x809220; the main view's mode 1); 0 for none (-1) or a master
    // it does not have.
    virtual bool sendCreateObject(short masterId, float x, float y, float z);
    // Slot 48 (0x74d4c0): a resource (0 food, 1 wood, 2 stone, 3 gold) of
    // an amount given to it (0x808c40), unless the resource is -1 or the
    // amount 0; whether it was.
    virtual bool sendAddResource(int resource, float amount);
    // Slot 49 (0x74d880): a gift of an amount of an attribute to a player
    // (the command's slot 4), when it has that much; whether it was.
    virtual bool giveAttribute(int toPlayer, int attribute, float amount);
    // Slot 50 (0x428c50, the linker's one body that returns false; WorldPlayer
    // keeps it).
    virtual bool vfunc_50() { return false; }
    // Slot 51 (0x74de00): it resigns, as a command from a comm player
    // (0x809ba0), unless +0x35 is set; whether it did. The AI's resign.
    virtual bool sendResign(CommPlayerIndexIncludingGaia player, int unk);
    // Slot 52 (0x74d510): the units slot 39 finds (the player's own,
    // selected) sent to a place (0x8095b0); the main view's shift-click on a
    // tile.
    virtual bool addSelectionWaypoint(float x, float y, float unk);
    // Slot 53 (0x74df60): the stance of the units of level 4 and class 4
    // slot 39 finds set (0x809d50; the game screen's stance buttons).
    virtual bool setSelectionStance(unsigned char stance);
    // Slots 54 (0x74d8e0) and 55 (0x74d720): the units slot 39 finds
    // ordered on a target (0x8096c0, 0x809280; the main view's game modes
    // 0x6b and 0x6a); whether they were.
    virtual bool guardWithSelection(class RGE_Static_Object *target);
    virtual bool followWithSelection(class RGE_Static_Object *target);
    // Slots 56 to 58 (0x74d5b0, 0x74d650, 0x74dcf0): the units of level 4
    // slot 39 finds sent the main view's `count` places (xs, ys; the
    // command's 0x808df0, with a target 0x808f60, 0x809a30); whether there
    // were any. The game modes 0x89 (56, with an enemy's object 57) and
    // the mode 0x6d (58).
    virtual bool attackMoveWithSelection(unsigned char count, float *xs, float *ys);
    virtual bool attackMoveTargetWithSelection(class RGE_Static_Object *target, unsigned char count, float *xs, float *ys);
    virtual bool patrolWithSelection(unsigned char count, float *xs, float *ys);
    // Slot 59 (0x74de40): the units slot 39 finds sent to a place
    // (0x809bf0; the main view's game mode 0x6c); whether they were.
    virtual bool scoutWithSelection(float x, float y);
    // Slots 60 to 63, the game screen's group buttons: 60 (0x74d7b0), the
    // units of level 4 slot 39 finds given a formation (the command 0x17,
    // 0x809340); 61 (0x4b0ab0), nothing (true); 62 (0x74dff0), a group and
    // an angle (the command 0x19, 0x809e00); 63 (0x74d490), a group (the
    // command 0x1a, 0x808c00); the commands made through the world's
    // +0xc0. True but for slot 60 finding none.
    virtual bool setSelectionFormation(int formation);
    virtual bool vfunc_61(int group) { return true; }
    virtual bool wheelGroup(int group, int angle);
    virtual bool aboutFaceGroup(int group);
    // Slots 64 to 66: a group locked (0x74d970, the command 0x1e, 0x809780),
    // the player's formations' distances (0x74d840, 0x1c, 0x809400) and
    // whether they form on their own (0x74d6f0, 0x1d, 0x8090e0).
    virtual bool lockGroupFormation(int group, int locked);
    virtual bool sendFormationParameters(int lineRatio, int columnRatio, int minColumnDistance, int columnToLineDistance,
                          float influenceDistance, unsigned char breakBySpeed);
    virtual bool setAutoFormations(int autoFormations);
    // Slot 67 (0x74cf80): takes an object in: counts it for its master,
    // adds it to the list of its kind (+0x1c alive, +0x20 a doppleganger,
    // else +0x18) and tells the world; its list's entry is returned, which
    // the object keeps. Slot 68 (0x751420): the reverse.
    virtual RGE_Static_Object **addObject(RGE_Static_Object *object, int alive, int doppleganger);
    virtual void removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry);
    // Slot 69: a line for the computer player's log (0x44a090: none).
    virtual void logAI(const char *format, ...) {}
    // Slot 70 (0x4b0a30): a notification of an event of an object (its
    // number first; the message, e.g. 0x201, 0x212, 0x20a for a tribute).
    virtual void notify(int object, int unk2, int message, int unk4, int unk5, int unk6) {}
    // Slot 71 (0x43c7b0 here, nothing): one of its objects attacked (its
    // number, and its attacker's; a combat object's damage, slot 31).
    virtual void objectAttacked(int object, int attacker) {}
    // Slot 72: whether its AI has an object in a tactical group (0x431a20: no).
    virtual int isInTacticalGroup(int object) { return 0; }
    // Slot 73 (0x43c7b0 here, nothing; WorldPlayer's 0x743c60): the
    // player's part of the AI log, the first time with 1.
    virtual void writeAILog(FILE *file, int first) {}   // 0x43c7b0
    // Slot 74 (0x7504a0; WorldPlayer's 0x743b10): its victory conditions
    // read back from a saved game (the Definitive Edition's load_victory;
    // 0x74fb20 passes 0 and 1), the result theirs.
    virtual Result load_victory(class Stream *infile, int mapPlayers, int withVersion);
    // Slot 75 (0x751120): its victory conditions made (the constructor's
    // last call but one).
    virtual void createVictoryConditions();
    // Slots 76 and 77 (0x43a3d0 here, nothing; WorldPlayer's 0x745260 and
    // 0x73e610): around the turn of a player (itself, or an ally both
    // ways), this player's gates that let that player through are taken off
    // the obstruction manager, and put back (the world's slot 10).
    virtual void openGatesForPathing(WorldPlayerIndexIncludingGaia player) {} // 0x43a3d0
    virtual void closeGatesForPathing(WorldPlayerIndexIncludingGaia player) {} // 0x43a3d0
    // Slots 78 (0x431a20: 0, one argument) and 79 (0x43c7b0: nothing, two
    // arguments), which no player overrides.
    virtual int vfunc_78(int unk) { return 0; }
    virtual void vfunc_79(int unk1, int unk2) {}
    // Slots 80 and 81: a gate of a number locked and unlocked (0x431a20: no).
    virtual int closeGateById(int object) { return 0; }
    virtual int openGateById(int object) { return 0; }

    // 0x74e020: whether a computer plays it (its kind is 3). The callers
    // test the whole register.
    int isComputer();
    // 0x74edd0: an attribute's value into `value`; 0 (and nothing written)
    // for a number out of range.
    int getAttribute(short attribute, float *value);
    // 0x74e5c0: tells each of its objects, from the last, its slot 29 (what
    // the world's slot 9 has each player do before letting them go).
    void flagObjectsForDeletion();
    // 0x74e9b0: the first of the comm players that play it. 0x74cbd0: the
    // same into `player` (which it returns), after asking that comm
    // player's place in the scenario.
    WorldPlayerCommPlayer getFirstCommPlayer();
    CommPlayer *&getFirstCommPlayerWithPlace(CommPlayer *&player);
    // 0x754e60: its colour, the world's colour table of an index, then the
    // colour it is drawn in (0x754e90): its own, or with the option 8 on and
    // outside the program mode 4, the viewed player's colour for itself
    // (table 0) or its relation's with this player (table 3 allied, 6
    // neutral, 1 enemy). Gaia keeps its own.
    void setColor(int index);
    void updateDisplayColor();
    // 0x74ea30: the comm players that play this player (the comm players'
    // 0x5984b0 with its index).
    std::vector<CommPlayer *> getCommPlayers();
    // 0x74e8b0: those of them that pass the comm players' test 0x598800.
    std::vector<CommPlayer *> getActiveCommPlayers();
    // 0x74f2b0: whether it is allied with the player of an index: itself,
    // or another player of the world it has the relation 0 with.
    bool isAlly(WorldPlayerIndexIncludingGaia other);
    // 0x74f290: isAlly of another player.
    bool isAllyOf(WorldPlayerBase *other);
    // 0x74f300: isEnemy of another player (the information AI asks it of
    // an object's owner).
    bool isEnemyOf(WorldPlayerBase *other);
    // 0x74ee00: the number of its colour, -1 without one. Defend the
    // Wonder's defender is the player with the lowest below 100.
    int getEntryNumber();
    // 0x74ee20, 0x74eeb0: whether the player dropped out of the game, and
    // whether it resigned (+0x37 and +0x36, the save's resigned_dropped;
    // the vote controller's 0x599110 asks them). The names are ours.
    unsigned char isDropped();
    unsigned char isResigned();
    // 0x74eae0 (the AI's fact values ask it): its escrow of a resource
    // (+0x1aac, 0 to 3; 0 for another).
    // 0x74eab0: its pending debit of a resource (+0x1a9c, 0 to 3; 0 for
    // another).
    float getPendingDebit(int resource);
    float getEscrow(int resource);
    // 0x74f3b0 (the AI's can-build and build ask it): whether a master of
    // its (by its number; through its base master, and a building's head
    // unit's) is available: a town centre (0x26d) always while it has
    // none (0x6d).
    int isMasterAvailable(int master);
    // The AI's release-escrow (0x751330) and set-escrow-percentage
    // (0x754d60): a resource's escrow (0 to 3) emptied, and its escrow
    // percentage set (0 to 100, kept as a fraction).
    void releaseEscrow(int resource);
    void setEscrowPercentage(int resource, int percent);
    // 0x7511b0: the game screen's hotkey 0x40 (by
    // +0x11c and +0x120).
    int popViewPosition();
    // 0x755730, 0x7555f0: the counts of its objects of a master (by its id;
    // a copy counts as its original, a stacked building as its stack unit)
    // and of the master's class change by `delta`, all of them or the
    // finished ones. A head building without annexes counts by master only.
    void changeObjectCount(unsigned int masterId, short delta);
    void changeFinishedObjectCount(unsigned int masterId, short delta);
    // 0x74f320: whether the player of an index is its enemy: another player
    // than itself and Gaia, of the world, it has the relation 3 with.
    bool isEnemy(WorldPlayerIndexIncludingGaia other);
    // 0x74f440: whether the player of an index is neutral to it: another
    // player than itself and Gaia, of the world, it has the relation 1 with.
    bool isNeutral(WorldPlayerIndexIncludingGaia other);
    // 0x74f420: isNeutral of another player (the tactical AI's groups ask
    // it of a target's owner, the panel of the selected object too).
    bool isNeutralOf(WorldPlayerBase *other);
    // 0x74f370: whether it plays: a human's (1) or a computer's (3).
    bool isPlaying();
    // 0x751360: what it sees of the map (+0x28) made anew for the world's
    // map, as each player does after the map is made anew (the world's
    // 0x7359d0).
    void remakeVisibleMap();
    // 0x751320: its relation with the player of an index (0 allied).
    unsigned char getRelation(WorldPlayerIndexIncludingGaia other);
    // 0x751300: its relation with another player (getRelation of its index).
    unsigned char getRelationWith(WorldPlayerBase *other);
    // 0x750590: the effects' command 2 (RGE_Effects' slot 2): a master
    // object made available or not (its 0x898930), but for a town centre
    // (0x26d) in the game mode 11.
    void enableMasterObject(short id, unsigned char enable);
    // The effects' other commands, the same commands as slots 32 to 37 and
    // 2 for the player's team (10 to 16, the community's numbering of the
    // data file's effect commands): passed to each other player (not Gaia)
    // that it and that holds it as allies.
    void teamModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute);       // 0x7507c0
    void teamModifyResource(short resource, float amount, unsigned char set);                         // 0x74e780
    void teamEnableMasterObject(short id, unsigned char enable);                                      // 0x750660
    void teamUpgradeMasterObject(short id, short newId);                                              // 0x74e1b0
    void teamModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute);  // 0x750850
    void teamModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute); // 0x7508e0
    void teamMultiplyResource(short resource, float amount);                                          // 0x74e830
    // 0x755130: its relation with another player (0 allied, 1 neutral, 3
    // enemy) in +0x70, and in +0x7c what follows from it (0 for Gaia, 1 for
    // itself, 2 allied, 3 neutral, 4 enemy), then told to each of its
    // objects (their slot 40); the world's new game makes the players of a
    // team allies. 0x754e50: its flag at +0xf8.
    void setRelation(WorldPlayerIndexIncludingGaia other, unsigned char relation);
    void setAlliedVictory(unsigned char value);
    // 0x750580: lost (its slot 1 with 2) unless out of the game already
    // (+0x35; a desync's handling calls it on the viewed player); 0x7558a0
    // won the same way (1); 0x7558b0: won, with the players allied with it
    // both ways when its allied victory (+0xf8) and theirs are on, and the
    // others lost.
    void lose();
    void win();
    void winWithAllies();
    // 0x74d2a0: whether the players allied with it (by its relations) are
    // allied with it and have allied victory on, counting the players
    // looked at into *count (not when it is out, +0x35 2); false too when
    // *count was set (not negative) and the count differs. 0x74d350: its
    // state (+0x35) once its victory conditions are met: won (slot 1 with
    // 1, the world's +0x7c 2) unless, with allied victory on, an ally (or
    // itself) fails 0x74d2a0 or an ally's conditions are not met
    // (0x74d470: met, or out).
    bool alliesShareVictory(int *count);
    unsigned char checkVictory();
    bool hasMetVictory();
    // 0x74edc0: m_alliedVictory, +0xf8 (inline in the original's header, kept out
    // of line).
    bool getAlliedVictory();
    // 0x74f180: whether one of its comm players plays (CommPlayer::
    // isPlaying). The diplomacy dialog calls it.
    bool hasPlayingCommPlayer();
    // Its turn's parts: 0x74e5f0, the view's scroll toward its target
    // (scrollViewTo) carried on, faster in the middle of the way, the view
    // put at the target once past it; 0x755850, the selected objects that
    // died (state 7 and up) or are carried taken out of the selection.
    void updateScroll();
    void checkSelection();
    // 0x74ec70: its three checksums of the turn (+0x1a70 to +0x1a78), made
    // first unless +0x1a7c says they are (makeChecksums); true.
    bool getChecksums(int *first, int *second, int *third);
    // 0x74e230: the turn's checksums made (and logged, category 3): its
    // index, its object count, its objects' masters, states and held
    // amounts, and its first four attributes, a byte each in +0x1a70; its
    // objects' places summed in +0x1a74; +0x1a78 cleared.
    void makeChecksums();
    // 0x74ecb0: how far up the screen an object's height takes it (0.43301
    // of a positive height, else 0); it does not use the player.
    float heightOffset(float z);
    // 0x74ece0: the same for the elevation of the tile at (x, y), the place
    // held inside the map first; 0 without a world.
    float tileHeightOffset(float x, float y);
    // 0x74eb10: its name: its comm players' names (CommPlayer::getDisplayName
    // in a form) joined by commas.
    String getName(int form);
    // 0x74f390: whether the world is seen from this player (its index is the
    // world's +0x174).
    bool isViewedPlayer();
    // 0x74f490: whether one of the selected objects' masters is of a unit
    // level (+0x97).
    int hasSelectedUnitLevel(unsigned char level);
    // 0x7553c0: the unit level all the selected objects' masters share, 0
    // when they differ.
    unsigned char getSelectionUnitLevel();
    // 0x7554a0: the selected object at an index taken out of the selection
    // (told so at its +0x3a).
    void removeSelection(short index);
    // 0x755540: an object taken out of the selection, when it is in it.
    void removeFromSelection(RGE_Static_Object *object);
    // 0x74eec0: the lowest selection level (master +0x95) of the selected
    // objects, 0 for none. Not reconstructed yet.
    unsigned char getLowestSelectLevel();
    // 0x751480: forgets the selection (the Definitive Edition's
    // FUN_1037cbd24): no group (-1), no object, nothing selected.
    void clearSelection();
    // The civilization setCivilization takes: a pointer in a class of its
    // own, passed by value (each of the executable's four callers builds it
    // in place on the stack, and the function reads it there twice).
    struct CivilizationArgument {
        CivilizationArgument(Civilization *civilization) : pointer(civilization) {}
        Civilization *pointer;
    };
    // 0x754d10: its civilization, and the civilization's template of a
    // player in the world's table.
    void setCivilization(CivilizationArgument civilization);
    // 0x754db0: the place in the scenario of each of its comm players'
    // game options players.
    void setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index);
    // 0x755100: the tile of the map its view is at.
    void setMapPosition(short x, short y);
    // 0x755120: the whole map seen (its +0x28's see_all).
    void seeAll();
    // 0x7551c0: moves its view to (x, y), held inside the map, and
    // remembers where it was when it moves by more than 3 either way (ten
    // places at most, the oldest dropped first). Not while a multiplayer
    // game's world is on, unless `force`.
    void setViewPosition(float x, float y, int force);
    // What the game screen's commands 8 and 9 ask of
    // the viewed player's selection's groups (+0x254 of them): 0x74f0c0
    // (with -1) and 0x755370 (each selected object's slot 193 with 0).
    int assignSelectionToGroup(int group);
    void ungroupSelection();
    // 0x7547f0: the objects of a group (1 to 10)
    // added to the selection (the game screen's group keys).
    int selectGroup(int group);
    // The path search (move_obj.cpp's 0x8a4360) calls them; still under
    // their placeholder names, the caller's file being another's this
    // round: whether a unit that has waited `delays` times may look
    // for a path this turn (0x74d260: yes when +0x1a68 is not -1 and below
    // `delays`, or +0x1a64 is -1, or the turn's count +0x1a6c is below
    // +0x1a64); the turn's count (0x74e540); the count raised (0x74f220).
    int canAttemptPathing(int delays);
    int getPathingAttempts();
    void addPathingAttempt();
    // 0x755430: the first four of the selection's groups (+0x14c) none
    // (-1).
    void clearGroups();
    // 0x755450: the selection emptied. Not reconstructed yet: an object
    // selected (0x754910; `changed`, a new one), and its view moved to (x, y)
    // without being remembered (0x74d150).
    void deselectAll();
    // 0x754910: an object selected (`changed`, a new one); 0 when it could
    // not be. One of the player's own also brings the others of the same
    // kind (a number above 20 from its slot 191) or of its group (when it is
    // busy), until one cannot be.
    int selectObject(RGE_Static_Object *object, int changed);
    // 0x754a20: an object added to the selection (`changed`, its selection
    // sound played); 0 when it could not be (none, not seen, or the
    // selection full). One busy with its group brings the rest of its
    // group.
    int addToSelection(RGE_Static_Object *object, int changed);
    // 0x74fb20: the last of a saved player's reading, once every player is
    // read (BaseWorld's load, before slot 83): its victory conditions
    // (slot 74), its three lists' objects rehooked, and its selection, kept
    // as ids while read, made objects again (the selected one only when
    // its id still names one).
    Result afterLoad(Stream *infile);
    // 0x74fe00: a master object of a saved game read into its place among
    // its master objects by its kind (10 static, 20 animated, 25
    // doppleganger, 30 moving, 40 action, 50 combat, 60 missile; another
    // kind leaves the place as it is): from 10.8 on as a copy of the
    // civilization's master it names, before that whole. A master that
    // fails is deleted and its place emptied, and the result is a success
    // all the same.
    Result loadMasterObject(Stream *stream, short id, unsigned char type, MasterSprites *sprites,
                            MasterSounds *sounds);
    // 0x74f4f0: whether an object is in its selection (a trigger's condition).
    int isSelected(RGE_Static_Object *object);
    // 0x74d150: the view's scroll set toward a place on the map (kept a
    // twentieth of a tile inside it), from where the view is.
    void scrollViewTo(float x, float y);

    BaseWorld *m_world;                 // +0x4
    int m_type;                         // +0x8, the kind of player (3 a computer)
    // +0xc: the kind of name its slot shows (1 its script's, 2 and 3 the
    // scenario's place's; CommPlayer::getDisplayName).
    int m_nameMode;
    int m_masterObjectCount;            // +0x10
    // +0x14: its copies of its civilization's master objects (0 and 1 are
    // not objects).
    RGE_Master_Static_Object **m_masterObjects;
    // +0x18, +0x1c, +0x20: lists of its objects (WorldPlayer's constructor
    // makes them), which the map lets go of when it is made again.
    RGE_Player_Object_List *m_objects;
    RGE_Player_Object_List *m_sleepingObjects;
    RGE_Player_Object_List *m_dopplegangerObjects;
    RGE_Victory_Conditions *m_victoryConditions; // +0x24
    RGE_Visible_Map *m_visibleMap;              // +0x28, what it sees
    BuildingTileList *m_buildingTiles;  // +0x2c
    BuildingVisibilityList *m_buildingVisibility; // +0x30
    unsigned char m_culture;            // +0x34, its civilization's
    unsigned char m_gameStatus;             // +0x35
    unsigned char m_hasResigned;             // +0x36
    unsigned char m_hasDropped;             // +0x37
    int m_attributeCount;               // +0x38
    float *m_attributes;                // +0x3c
    TileList m_exploredTiles;               // +0x40
    TileList m_mapChangedTiles;               // +0x58
    // +0x70: its relation with each player of the world (0 allied, 3
    // enemy), as many as the world has players.
    std::vector<unsigned char> m_relations;
    // +0x7c: the Definitive Edition's unitDiplomacy: 1 for itself, 0 for
    // Gaia, else 4 (-1 past the world's players).
    int m_unitDiplomacy[9];
    // +0xa0 to +0xf3: what it sees with the others (BaseWorld's slot 15):
    // 1 for itself and each player it shares sight with (allies both ways
    // once it has attribute 0x32's flag, +0xf4).
    int m_sharesSight[9];               // +0xa0
    int m_exploredBits;                 // +0xc4, the players' explored bits (16 on) it sees by
    int m_visibleBits;                  // +0xc8, the players' visible bits it sees by
    // +0xcc: the players it does not share sight with that a player it
    // does share with does (its bit), and by such a player, through which
    // (+0xd0).
    int m_indirectSightBits;
    int m_indirectSightVia[9];                    // +0xd0
    int m_alliedLOSEnable;                       // +0xf4
    bool m_alliedVictory;                      // +0xf8
    // +0xfc, the colour it is drawn in (its own, or its relation's with the
    // viewed player when the option 8 asks for that), and +0x100 its own:
    // one of the world's colour tables (setColor, updateDisplayColor).
    RGE_Color_Table *m_displayColor;
    RGE_Color_Table *m_color;
    int m_techTreeEffectId;                      // +0x104, its civilization's +0x2a
    int m_teamBonusEffectId;                      // +0x108, its civilization's +0x2c
    VisibleResourceLists *m_visibleResources;             // +0x10c
    float m_viewX;                      // +0x110
    float m_viewY;                      // +0x114
    short m_mapX;                       // +0x118
    short m_mapY;                       // +0x11a
    ViewPlace *m_viewStack;       // +0x11c, ten places
    // +0x120: how many places it holds; -2 at first, which the first two
    // moves count up without remembering anything.
    int m_viewStackSize;
    // +0x124, +0x128: its start on the map, which the world's new game
    // gives the pathing system (-1 and -1 at first).
    int m_startX;
    int m_startY;
    // +0x12c to +0x148: the view's scroll toward a place (scrollViewTo; the
    // Definitive Edition's map_scroll_* members).
    float m_scrollVectorX;              // +0x12c
    float m_scrollVectorY;              // +0x130
    float m_scrollTargetX;              // +0x134
    float m_scrollTargetY;              // +0x138
    float m_scrollStartX;               // +0x13c
    float m_scrollStartY;               // +0x140
    float m_scrollTotalDistance;                    // +0x144, the Definitive Edition's map_scroll_total_distance
    float m_scrollTraveled;             // +0x148
    // +0x14c to +0x2d7: the selection (clearSelection).
    short m_groups[7];                  // +0x14c
    char unk_0x15a[0x2];
    RGE_Static_Object *m_selectedObject;        // +0x15c
    RGE_Static_Object *m_selection[0x3c];       // +0x160
    // +0x250: what the selection can do, bits the selection's classes give
    // (slot 40, 0x73dc60, from the table at 0xab4a88); slot 41 reads them.
    unsigned int m_selectionAbilities;
    int m_selectionCount;               // +0x254
    unsigned char unk_0x258[0x7f];      // +0x258
    unsigned char m_basePriority;            // +0x2d7
    // The counts of its objects of each master (+0x2d8) and of each class
    // (+0xdc8, the first 100), changeObjectCount; +0xe90 and +0x1980 the
    // same of those finished (a new building is taken off them until it is
    // built), changeFinishedObjectCount. +0x1a48/+0x1a4a and +0x1a4c/+0x1a4e
    // count the trainable units (a combat master with a train location; the
    // second of each pair for location 0x76).
    short m_masterCounts[0x578];        // +0x2d8
    short m_classCounts[100];           // +0xdc8
    short m_finishedMasterCounts[0x578]; // +0xe90
    short m_finishedClassCounts[100];    // +0x1980
    short m_unitCount;                   // +0x1a48
    short m_buildingCount;                   // +0x1a4a
    short m_finishedUnitCount;                   // +0x1a4c
    short m_finishedBuildingCount;                   // +0x1a4e
    // +0x1a50 to +0x1a68: the AI's settings; the names are the Definitive
    // Edition's.
    int m_easiestReactionPercentage;    // +0x1a50, 100
    int m_easierReactionPercentage;     // +0x1a54, 100
    // +0x1a58: four bytes, which the constructor sets with one store of 1
    // (the int); TRIBE_Command::executeGame sets each (the Definitive
    // Edition's names). TODO(decomp): how the source declared them.
    union {
        int m_taskUngroupedSoldiers;    // +0x1a58, 1
        struct {
            unsigned char m_taskUngroupedSoldiersFlag; // +0x1a58
            bool m_mayAttackWalls;      // +0x1a59
            bool m_livestockOnlyToTC;   // +0x1a5a
            bool m_disableBuildHelp;    // +0x1a5b
        };
    };
    int m_localTargetingMode;           // +0x1a5c, -1
    int m_targetingFactorScalar;        // +0x1a60, 100
    int m_pathingAttemptCapValue;       // +0x1a64
    int m_pathingDelayCapValue;         // +0x1a68, 10
    int m_pathingAttempts;                     // +0x1a6c, cleared each turn
    int m_stateChecksum;                // +0x1a70, the turn's (makeChecksums)
    int m_placeChecksum;                // +0x1a74
    int unk_0x1a78;                     // +0x1a78, the third: always 0
    bool m_checksumsMade;               // +0x1a7c, cleared each turn
    // +0x1a80 to +0x1a98: the formations (the Definitive Edition's names).
    // The formations' settings (a command's: RGE_Command 0x80b430 expands
    // it).
    void setFormationParameters(int lineRatio, int columnRatio, int minColumnDistance, int columnToLineDistance,
                                float influenceDistance, unsigned char breakBySpeed)
    {
        m_lineRatio = lineRatio;
        m_minColumnDistance = minColumnDistance;
        m_columnRatio = columnRatio;
        m_columnToLineDistance = columnToLineDistance;
        m_formationInfluenceDistance = influenceDistance;
        m_breakAutoFormationsBySpeed = breakBySpeed;
    }

    int m_lineRatio;                    // +0x1a80, 2
    int m_columnRatio;                  // +0x1a84, 2
    int m_minColumnDistance;            // +0x1a88, 10
    int m_columnToLineDistance;         // +0x1a8c, 3
    int m_autoFormations;               // +0x1a90
    float m_formationInfluenceDistance; // +0x1a94, 7
    int m_breakAutoFormationsBySpeed;   // +0x1a98
    // +0x1a9c to +0x1ac8: four of each, by the resource (the Definitive
    // Edition's pendingDebit, escrow and escrowPercentage).
    float m_pendingDebit[4];            // +0x1a9c
    float m_escrow[4];                  // +0x1aac
    float m_escrowPercentage[4];        // +0x1abc
    float m_highestPopulation;          // +0x1acc, attribute 11's highest
    String m_name;                      // +0x1ad0
    int m_index;                        // +0x1adc, its index in the world
    RGE_Master_Player *m_masterPlayer;  // +0x1ae0, its civilization's template
    ref_ptr<Civilization> m_civilization;       // +0x1ae4
};

// Other files' data the selection reaches (not reconstructed yet): two
// numbers it resets on each object added (0xab4e10 to -1, 0xde103c to 0),
// and the bit of the viewed player in a combat object's +0x184 (0xde0424).
extern int g_recentTargetId;
extern int g_pointerOnTarget;
extern unsigned int g_viewVisibleMask;

// The marker byte between the parts of a player's save ("writeMarker"; the
// name is not written). Its code lies in front of WorldPlayer's (at
// 0x73a890); defined in worldplayerbase.cpp, where the players' saves start.
Result writePlayerMarker(Stream *outfile, const char *name, unsigned char marker);
// And read back (0x73a710, "readMarker"; game/playerhistory.cpp declares it
// too): only from `sinceVersion` on, a failure when the byte is not the
// marker ("%s Read marker failed %d != %d").
Result readPlayerMarker(Stream *stream, const char *name, float sinceVersion, unsigned char marker);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(WorldPlayerBase, m_objects) == 0x18, "");
static_assert(offsetof(WorldPlayerBase, m_attributes) == 0x3c, "");
static_assert(offsetof(WorldPlayerBase, m_relations) == 0x70, "");
static_assert(offsetof(WorldPlayerBase, m_startX) == 0x124, "");
static_assert(offsetof(WorldPlayerBase, m_index) == 0x1adc, "");
static_assert(offsetof(WorldPlayerBase, m_exploredTiles) == 0x40, "");
static_assert(offsetof(WorldPlayerBase, m_sharesSight) == 0xa0, "");
static_assert(offsetof(WorldPlayerBase, m_alliedVictory) == 0xf8, "");
static_assert(offsetof(WorldPlayerBase, m_viewX) == 0x110, "");
static_assert(offsetof(WorldPlayerBase, m_scrollTotalDistance) == 0x144, "");
static_assert(offsetof(WorldPlayerBase, m_selectedObject) == 0x15c, "");
static_assert(offsetof(WorldPlayerBase, m_selectionCount) == 0x254, "");
static_assert(offsetof(WorldPlayerBase, m_basePriority) == 0x2d7, "");
static_assert(offsetof(WorldPlayerBase, m_finishedClassCounts) == 0x1980, "");
static_assert(offsetof(WorldPlayerBase, m_easiestReactionPercentage) == 0x1a50, "");
static_assert(offsetof(WorldPlayerBase, m_lineRatio) == 0x1a80, "");
static_assert(offsetof(WorldPlayerBase, m_escrowPercentage) == 0x1abc, "");
static_assert(offsetof(WorldPlayerBase, m_name) == 0x1ad0, "");
static_assert(offsetof(WorldPlayerBase, m_civilization) == 0x1ae4, "");
static_assert(sizeof(TileList) == 0x18, "");
static_assert(sizeof(WorldPlayerBase) == 0x1ae8, "");
static_assert(offsetof(RGE_Static_Object, m_state) == 0x4c, "");
#endif
