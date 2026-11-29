// taiinfmd.h: the game's information AI (TribeInformationAIModule, by
// RTTI): what a computer player knows of the map and of the objects on it.
//
// Original path: game/ai/taiinfmd.h (a source anchor names it, with
// game/ai/taiinfmd.cpp: 0x4fa130 to 0x514ae0). The class name is from RTTI;
// every other name is ours. Partly reconstructed: the members as the
// constructor of a new game and the destructor show them; what they hold is
// mostly not known yet (unk_).

#pragma once

#include <float.h>

#include "engine/result.h"
#include "game/ai/aiinfmd.h"
#include "game/ai/managedarray.h"
#include "influencemap.h"

class RGE_Static_Object;
class TacticalAIList;
class TribeMainDecisionAIModule;
class WorldPlayer;
struct TerrainArea;
struct Vector3;

// An object's tile as the information AI keeps it (x, y and z, cut to
// whole numbers; 0xc bytes, passed by value).
struct TribeInformationTile {
    int x;                      // +0x0
    int y;                      // +0x4
    int z;                      // +0x8
};

// An entry of the information AI's +0xa20 table (500 of them, doubled when
// full; 0x34 bytes): what it remembers of an object it saw (0x500c40).
struct TribeInformationEntry34 {
    int m_id;                // +0x0, the object's id, -1 for a free entry
    short m_masterId;              // +0x4, its master's id, -1
    short m_masterClass;              // +0x6, its master's class, -1
    TribeInformationTile m_tile;    // +0x8
    char m_ownerIndex;              // +0x14, its owner's index
    short m_hitPoints;             // +0x16, its hit points
    int unk_0x18;               // +0x18
    char unk_0x1c;              // +0x1c
    float m_attack;             // +0x20, its slot 74
    float m_reloadTime;             // +0x24, its slot 72
    float m_maxRange;             // +0x28, its slot 75
    int m_seenTime;               // +0x2c, the world's time it was seen, -1
    int m_isCarrying;               // +0x30, its slot 138 above 0; not set by the constructor
};

// An entry of the +0x20bc table (200 of them; 0x10 bytes): a building's
// place planned.
struct TribeInformationEntry10 {
    int m_type;                // +0x0, -1, the building's type
    char m_state;               // +0x4, 0 free, 1 given out, 2 taken
    int m_x;                // +0x8, the tile
    int m_y;                // +0xc
};

// One straight line of a ring of wall the AI plans (0x28 bytes): a
// stretch of the map's wall (TerrainWallSegment) taken over by 0x507cb0,
// its ends ordered by x.
struct TribeInformationWallLine {
    int m_inWater;              // +0x0, its tiles cannot be stood on
    int unk_0x4;                // +0x4, -1; TODO(decomp): only a load sets it, so findGatePlace (needs not -1) gives no gate on a new ring: a setter missing or the original's
    int m_gateCount;                // +0x8
    int m_length;               // +0xc, in tiles
    int m_remaining;            // +0x10, the length at first; TODO(decomp): then countLineTiles's counts[0], which its note calls not explored: check
    int m_buildableLength;               // +0x14
    int m_startX;               // +0x18, the end of the smaller x
    int m_startY;               // +0x1c
    int m_endX;                 // +0x20
    int m_endY;                 // +0x24
};

// A ring of wall around the town centre the AI plans (0 the inner, 1 the
// outer; 0x2c bytes): its lines and their lengths.
struct TribeInformationWall {
    int m_placementEnabled;                        // +0x0, set to 1 by 0x502670
    int m_count;                        // +0x4, of lines
    int m_gateCount;                        // +0x8
    int m_longLines;                    // +0xc, on land and longer than 3 tiles
    int m_percentDone;                  // +0x10, 100 - +0x18 * 100 / +0x14
    int m_totalLength;                  // +0x14, of the lines
    int m_remainingLength;              // +0x18, the total at first
    int m_buildableLength;                       // +0x1c
    int m_nextLineIndex;                       // +0x20
    int unk_0x24;                       // +0x24
    TribeInformationWallLine *m_lines;  // +0x28
};

// An entry of the +0x2120 table (25 of them; 0x28 bytes).
struct TribeInformationEntry28 {
    int unk_0x0;                // +0x0, -1
    char unk_0x4;               // +0x4, not set by the constructor
    char unk_0x5[3];            // +0x5
    int m_left;                // +0x8
    int m_top;                // +0xc
    int m_right;               // +0x10
    int m_bottom;               // +0x14
    unsigned char m_attackingPlayer;     // +0x18, 0xff
    unsigned char m_attackedPlayer;     // +0x19, 0xff
    short unk_0x1a;             // +0x1a, 0xff
    unsigned char unk_0x1c;     // +0x1c, 0xff
    int m_time;               // +0x20, not set by the constructor
    int unk_0x24;               // +0x24, -1
};

// A resource object the information AI knows (its +0x22f0 lists; 0x20
// bytes).
struct TribeInformationResource {
    int m_id;                   // +0x0, the object's
    int m_x;                    // +0x4, its tile
    int m_y;                    // +0x8
    unsigned char m_timesChosen;    // +0xc, by findGatherTarget
    int m_doubledDistance;               // +0x10, twice the distance
    char m_skipTurns;              // +0x14, turns it is passed over (skipResource)
    char m_isGone;              // +0x15, 1: gone (left out of the nearest)
    unsigned char m_distance;   // +0x16, to the nearest drop site (255 at most)
    char m_kind;                // +0x17, its resource (7: a boar, as 0x5012e0 has it)
    int m_dropSiteId;               // +0x18, 0x502860's
    int m_avoidTime;               // +0x1c, a world time, -1 (passed over for 60 s after it)
};

// Four of these at the information AI's +0x2228 (0x30 bytes, cleared).
struct TribeInformationEntry30 {
    int m_counts[12];            // +0x0
};

// The information AI's +0x391c (0x2c bytes): its constructor is inline, in
// the module's, and expanded in the load's attack nodes too, where this
// compiler's budget would call it (hence __forceinline). The sentinel of a list: each node is these 0x2c bytes, the
// next node (+0x2c; the module's +0x3948 for the sentinel) and the
// previous (+0x30, +0x394c). +0x10 an object's id, +0x14 a player.
struct TribeInformationEntry2c {
    __forceinline TribeInformationEntry2c()
        : m_id(-1), m_x(0), m_z(0), m_y(0), m_attackerId(-1), m_attackerPlayer(-1), m_attackerRange(0), m_attackerX(0),
          m_attackerZ(0), m_attackerY(0), m_time(0)
    {
    }

    int m_id;                // +0x0
    int m_x;                // +0x4
    int m_z;                // +0x8
    int m_y;                // +0xc
    int m_attackerId;               // +0x10
    int m_attackerPlayer;               // +0x14
    int m_attackerRange;               // +0x18, a radius (findGroupTarget)
    float m_attackerX;             // +0x1c, a place (x)
    float m_attackerZ;             // +0x20
    float m_attackerY;             // +0x24, its y
    int m_time;               // +0x28, the world's time
};

// A node of that list (0x34 bytes): an attack on one of the player's
// objects (noteAttacked).
struct TribeInformationAttack : public TribeInformationEntry2c {
    // Expanded at both its uses (noteAttacked, the load): left implicit,
    // this compiler makes it a call in both once the load uses it too,
    // hence __forceinline (as baseworld.cpp's localizedText).
    __forceinline TribeInformationAttack() {}

    TribeInformationEntry2c *m_next;        // +0x2c
    TribeInformationEntry2c *m_previous;    // +0x30
};

// A tile's place (x, y), as clampToMap takes it (8 bytes).
struct TribeInformationPoint {
    int x;                      // +0x0
    int y;                      // +0x4
};

// How far the placement map is made for a search (0x10 bytes): the stage
// (0 to 5, 8 made) and where the stage is.
struct TribePlacementMapState {
    int m_stage;                // +0x0
    int m_index;                // +0x4, the resource kind (stage 1), the column (stage 2); -1 at first
    int m_farKind;              // +0x8, farResourceKind's (for the kind 1)
    int m_item;                 // +0xc, the resource (stage 1)
};

// A search for a building's place (the tactical AI's +0x21f4; 0x168
// bytes): what findBuildingPlace keeps between its calls while the search
// is cut by the turn's time.
struct TribePlacementSearch {
    int m_type;                 // +0x0, the building's master
    float m_size;               // +0x4
    char m_name[0x100];         // +0x8
    int m_villager;             // +0x108
    int m_searching;            // +0x10c, 1 while a search goes on
    int m_bestX;                // +0x110, the best tile so far, -1
    int m_bestY;                // +0x114
    int m_bestScore;            // +0x118, -1 for none
    int m_x;                    // +0x11c, the column the search goes on at
    int m_offset;               // +0x120, a random number below the strategic number 168 (kept, not read)
    class BuildItem *m_item;    // +0x124
    int m_player;               // +0x128, the player whose buildings it places near, -1
    int m_zone;                 // +0x12c, the zone the place must be in
    TribeInformationPoint m_centre; // +0x130
    TribeInformationPoint m_areaStart;  // +0x138, the area looked at (outer radius)
    TribeInformationPoint m_areaEnd;    // +0x140
    TribeInformationPoint m_innerStart; // +0x148, the area left out (inner radius)
    TribeInformationPoint m_innerEnd;   // +0x150
    TribePlacementMapState m_map;   // +0x158, how far the placement map is made
};

// An object the information AI weighs as a group's target (0x40 bytes):
// the constructor is inline, defined in taiinfmd.cpp under the copy the
// compiler kept out of line (0x511f00, that the list's clear calls; lever
// ca).
struct TribeTargetEntry {
    inline TribeTargetEntry();

    int m_id;                   // +0x0, the object's id, -1
    int m_entry;                // +0x4, its +0xa20 entry's index, -1
    int m_worth;                // +0x8, 0 for a farm and a few other buildings; not set by the constructor
    int m_isWall;               // +0xc, a wall (27) or a gate (39)
    float m_killTime;           // +0x10, its hit points over the damage the group's members do it in a time
    float m_danger;             // +0x14, its threats' time to kill the members, added up
    float m_distance;           // +0x18, from the group's middle
    int m_sameZone;             // +0x1c, in the zone of the group's first member (findGroupTarget's kind)
    // The scores scoreTargets gives (25 at most each; the sum at +0x30,
    // 100 and more for a target to take first).
    float m_killTimeScore;      // +0x20
    float m_dangerScore;        // +0x24
    float m_distanceScore;      // +0x28
    float m_zoneScore;          // +0x2c, 25 in the zone, else 0
    float m_score;              // +0x30
    char m_name[10];            // +0x34, its master's name, cut short
};

// The targets the information AI weighs for a group (0x11028 bytes; our
// name): findGroupTarget's static, its entries sorted by an index
// (+0x1001c), and the areas its paths keep out of (the attacks' places).
class TribeTargetList {
public:
    // TODO(decomp): the executable clears the whole static (memset) and
    // makes each entry before it calls clear; the constructor here only
    // clears. Inline, defined in taiinfmd.cpp (behind the entry's, which is
    // defined there).
    inline TribeTargetList();

    // The bounds reset (FLT_MAX the least, -1 the most), every entry made
    // anew, no entries and no areas.
    void clear();                               // 0x513f20
    // An area (two corners) added to +0x1101c, its room grown first when
    // full; whether it was.
    int addArea(int left, int top, int right, int bottom);  // 0x511f70
    // The areas' room grown to a size (larger than it is; the areas kept);
    // whether it was.
    int growAreas(int size);                    // 0x513fa0
    // An object added as an entry (1024 at most), weighed for a group's
    // members (their ids and count) with the threats at it
    // (findThreatsAt), the group's middle and zone, and its +0xa20 entry's
    // index (the bounds of the times and the distance kept): its name, its
    // kind, its distance, the time the members take to kill it (by their
    // damage, slot 73, over its slot 72; a tenth of its hit points for one
    // that does none but can convert it, unit AI slot 49), the time its
    // threats take to kill the members (FLT_MAX for none), whether it is
    // in the first member's zone.
    void addTarget(int *members, int count, ManagedArray<int> *threats, Vector3 *centre, int zone,
                   RGE_Static_Object *object, int entry);  // 0x512020
    // Each entry scored (0x5129a0) for the information AI's player: up to
    // 25 each for a short time to kill it, little danger (TODO(decomp):
    // scored by the time to kill), a short distance and the same zone,
    // their sum scaled by the player's targeting factor (mode 1 the kill
    // time's, mode 2 the sum's for an armour of 100 or more); 0 for an
    // object gone; 100 (or 99.9) for the targets the player must take
    // (a regicide king, the marked players' monasteries and relics, the
    // strategic numbers 0x6a to 0x6c's buildings); a wall below 100.
    void scoreTargets(class TribeInformationAIModule *informationAI);     // 0x5129a0
    // The entries' order (+0x1001c, 0x514040), in passes, each taking the
    // best score left that meets it: a score of 100 or more; then by
    // their zone, kind (wall) and worth. The arguments are not used.
    void sortTargets(class TribeInformationAIModule *informationAI, int unused);  // 0x514040

    float m_minKillTime;                        // +0x0, FLT_MAX
    float m_maxKillTime;                        // +0x4, -1
    float m_minDanger;                          // +0x8
    float m_maxDanger;                          // +0xc
    float m_minDistance;                        // +0x10
    float m_maxDistance;                        // +0x14
    TribeTargetEntry m_entries[1024];           // +0x18
    int m_count;                                // +0x10018
    int m_order[1024];                          // +0x1001c, the entries' indices, best first
    TerrainArea *m_areas;                       // +0x1101c
    int m_areaCount;                            // +0x11020
    int m_areaCapacity;                         // +0x11024
};

// The placement map (0xaddcb8; taiinfmd.cpp's).
extern InfluenceMap g_placementMap;
// The threat map and the attack map (0xaddce0, 0xaddd08; 50 by 50 tiles,
// taiinfmd.cpp's): findLandingPlace's.
extern InfluenceMap g_threatMap;
extern InfluenceMap g_attackMap;

// 0x3950 bytes; 15 slots (0x9bdd20).
class TribeInformationAIModule : public InformationAIModule {
public:
    // A saved game's (not reconstructed yet).
    TribeInformationAIModule(int player, Result *result, Stream *stream); // 0x4fa130
    TribeInformationAIModule(int unused, int player);   // 0x4ffac0
    virtual ~TribeInformationAIModule();        // slot 0, 0x500890 (deleting), 0x5005c0
    // Slot 12, the update, every pass: the objects on the tiles the player
    // explored since the last pass seen (each of an object class it tracks;
    // under the fog only those the fog shows), each such tile marked
    // explored in +0xa74 and counted in its sixteenth of the map (+0x2228),
    // the forest tiles with trees counted; whether no forage lies near a
    // drop site; every 5 minutes the sightings of the last 20 counted
    // again (countSightings); every 15 seconds the nearest food found
    // again and the intruders in the town; every 2 minutes, with less than
    // a twentieth of the map unexplored or fogged, every explored tile out
    // of sight fogged again.
    int update(int unk) override;             // slot 12, 0x50fc30
    // The module's save into a saved game: not a virtual slot (the class
    // has no slot 15; the main decision AI calls it directly).
    Result save(Stream *stream);                // 0x50a4f0

    // An object of its player made (the main AI's addObject): its entry of
    // +0xa20 told its owner, its id kept (and in +0xab0 for a building:
    // a drop site has the nearest resources of its kinds found again
    // unless the main AI's slot 18 says so for 0x111, and a farm (master 50,
    // or 1187) is entered as a resource), its master counted.
    void addObject(RGE_Static_Object *object);  // 0x500b80
    // Told of a build command of a unique number past 10000 that could
    // not be carried out (WorldPlayer's slot 90): nothing (0x43a3d0, the
    // linker's one empty body of one argument; taiinfmd.cpp).
    void buildFailed(int uniqueBuildId);
    // The distance from a resource object to the nearest of the player's
    // drop sites that takes its resource and lies in its zone (a town
    // centre and a mill only if allowed), and that drop site's id (-1 for
    // none: the distance is then the largest float's root).
    float nearestDropSite(RGE_Static_Object *object, int townCentres, int mills, int *dropSite);  // 0x502860
    // Whether a master is a boar's (48, 822, 936, 1139).
    static bool isBoar(int master);             // 0x5008c0
    // An object seen (by the player, or by an ally that tells it): an
    // object of a class it tracks (an annex as its head building, but a
    // building with +0x255 set) kept in +0xa24 and, by its class, in the
    // units' list (+0xa38: not a boar), the resources' (addResource: not
    // a predator) or the artifacts' (+0xa4c); one to defend
    // (addToDefend). An enemy's object seen first hand is passed on to the
    // allied computers that are allied back, when the strategic number
    // 194 is 1 and there are more than three players. 0 for an object not
    // tracked.
    int seeObject(RGE_Static_Object *object, int fromAlly);    // 0x500920
    // 0x5008f0 (a computer player's notification): seeObject of the
    // object of a number, first hand.
    void seeObjectById(int id);
    // Every tile of the map taken as explored (its main AI's message 0):
    // as the update does for a tile newly explored (counted in its
    // sixteenth of the map, marked explored in +0xa74, the objects of the
    // classes it tracks seen, a forest tile with trees counted), with
    // nothing hidden by the fog.
    void exploreWholeMap();                     // 0x509120
    // Every explored tile of a rectangle (clamped to the map) that is out
    // of sight fogged again in +0xa74 (2).
    void fogExplored(int left, int top, int right, int bottom);    // 0x501970
    // An object to defend kept in +0xa60, and whether it is: an object of
    // the class 42 always, its own dock and town centre, a 159, a berry
    // bush, a stone and a gold mine when their strategic number (70, 56,
    // 55, 52, 51, 50) is above 0.
    int addToDefend(RGE_Static_Object *object); // 0x501a70
    // 0x501b80 (the tactical AI's notification of an attack on a
    // villager of class 21): a villager building (0x25a), attacked by a
    // player's unit, cancels its foundation (state 0) unless it is a
    // wonder (276), a wall or a gate, or made further than `maxProgress`
    // percent of its time (+0x250 of the master's +0x19e; -1 any); then,
    // unless the attacker is not a tower, castle or town centre and the
    // town centre is within 10 of it, the resources of its lists within 6
    // tiles get the world's time (+0x1c: passed over for a while).
    void avoidAttackedPlace(int villagerId, int attackerId, int maxProgress);
    // The fraction of the map's tiles unexplored or fogged in +0xa74.
    float fogFraction();                        // 0x5024c0
    // 0x502ba0 (up-get-threat-data reads it): the latest of the +0x2120
    // entries against its player, by a player its player holds in a
    // relation (-1 for any); NULL for none.
    TribeInformationEntry28 *findLatestThreat(int relation);
    // The object classes it tracks: an artifact's (1, 30, 42), a
    // resource's, a player's unit's or building's; any of them.
    int isArtifactClass(int objectClass);       // 0x506120
    int isTrackedClass(int objectClass);        // 0x506150
    int isResourceClass(int objectClass);       // 0x506190
    int isUnitClass(int objectClass);           // 0x506200
    // Whether the object is a civilian (class 4).
    int isCivilian(RGE_Static_Object *object);  // 0x508020
    // Whether the game's data set lists the package 0 (the game options'
    // content: hasCompatiblePackage(0)).
    static bool hasPackage0();                  // 0x505d30
    // Whether the object is a boat (class 2, 20, 21, 22 or 53) or a fish
    // trap (master 199).
    int isBoat(RGE_Static_Object *object);      // 0x507f50
    // Whether the object's class is a gate's (39), a wall's (27).
    int isGate(RGE_Static_Object *object);      // 0x508040
    int isWall(RGE_Static_Object *object);      // 0x5080a0
    // 0x50f5e0 (the tactical AI's task 2): a rectangle of the map seen
    // attacked, by a player of a player: counted in the sixteenth of the
    // map of its middle (+0x2228: the second count when the attacked
    // player is its own, else the third when the attacker is), and kept in
    // the +0x2120 table: in the first free entry (+0x0 of -1), else in the
    // one of the latest time (+0x20; the executable's choice), its +0x0
    // set to the count of entries looked at. The entry's index, -1 for
    // none.
    int recordAttack(char unk1, int left, int top, int right, int bottom, unsigned char player,
                     unsigned char owner, short attackerMasterId, unsigned char objectClass, int time, int unk3);
    // 0x50f5b0: recordAttack of a tile (its rectangle that one place).
    int recordAttackAt(char unk1, int x, int y, unsigned char player, unsigned char owner, short attackerMasterId,
                       unsigned char objectClass, int time, int unk3);
    // 0x50dce0, 0x50dda0 (the tactical AI's notifications 0x72/0x73 and
    // 0x6d/0x6e): a flag of a player (0 to 8) set in +0x2494, +0x249d.
    void setMonkTargetPlayer(unsigned int player, char value);
    void setWonderTargetPlayer(unsigned int player, char value);
    // A place kept on the map; whether it had to be moved.
    int clampToMap(TribeInformationPoint *point);   // 0x5092e0
    // The map's width and height, kept the first time they are asked for
    // (while they are -1): the world player's 0x742b50 asks both before
    // the AI's script is set.
    int getMapWidth();                          // 0x509340
    int getMapHeight();                         // 0x509370
    // The objects of the +0xa20 table that are there and a player's, of an
    // owner index (+0x14) or any (-1), counted (the tactical AI's step 1
    // asks it of the enemy).
    int countObjects(int ownerIndex, int player);   // 0x509430
    // The counts of +0x24c0 and +0x3860 cleared, then each object it knows
    // of another player (seen since a time, or ever for -1) counted again
    // (countSighting).
    void countSightings(int player, unsigned int since);  // 0x509e60
    // findNearest of food.
    void findNearestFood();                     // 0x5103a0
    // The tactical AI's step 18: the next line of the wall ring it works
    // on (+0x20c0, 0 or 1; a ring not planned or without lines is passed
    // over) counted again (the construction AI's countLineTiles with the
    // master 72, the wall): one free tile counts a tile off +0x8 (the
    // line's and the ring's), the changes of the counts go to the ring's
    // +0x18 and +0x1c and its percentage done is reckoned again; after its
    // last line the next ring.
    void updateWallProgress();                  // 0x510020
    // The tactical AI's step 9: the intruding building (+0x38c8) for an
    // object to attack (its id), -1 for none: the highest of its value
    // (the tactical AI's buildingTargetValue) less 10 times its distance
    // and a fifth of its hit points; for a villager (class 4) only a tower
    // (52) that shoots (slot 76) and that isCovered leaves. Entries of
    // objects gone are dropped, those past alive or of no hit points too.
    int findIntruderBuildingTarget(RGE_Static_Object *object);  // 0x512780
    // Whether an object (its id) is within the range (slot 75; for a unit
    // 6 at least) and 1 of another intruder alive (state 2): a building of
    // +0x38c8, or a unit of +0x38f0 other than a villager (4), a boat (19)
    // or the classes 54 and 51.
    bool isCovered(int id);                     // 0x5146b0
    // 0x502a30 (the tactical AI's step 15): the drop site of its player
    // (+0xab0) nearest a villager in its zone for what it holds (a mill,
    // 68, for food and nothing; a lumber camp, 562, for wood; a mining
    // camp, 584, for stone and gold; a town centre, 109, for any of them;
    // none for other kinds; the first one found taken whatever its distance);
    // NULL for none.
    RGE_Static_Object *findDropSite(RGE_Static_Object *villager);
    // 0x5023e0 (the AI's up-send-scout): the nearest object of +0xa9c of a
    // class (-1 any) to a place; its id, -1 for none.
    int findNearestObject(int objectClass, float x, float y);
    // 0x505ec0 (the tactical AI's step 15): whether an object the AI
    // knows (the main AI's information AI's +0xa20 entries) of one of the
    // 22 classes that attack is within an object's range (its slot 75; its
    // line of sight when that is below a least range).
    bool isThreatened(RGE_Static_Object *object, float leastRange);
    // The tactical AI's step 16: the entry (+0xa20) of the relic (class 42,
    // not past state 2, on a tile its player sees, carried by none) for a
    // monk (its id) of the monk's zone, not the target of a monks' group
    // already, whose distance to the monk times one more than the enemy
    // objects within 5 tiles of it is least (its tile set again); NULL for
    // none.
    TribeInformationEntry34 *findRelic(int id);  // 0x50a110
    // The entries (+0xa20) of a player's objects (-1: of its enemies) within
    // a radius of a tile, counted.
    int countNear(unsigned int owner, int x, int y, int radius);  // 0x5094c0
    // The trade place for a trader (its id; a trade cart, class 19, a
    // market, 84; a boat a dock, 45): of the entries (+0xa20) of another
    // player not its enemy, the one of a place where one of its own objects
    // of the same master stands (in state 2, of the trader's zone) worth
    // 0.1 or more to it (its slot 142), whose distance (squared, in tiles)
    // is nearest the square of the strategic number 259; NULL for none.
    TribeInformationEntry34 *findTradePlace(int id);  // 0x5095b0
    // A place for a building (an item of the build list with a villager,
    // -1 any; else a type, a size and a name, near a tile x, y between two
    // radii), searched column by column while the turn's time for the AI
    // lasts; the search (the tactical AI's +0x21f4, a TribePlacementSearch)
    // keeps where it was until the next call. A place planned for the type
    // is taken first. Else each tile of the area around the centre (the
    // town's, or near the buildings of the player to fight or of an ally
    // for an item that asks it), out of the inner area for the walls,
    // castles and type 12, scored by the placement map under the building
    // (none on a tile of 255), for walls by the line they make, for the
    // rest less near a planned place of the type and (the kinds 1, 2 and
    // 11) farther from the centre; the best tile the building can stand on
    // (its master's slot 9) wins, a tie to the nearer or at random. A new
    // construction item the caller deletes; NULL for none or not yet; 1
    // when there is no item (the place only noted, setBuildingPlace).
    class BaseItem *findBuildingPlace(class BuildItem *item, int villager, int type, float size, char *name,
                                      int innerRadius, int outerRadius, int x, int y, int *search,
                                      unsigned int start); // 0x5063b0
    // The placement map (g_placementMap) made for a kind of building over
    // an area, a stage at a time while the turn's time for the AI lasts
    // (the state kept, 8 when made): a base value (100 for castles and type
    // 12, else 60) lowered by the map's edges; the resources' tiles 255
    // and those around raised or lowered by the kind; the terrain in the
    // way 255, near water lowered, the elevation added for some kinds, the
    // walls planned; the player's buildings 255 and around by the two
    // kinds; the others' buildings 255 (with room for the enemies');
    // the walls' lines 255, or for the kind 0 the tactical AI's groups.
    // 0 when not finished, else 1.
    int makePlacementMap(int kind, int type, TribeInformationPoint *centre, TribeInformationPoint *from,
                         TribeInformationPoint *to, int mode, unsigned int start, unsigned int allowance,
                         TribePlacementMapState *state);   // 0x50de60
    // The resource the kind 1 places near: 3 (stone) when its nearest is
    // farther than the strategic number 166, else 2 (gold) when farther
    // than 165; -1 for neither.
    int farResourceKind();                      // 0x50a480
    // The tiles an object stands on (by its master's x radius; one less to
    // the right and below when the radius is whole); the kinds are not
    // read.
    void getObjectArea(RGE_Static_Object *object, int kind, int forKind, TribeInformationPoint *from,
                       TribeInformationPoint *to);   // 0x503680
    // The radius of an area around a count: its square, 2 for 1 or less.
    int areaRadius(int count);                  // 0x505dd0
    // The kind of placement of a building type: 1 (584), 2 (68), 3 (79,
    // 234 to 236), 4 (walls: 72, 117, 155), 6 (276), 7 (45), 8 (50, 1187),
    // 9 (109), 10 (70), 11 (562), 12 (598); 5 for the rest.
    int placementKind(int type);                // 0x509ca0
    // The first planned place (+0x20bc) of a type not given out; NULL for
    // none.
    TribeInformationEntry10 *findPlannedPlace(int type);   // 0x501930
    // Whether a planned place of a type at a tile is taken (state 2).
    int isPlannedTaken(int type, int x, int y);    // 0x507ef0
    // Whether a planned place of a type given out (state 1) lies within a
    // range of a tile (by x and y).
    int isPlannedNear(int type, int x, int y, int range);  // 0x50f9b0
    // The direction from a tile to another: 1 (up, or the same tile), 5
    // (down), 3 (right), 7 (left), and 0, 2, 4, 6 between.
    int direction(TribeInformationPoint *from, TribeInformationPoint *to); // 0x5027f0
    // Whether two tiles touch: by a side (diagonal 0), by a side or a
    // corner (1); 1 for any other value.
    int isNextTo(TribeInformationPoint *first, TribeInformationPoint *second, int diagonal);   // 0x508060
    // The construction AI's dock place: of the water tiles its player has
    // seen (not on the map's edge rows), by a beach, in a water zone
    // (of master 17's restriction) of at least the strategic number 112
    // tiles and not an item of the construction AI's second list, the
    // nearest to a place (squared), a zone's docks adding 1000 each and
    // the nearest dock 100000 over its distance; first of those in the
    // largest zone without a dock, else the nearest (within a random 0
    // to 49 of the best). A new construction item for the build list's
    // item there (its size, no height), NULL for none.
    class ConstructionItem *findDockPlace(class BuildItem *item, float x, float y);    // 0x5097e0
    // The distance, in whole tiles, from a tile to its player's nearest
    // dock (45) of its buildings (+0xab0), docks on the tile left out; -1
    // for none.
    int getNearestDockDistance(int x, int y);  // 0x501e80
    // 0x501d90: every tile of the map in the zone of the object of a number
    // that is explored in +0xa74 (not 0xff) and out of the player's sight
    // marked fogged again (2).
    void refogZone(int id);
    // 0x501f90 (a computer player's notification, for its explorers): a
    // tile for the object of a number to explore, searched in a square
    // spiral out from a place (its first side drawn at random) until it
    // leaves the map on all four sides: a tile out of sight, unexplored in
    // +0xa74 for a civilian (0xff; for other objects 0xff or fogged, 2),
    // that the object accepts (slot 78) in its own zone. When the object
    // cannot reach it within its line of sight less 1 (slot 114), the
    // tile is marked 1 (given up) and the search starts again from the
    // object's place, or, from there already, a corner of the least
    // explored sixteenth of the map (+0x2228's counts, a random 0 to 99
    // added) is taken, a corner drawn at random; a tile it reaches is
    // marked 0. The tile into the pointers, 1; with none the zone fogged
    // again (refogZone), 0.
    int findExploreTarget(int id, float x, float y, float *outX, float *outY);
    // Whether a tile of the eight around a tile (on the map) is a beach.
    int isNextToBeach(int x, int y);           // 0x505df0
    // The number of its player's docks (45) of its buildings (+0xab0) in
    // a zone of a zone map.
    int countDocksInZone(int zone, class RGE_Zone_Map *zoneMap);   // 0x5093a0
    // The attack map (g_attackMap) made around a tile: cleared, its origin
    // the tile, each rectangle of the +0x2120 table its player attacked a
    // player in (+0x18 its index, +0x19 the player) raised by 1; its
    // highest value.
    int makeAttackMap(unsigned int player, int x, int y);  // 0x50ddc0
    // The threat map (g_threatMap) made around a tile: cleared, its origin
    // the tile, the square of the line of sight of each object of the
    // +0xa20 table of an owner index (+0x14) that is still there raised by
    // 5 when its slot 74 is above 0, else by 1; its highest value.
    int makeThreatMap(unsigned int player, int x, int y);  // 0x50f4b0
    // A landing place for a carrier's unit near a target (its id; the
    // unit and the carrier by their ids): of the beach tiles in sight
    // within a range of the target, in the unit's zone (that of the land
    // tile nearest the place given, within 4) and the carrier's, with every
    // tile of the 5 by 5 around either water or one the carrier can stand
    // on (slot 78), the one of the highest score: its distance from the
    // target, a random 0 to 3 x range less the threat map's value there
    // (makeThreatMap of the target's owner, scaled to the range), the range
    // added when the carrier reaches within 1 of the target in a line (slot
    // 121), the distance lowered by the attack map's (makeAttackMap). Into
    // the point; 0 for none.
    int findLandingPlace(int x, int y, TribeInformationPoint *place, int target, int range, int unit,
                         int carrier);  // 0x502c50
    // The target of a player's objects (-1 any player's) for a group, its
    // +0xa20 entry (its +0x18 counted up), NULL for none; the target's
    // kind (an entry's +0x1c, 1 for one of the group's own targets) and
    // whether a transport must carry the group given back. A group with
    // targets of its own (+0x188) takes the last one its leader can reach
    // in its zone. Else, the first time (bit 6 of +0x1f0 clear) every
    // object it knows (of the player, alive, not an ally's, seen or a
    // master of class 80, not moving (slot 168)) is weighed (the list's
    // 0x512020): for a group on land not a boat nor a master of class 45;
    // for one at sea a boat, a dock, or a wall (27) with a tile of the
    // leader's zone within 3; with `otherZone` not one in the leader's
    // zone; for monks one the monk may convert (unit AI slot 49); for a
    // petard a building but a farm or a few others; for siege a
    // building. The areas attacked lately (the +0x391c list's of the
    // player, within 15 minutes) are kept out of the paths. Then, best
    // first, while the turn's time (from `time`) lasts (else bit 6 set and
    // the index kept in +0x2f4 for the next turn): one the leader reaches
    // (canReach, the members' least range at most 16, the group's path);
    // or, with `transport`, one by water (kind 0, or 1 without the
    // strategic number 241) the leader reaches by the grid (slot 117; a
    // transport needed unless it finds no shore (slot 118) and reaches it
    // after all); or one of kind 1 behind walls (slot 116, class 27), the
    // walls made the group's targets before it.
    TribeInformationEntry34 *findGroupTarget(int player, class TacticalAIGroup *group, unsigned int time,
                                             int *kind, int otherZone, int transport, int *byTransport);  // 0x5130d0
    // What a group's members (their ids and count) have in common, 0 when
    // one is gone, in another zone, or at sea while the first is on land
    // or the reverse: whether they are on land (no boat), their zone,
    // their middle; whether all are monks (class 18; the first monk's id
    // kept unless one is), whether one is a petard (440) and one a siege
    // weapon (35, 422, 548) with slot 138 above 0 (both only set).
    int describeGroup(int *members, int count, int *onLand, int *zone, Vector3 *centre, int *allMonks, int *monk,
                      int *hasPetard, int *hasSiege);  // 0x514920
    // The objects it knows of its player's enemies (alive, with hit
    // points) whose range (slot 75) reaches a place (x, the height, y;
    // from their edges), their ids into an array emptied first.
    void findThreatsAt(Vector3 place, ManagedArray<int> *threats);  // 0x502690
    // An object of another player than its allies (of Gaia only a predator
    // or a boar) within the strategic number 74 of its town centre kept:
    // in +0x38c8 a building (one past the number 250 only of the player
    // the number 249 names), in +0x38dc a civilian, in +0x3904 a living
    // boar, else in +0x38f0.
    void noteIntruder(RGE_Static_Object *object);  // 0x512db0
    // Of its player's buildings (+0xab0), the monastery (104) above a
    // fifth of its hit points nearest a place (by its edges): its id, -1
    // for none (the tactical AI's relic carriers).
    int findNearestMonastery(float x, float y);    // 0x512fd0
    // The four lists of intruders made again from the objects it knows
    // (none without a town centre); the next time 15 seconds on.
    void findIntruders();                       // 0x514850
    // What it knows of an object kept in its +0xa20 entry (the entry of
    // its id, else the first free one, else the table doubled): the object
    // noted as an intruder first; its type counted again for its owner
    // when it changed (countType); with the strategic number 201 at 1, for
    // the player the world names (or 0xff) and an object of a human
    // player in a single player game (the options' +0x408 clear) whose
    // command log's +0x2c is 1, its category counted in
    // +0x2364; an object of another player new to the table counted
    // (countSighting). The entry; NULL without an object.
    TribeInformationEntry34 *rememberObject(int id, short master, short objectClass, TribeInformationTile tile,
                                            unsigned char owner, unsigned short hitPoints, int unk18, char unk1c,
                                            float totalAttack, float reloadTime, float maxRange,
                                            RGE_Static_Object *object);    // 0x500c40
    // rememberObject of an object as it is (an object of a player's unit or
    // one to defend seen).
    TribeInformationEntry34 *rememberObject(RGE_Static_Object *object);  // 0x501230
    // A resource object entered in the list of its resource (+0x22f0: 0
    // food, 1 wood (class 15), 2 stone (class 8), 3 gold (class 32)), the
    // list doubled when full (100 at first): its distance to the nearest
    // drop site (a mill only for other than a boar) and the resource's
    // nearest kept; an entry of its id only has its distance found again.
    // A new berry bush, stone or gold near enough the town centre (the
    // strategic numbers 87 and 86) is noted (findResourcesNearTown's).
    int addResource(RGE_Static_Object *object); // 0x5012e0
    // An object of a type (typeIndex) counted for a player (1 to 8), or
    // taken off the count.
    void countType(int player, int type, bool add);    // 0x501a20
    // The category of an object's class (0 to 8), -1 for none: what
    // rememberObject counts in +0x2364.
    int objectCategory(RGE_Static_Object *object);  // 0x502560
    // The type (0 to 156) the information AI counts an object of a master
    // and class as, -1 for none.
    static int typeIndex(short master, short objectClass);  // 0x5051a0
    // An object it knows (by its id) counted for its owner: its type
    // (countType), and a building (+0x3880) but for a gate or a wall
    // (+0x3860), or another object (+0x38a0).
    void countSighting(int id);                 // 0x506300
    // An object type of a kind (0 to 3) it keeps track of, added to the
    // kind's list.
    void addTrackedType(int kind, int type);    // 0x501890
    // enable-wall-placement: a ring (0 or 1) that has lines marked (its
    // +0x0) to be built.
    void enableWallPlacement(int ring);         // 0x502670
    // The place of a gate in a ring of wall (0 or 1, built and with lines):
    // the first line with an end set (+0x4) not given one yet (+0x8), 3
    // tiles long or more (4 once the ring has 4 long lines): its index
    // and middle (the half tile added as the line runs), counted given
    // (+0x8, the ring's +0x8) with `take`. The gate's type for the line's
    // direction (490, 487, 665 or 673), -1 for none.
    int findGatePlace(int ring, int *line, float *x, float *y, int take);   // 0x503b50
    // The share of a ring of wall built (+0x10), 100 for a ring not
    // planned or without lines.
    int getWallPercentDone(int ring);           // 0x504f80
    // The gates given a ring (its +0x8; 0 for a ring not planned or
    // without lines: gate-count), the share of its length left to build
    // (wall-invisible-percentage), and the length left to build with its
    // +0x1c (can-afford-complete-wall).
    int getGateCount(int ring);                 // 0x503d10
    int getWallRemainingPercent(int ring);      // 0x504fb0
    int getWallLengthToBuild(int ring);         // 0x505160
    // The first line of a ring with nothing left (+0x10) and a length to
    // build (+0x14); NULL for none.
    TribeInformationWallLine *findWallLineToBuild(int ring);    // 0x505110
    // The nearest distance of a kind of food (0, 1, 2: the entries 6, 4
    // and 5 of +0x2320; any other the entry 0), and the id of the object at
    // that distance (+0x2340) (the AI's facts and the tactical AI's hunters
    // ask them).
    int getNearestFoodDistance(int kind);       // 0x501f50
    int getNearestFoodId(int kind);             // 0x501f70
    static int foodKindIndex(int kind);         // 0x5060f0
    // The player's objects of the first two types of the group -255 (0 for
    // no player; the tactical AI counts its hunters with it).
    int countGroup255(WorldPlayer *player);     // 0x5050c0
    // A resource object (by its id) of a resource's list given a number of
    // turns to be passed over (its +0x14); whether it is in the list.
    int skipResource(int resource, int id, int turns);    // 0x50dd00
    // The resource object of a resource's list (+0x22f0) for an object
    // (a gatherer) to gather from, -1 for none: entries gone, passed over
    // (+0x14, one turn counted off), passed over in the last minute
    // (+0x1c), of the excluded ids or beyond the strategic number of their
    // resource's distance to a drop site (233 to 238; a boat: 236) left out;
    // a boat only fish (5, 31, 33), else no fish; each kind with no more
    // than so many gatherers on it (its +0x54, with the tactical AI's
    // targets' count when given); the lowest score (twice the distance, ten
    // times; nearer or further than 2 and 4 tiles; sheep, berries, the
    // times it was chosen; reached in the object's zone) taken: its place
    // into x and y, its +0x18 into unk, chosen once more. An entry found
    // gone that was the resource's nearest has the nearest found again
    // (findNearestEntry).
    int findGatherTarget(int resource, RGE_Static_Object *object, float *x, float *y, int *unk, int *excluded,
                         int excludedCount, TacticalAIList *targets);  // 0x5030a0
    // Whether a tile (on the map) is explored (+0xa74 not 0xff; the
    // tactical AI's explorers ask it).
    int isExplored(int x, int y);               // 0x50f960
    // A tile for an object (by its id) to explore: the nearest (from its
    // edges) of the tiles not explored of the objects it knows of other
    // players than its own and Gaia, in the object's zone; whether the
    // object can reach it (its slot 114, within its sight less 1) marked
    // in +0xa74 (0 it can, 1 it cannot). 1 when it can, else 0 (0 for no
    // tile: tile is then not set).
    int findExploreTile(int id, TribeInformationPoint *tile);  // 0x50fa40
    // The nearest of a resource's list (by its distance to a drop site,
    // +0x16) that is not gone found again into +0x2320 and +0x2340
    // (-1 for none).
    void findNearestEntry(int resource);        // 0x50ffa0
    // The first object type of a group of types (the scripts' negative
    // numbers, -399 to -245; -1 for none) and the next of its group after
    // a type (-1 at the end); with the package 0 (hasPackage0) some groups
    // of ships start with other types (1104, 1103) and the group of 7 runs
    // on to 1155. The AI's facts and actions ask them.
    int getGroupFirstType(int group);           // 0x503750
    int getGroupNextType(int type);             // 0x503db0
    // The last of a group the player may make (0x503d60; -1 for none).
    int getLatestOfGroup(int group);                // 0x503d60
    // The group of types an object type belongs to (-399 to -245), -1 for
    // none (0x504780).
    int getTypeGroup(int type);
    // The id of a building of the player to research a technology at
    // (0x503020), to train a unit at (0x503060): the main AI's 0x5159f0 of
    // its location's type; -1 for none.
    int getResearchBuilding(int tech);                 // 0x503020
    int getTrainBuilding(int type);                 // 0x503060
    // A goal of the scripts (0 to 511; -1 out of range), and one set
    // (nothing out of range).
    int getGoal(int index);                     // 0x503d40
    void setGoal(int index, int value);         // 0x50dcb0
    // What it knows of a player's (1 to 8) buildings (0x504ff0) and of
    // its buildings but gates and walls (0x505010) (+0x3860).
    int getKnownBuildingCount(int player);
    int getKnownNonWallBuildingCount(int player);
    // The same of its other objects ([16 + player - 1]: players-unit-count).
    int getKnownUnitCount(int player);          // 0x505030
    // up-remaining-boar-amount (0x50a2c0): the food left in the nearest boar
    // once one of the player's hunters has it for its target, -1 for none.
    int getRemainingBoarAmount();               // 0x50a2c0
    // Whether an object it knows of another player, in a zone, is of one of
    // a list of classes; and the entry of the one seen last (NULL for
    // none). The main AI asks them of a dock (the strategic number 281).
    bool hasOtherInZone(unsigned short zone, ManagedArray<int> *classes);     // 0x506030
    TribeInformationEntry34 *findLastSeenInZone(unsigned short zone, ManagedArray<int> *classes);  // 0x5080c0
    // 0x505050: what it knows of a player's (1 to 8) objects of a type
    // index (typeIndex), -1 out of range.
    int getTypeCount(int player, unsigned int type);
    // 0x505090 (the players' unit and building counts): the same of a
    // master (typeIndex of it, any class).
    int getKnownMasterCount(int player, int type);
    // A ring of wall around its town centre (0 or 1; from the AI's
    // 0x4f70f0) taken from the map's wall of the player: its lines made of
    // the wall's segments, which it frees (the wall left without them).
    void setWall(int ring, struct TerrainWall *wall);   // 0x507cb0
    // Whether the object's class is a building's (3, 27, 39, 49, 52 or 60).
    int isBuilding(RGE_Static_Object *object);  // 0x507fa0
    // The +0xa20 entry of an object's id, or none (-1 has none).
    TribeInformationEntry34 *findEntry(int id); // 0x509570
    // Told of an object of its player that goes (by its id; the main AI's
    // removeObject): out of +0xab0 and +0xa9c; then, when the object is
    // found, its +0xa20 entry given its owner's index, the nearest
    // resources of its master found again (updateNearestFor), its master's
    // count taken one off, and a building's count (+0x20a4) too.
    void removeObject(int id);                  // 0x50a3f0
    // At the first pass of the main AI's update: the map's size kept and the
    // profile's file named after the player's profile in use
    // ("profiles\\<name>.uh").
    int startGame();                            // 0x507e60
    // Whether a berry bush (class 7, of the food list) lies within the
    // strategic number 87 (the mill's distance) of the town centre, and
    // stone and gold within the number 86 (the camps'), each looked for
    // until one is found (any one without a town centre); entries left out
    // (+0x15) or taken (+0x14) are passed over. The tactical AI's numbers
    // 86 and 87 run it when they are set.
    void findResourcesNearTown();               // 0x509f00
    // The strategic number 105 passed on (+0x2124).
    void setLearningEnabled(int value);               // 0x50dd50
    // A tile its player explored (WorldPlayer's slot 15): marked 0 in
    // +0xa74 when it is on the map.
    void tileExplored(int x, int y);            // 0x50dd60
    void setMainAI(TribeMainDecisionAIModule *mainAI);  // 0x50dcd0
    // A building's place (its master and tile) and whether it stands there
    // kept in +0x20bc: the entry of that place, else the first free one,
    // else the table doubled (the new entries free, with the flag given).
    void setBuildingPlace(int master, int x, int y, char standing);    // 0x50f770
    // One of its player's objects damaged (WorldPlayer's slot 71, which
    // the combat object's damage calls): a node put last in the +0x391c
    // list: the object's id and place, its attacker's id, player, range
    // (at least 4) and place, or -1, -1, 5 and the object's place for no
    // attacker, and the world's time. Nothing for no object.
    void noteAttacked(int id, int attackerId);  // 0x5125a0
    // The entry of a building's place (its master and tile) given a state;
    // a state 3 frees the entry (-1, its tile 0, the state kept 3). Nothing
    // for a place it does not hold.
    void updateBuildingPlace(int master, int x, int y, char state);   // 0x50a340
    // The nearest resource of a kind (0 to 3: m_resources' list) found
    // again; for food also the nearest deer (6), boar (7) and dead boar (5),
    // and the nearest of those (4).
    void findNearest(int kind);                 // 0x510130
    // The resources a drop site of a master type takes, their nearest
    // found again: a town centre (109) all four, a mining camp (584) gold
    // and stone, a mill (68) or a dock (45) food, a lumber camp (562)
    // wood.
    void updateNearestFor(int master);          // 0x5103b0
    // The first of the destructor's two calls: what the AI learnt of the
    // game written to the file named at +0x2128 when +0x2124 (the
    // strategic number 105) is 1 (the Definitive Edition's loadLearnInfo
    // reads such a file back).
    Result saveLearnInfo();                     // 0x510430
    // What the AI learnt of a scenario of a name read back (the world
    // player's set-up asks it for a named scenario; the Definitive
    // Edition's loadLearnInfo).
    Result loadLearnInfo(const char *scenarioName);     // 0x5081a0
    // What it learnt of the game (+0x2364, 0x2c bytes) written to its
    // profile's file (m_profileName) when its player is the one that
    // decides for the computer players (the world's +0x226) or none does.
    Result saveProfile();                       // 0x511bf0

    ManagedArray<int> m_takenFarms;                 // +0xf0
    TribeMainDecisionAIModule *m_mainAI;        // +0x104
    int m_doctrine;                              // +0x108, -1
    int m_goals[0x200];                         // +0x10c, the scripts' goals, -1
    int m_randomNumber;                         // +0x90c, generate-random-number's, -1
    int m_tributeReceived[8][4];                        // +0x910
    int m_tributeMemory[8][4];                        // +0x990
    int m_mapWidth;                             // +0xa10, -1
    int m_mapHeight;                            // +0xa14, -1
    int unk_0xa18;                              // +0xa18
    int m_knownObjectRoom;                              // +0xa1c, the length of +0xa20 (500)
    TribeInformationEntry34 *m_knownObjects;         // +0xa20
    ManagedArray<int> m_seenObjects;                // +0xa24
    ManagedArray<int> m_seenUnits;                // +0xa38
    ManagedArray<int> m_seenArtifacts;                // +0xa4c
    ManagedArray<int> m_objectsToDefend;                // +0xa60
    InfluenceMap m_explorationMap;                     // +0xa74, 480 x 480 tiles of 0xff
    ManagedArray<int> m_playerObjects;                // +0xa9c
    ManagedArray<int> m_playerBuildings;                // +0xab0
    // The player's objects counted by their master type (0x500b80).
    int m_objectCounts[0x578];                  // +0xac4
    int m_playerBuildingCount;                             // +0x20a4, objects counted by 0x500b80
    // +0x20a8: the last wall's place (x, y; -1 for none), +0x20b0 the one
    // before it (TribeInformationPoints, findBuildingPlace).
    int m_lastWallPlaces[4];                          // +0x20a8, -1
    int m_buildingPlaceRoom;                             // +0x20b8, the length of +0x20bc (200)
    TribeInformationEntry10 *m_buildingPlaces;        // +0x20bc
    int m_wallRingIndex;                             // +0x20c0
    TribeInformationWall m_walls[2];            // +0x20c4
    int m_threatRoom;                             // +0x211c, the length of +0x2120 (25)
    TribeInformationEntry28 *m_threats;        // +0x2120
    int m_learningEnabled;                             // +0x2124
    char m_learnFile[0x100];                     // +0x2128, not set by the constructor
    TribeInformationEntry30 m_regionCounts[4];      // +0x2228
    int **m_trackedTypes;                       // +0x22e8, a list per kind
    int *m_trackedTypeCounts;                   // +0x22ec, the lists' lengths
    // A list per resource (0 food, 1 wood, 2 stone, 3 gold) of the
    // resource objects it knows, entries of 0x20 bytes: its length and
    // room.
    TribeInformationResource *m_resources[4];   // +0x22f0
    int m_resourceCounts[4];                          // +0x2300, the lengths
    int m_resourceRooms[4];                          // +0x2310, the room
    // Per resource (0 to 3, then 4 to 7 for kinds of food): the nearest
    // distance of the resource's +0x22f0 entries (0x510130) and that
    // entry's object.
    int m_nearestResourceDistances[8];                          // +0x2320, -1 (0 to 3), 0xff (4 to 7)
    int m_nearestResourceIds[8];                          // +0x2340, -1
    int m_forestTiles;                          // +0x2360, explored with trees on a forest terrain
    int m_learnedCategoryCounts[11];                         // +0x2364
    char m_profileName[0x104];                  // +0x2390, "profiles\\default.uh"
    char m_monkTargetPlayers[9];                         // +0x2494
    char m_wonderTargetPlayers[9];                         // +0x249d
    int m_noForageNear;                         // +0x24a8, no forage within 8 of a drop site (the update)
    // A berry bush, gold and stone near enough the town centre were found
    // (findResourcesNearTown).
    int m_bushNearTown;                         // +0x24ac
    int m_goldNearTown;                         // +0x24b0
    int m_stoneNearTown;                        // +0x24b4
    int m_forestSeen;                           // +0x24b8
    // The times of the update's last runs: countSightings (+0x24bc), the
    // fog (+0x38c0) and the food (+0x38c4) (each random at first, below
    // 150000, 60000 and 7500), and the next findIntruders (+0x3918).
    unsigned int m_lastSightingsCount;          // +0x24bc
    // m_typeCounts: the objects it knows per player (1 to 8) by type (157
    // each, typeIndex: [(player - 1) * 157 + type]); m_knownCounts: per
    // player the buildings but gates and walls ([player - 1]), the buildings
    // ([8 + player - 1]) and the other objects ([16 + player - 1]).
    int m_typeCounts[0x4e8];                    // +0x24c0
    int m_knownCounts[24];                         // +0x3860
    unsigned int m_lastFogCheck;                // +0x38c0
    unsigned int m_lastFoodSearch;              // +0x38c4
    // The intruders in the town (noteIntruder).
    ManagedArray<int> m_intruderBuildings;      // +0x38c8
    ManagedArray<int> m_intruderCivilians;      // +0x38dc
    ManagedArray<int> m_intruderUnits;          // +0x38f0
    ManagedArray<int> m_intruderBoars;          // +0x3904
    unsigned int m_nextIntruderCheck;           // +0x3918
    TribeInformationEntry2c m_attacks;         // +0x391c
    TribeInformationEntry2c *m_firstAttack;        // +0x3948, &m_attacks
    TribeInformationEntry2c *m_lastAttack;        // +0x394c, &m_attacks
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(TribeInformationEntry34) == 0x34, "");
static_assert(offsetof(TribeInformationEntry28, unk_0x24) == 0x24, "");
static_assert(sizeof(TribeInformationEntry28) == 0x28, "");
static_assert(sizeof(TribeInformationEntry2c) == 0x2c, "");
static_assert(sizeof(TribeInformationResource) == 0x20, "");
static_assert(offsetof(TribeInformationAIModule, m_mainAI) == 0x104, "");
static_assert(offsetof(TribeInformationAIModule, m_knownObjects) == 0xa20, "");
static_assert(offsetof(TribeInformationAIModule, m_explorationMap) == 0xa74, "");
static_assert(offsetof(TribeInformationAIModule, m_objectCounts) == 0xac4, "");
static_assert(sizeof(TribeInformationWallLine) == 0x28, "");
static_assert(sizeof(TribeInformationWall) == 0x2c, "");
static_assert(offsetof(TribeInformationAIModule, m_walls) == 0x20c4, "");
static_assert(offsetof(TribeInformationAIModule, m_threats) == 0x2120, "");
static_assert(offsetof(TribeInformationAIModule, m_trackedTypes) == 0x22e8, "");
static_assert(offsetof(TribeInformationAIModule, m_profileName) == 0x2390, "");
static_assert(offsetof(TribeInformationAIModule, m_noForageNear) == 0x24a8, "");
static_assert(offsetof(TribeInformationAIModule, m_intruderBuildings) == 0x38c8, "");
static_assert(offsetof(TribeInformationAIModule, m_attacks) == 0x391c, "");
static_assert(sizeof(TribeInformationAIModule) == 0x3950, "");
#endif
