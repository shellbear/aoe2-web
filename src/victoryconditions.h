// victoryconditions.h: what a player's victory and its score are measured
// by (RGE_Victory_Conditions, by RTTI; a player's +0x24): two lists of
// entries the world's new game fills, one of points (0x34 bytes each) and
// one of attributes (0x28 bytes each), each entry made zeroed (calloc) and
// put at the head of its list.
//
// Original path: not known; victoryconditions.cpp is provisional. Its code
// lies behind tvw_main.cpp's (from 0x870c50). The class name is from RTTI
// (the virtual table at 0x9e6c2c, four slots); every other name is ours.
// Partly reconstructed: the destructor (0x870ca0, not virtual: the player's
// destructor calls it and deletes 0x28 bytes), the adders the world's new
// game calls (0x870d30 to 0x8711e0), the points' clearing and the removal of
// a point and an entry (0x873710, 0x873760) and of an object's points
// (0x873810), the constructors (0x870c50, and from a stream 0x86fec0), slot 0 and its kinds (0x872200 to 0x8726e0), the point of an index
// (0x871790), slot 3 the save (0x872840), slot 1 and the points' kinds
// (0x871890 to 0x8720f0, 0x872780), slot 2 (0x871300).

#pragma once

#include <stddef.h>

#include "engine/result.h"

class Stream;

class WorldPlayerBase;

class RGE_Static_Object;

// An entry of the points (0x34 bytes; 0x870d30 makes one). Its kinds: 0 an
// object to have, 1 a count of objects of a kind, 2 an object to destroy, 3
// a player's objects, 4 an object in an area, 5 an object to take to
// another, 6 an attribute's amount, 7 a part of the map explored, 8 objects
// of a kind in an area, 9 a count, 10 a player, 12 an amount, 100 the
// derived class's (0x869bb0).
struct RGE_Victory_Point {
    unsigned char m_type;               // +0x0
    int m_count;                        // +0x4
    int m_objectId;                     // +0x8, also a player's (kinds 3, 10); for kinds 2, 4 and 5 the object's owner (its +0x10)
    float m_x1;                         // +0xc, with the next three an area
    float m_y1;                         // +0x10
    float m_x2;                         // +0x14
    float m_y2;                         // +0x18
    int m_attribute;                    // +0x1c, or the kind of the objects
    int m_amount;                       // +0x20
    RGE_Static_Object *m_object;        // +0x24
    RGE_Static_Object *m_target;        // +0x28
    unsigned char m_group;             // +0x2c, its group (updateState)
    unsigned char m_includesAllies;             // +0x2d
    unsigned char m_state;             // +0x2e, its state: 1 and 3 settled (not checked again), 2 met
    unsigned char m_isGrouped;             // +0x2f, marked while updateState groups the points
    RGE_Victory_Point *m_next;          // +0x30
};

// An entry of the attributes (0x28 bytes; 0x871020 makes one).
struct RGE_Victory_Entry {
    unsigned char m_type;               // +0x0, 0xff until given one
    unsigned char m_isSettled;              // +0x1
    unsigned char unk_0x2;              // +0x2
    int m_group;                        // +0x4
    int m_attribute;                    // +0x8, the player's attribute it reads
    int m_attribute2;                   // +0xc, a second attribute (the kind 7)
    int m_stepAmount;                       // +0x10, the amount it measures by (its step or its goal)
    int m_stepScore;                       // +0x14, the score it gives (each step, or once)
    int m_currentScore;                       // +0x18, the score it gives now
    float m_lastAmount;                     // +0x1c, the attribute's amount last read (the most for the kinds 3 and 4)
    float m_lastAmount2;                     // +0x20, the second attribute's (the kind 7)
    RGE_Victory_Entry *m_next;          // +0x24
};

struct RGE_Victory_Entry;

class RGE_Victory_Conditions {
public:
    // 0x870c50: no points and no entries yet, for a player.
    explicit RGE_Victory_Conditions(WorldPlayerBase *player);
    // 0x86fec0: read back from a saved game, for a player, with the
    // player's slot 74's two flags (whether the points' players are mapped
    // to the world's; whether a version leads, at 1). A failure is left in
    // `result`.
    RGE_Victory_Conditions(Result *result, WorldPlayerBase *player, class Stream *stream, bool mapPlayers,
                           unsigned char withVersion);
    // 0x870ca0: frees every point and entry. Not virtual.
    ~RGE_Victory_Conditions();

    // Slot 0 (0x872200): an entry brought up to date by its kind (+0x0: 0
    // to 5 and 7; any other none).
    virtual void checkEntry(RGE_Victory_Entry *entry);
    // Slot 1 (0x871b20): a point brought up to date by its kind (+0x0: 0
    // to 10 and 12; any other none). The class's key function.
    virtual void checkPoint(RGE_Victory_Point *point);
    // Slot 2 (0x871300): a point's text, in a new block (calloc) the
    // caller frees.
    virtual char *describePoint(RGE_Victory_Point *point);
    // Slot 3 (0x872840): the conditions' part of a saved game (the
    // player's save_info).
    virtual Result save(Stream *outfile);

    // 0x870d30: a new entry of the points, at the head of their list; NULL
    // when it cannot be had.
    RGE_Victory_Point *addPoint(unsigned char first, unsigned char second);
    // 0x871790 (the strategy AI's update calls it): the point of an index
    // in the list, NULL past its end.
    RGE_Victory_Point *getPoint(int index);
    // The entries' kinds (slot 0), each nothing for an entry settled (+0x1
    // set); the score (+0x1c) moves by the change of what the entry gives
    // (+0x18). 0x872280, kind 0: its score for each step (+0x10) of the
    // attribute (none for a step 0). 0x8722e0, kind 7: the same for the
    // difference of two attributes. 0x872360, kind 1: the first to reach
    // the goal: settled lost (1) when another player is there too, else won
    // (2) with its score. 0x872430, kind 4: the score for each step of the
    // most it has had. 0x8724a0, kind 3: the most it has had against the
    // goal (+0x10, raised to the most any other player has): its score
    // above it, kept when level, none below. 0x8725a0, kind 2: its score
    // with the goal reached and no other player above it (kept when one is
    // level); 0x872690, kind 5: the same with none below it.
    void checkAttributeSteps(RGE_Victory_Entry *entry);
    void checkAttributeDifference(RGE_Victory_Entry *entry);
    void checkFirstToReach(RGE_Victory_Entry *entry);
    void checkMostSteps(RGE_Victory_Entry *entry);
    void checkMostAgainstOthers(RGE_Victory_Entry *entry);
    void checkHighest(RGE_Victory_Entry *entry);
    void checkLowest(RGE_Victory_Entry *entry);
    // The points' kinds (slot 1); the state (+0x2e) as updateState reads
    // it. 0x871a70, kind 0; 0x871be0, kind 1; 0x871ea0, kind 2; 0x871fc0,
    // kind 3; 0x871940, kind 4; 0x8719b0, kind 5; 0x871890, kind 6;
    // 0x8720f0, kind 7; 0x871d20, kind 8; 0x871ed0, kind 9; 0x8720d0, kind
    // 10; 0x872780, kind 12 (each described at its code).
    void checkOwnPoint(RGE_Victory_Point *point);
    void checkCountPoint(RGE_Victory_Point *point);
    void checkDestroyPoint(RGE_Victory_Point *point);
    void checkKilledPoint(RGE_Victory_Point *point);
    void checkInAreaPoint(RGE_Victory_Point *point);
    void checkDeliverPoint(RGE_Victory_Point *point);
    void checkAttributePoint(RGE_Victory_Point *point);
    void checkExplorationPoint(RGE_Victory_Point *point);
    void checkCountInAreaPoint(RGE_Victory_Point *point);
    void checkNoneLeftPoint(RGE_Victory_Point *point);
    void checkPlayerPoint(RGE_Victory_Point *point);
    void checkScorePoint(RGE_Victory_Point *point);
    // 0x8737b0: every entry and point not settled (states 1 and 3: +0x1
    // and +0x2e) brought up to date (slots 0 and 1), then the whole
    // (updateState); its state (+0x10): at 1 the player's turn calls its
    // slot 1 with 2.
    unsigned char update();
    // 0x871210: the state (+0x10) from the points' groups (+0x2c): 2 once a
    // group with no point at 1 has a point met (2) and none but met and
    // failed (3) ones (the failed counted over all the groups so far), 1
    // when every group has a point at 1, else 0; nothing without points.
    void updateState();
    // 0x8717f0: the amount (+0x1c) of the last entry made first of a kind
    // (+0x2), 0 for none: the statistics' numbers.
    int getEntryAmount(unsigned char kind);
    // 0x871820 (the AI's fact values ask it): its +0x1c.
    int getScore();
    // 0x871830: the score of the entries of a group (+0x4; 0xff all).
    int getEntriesScore(unsigned char group);
    // 0x871860: the score (+0x18) of the last entry made first of a kind
    // (+0x2), 0 for none (WorldPlayer's AI log).
    int getEntryScore(char kind);
    // 0x873850: whether its conditions are met (state 2).
    bool isMet();
    // 0x873810: the points of an object that goes away (as theirs or as
    // their target) taken out.
    void removeObject(class RGE_Static_Object *object);
    // 0x871020: a new entry of the attributes, at the head of their list,
    // of no kind yet; NULL when it cannot be had.
    RGE_Victory_Entry *addEntry(unsigned char first, unsigned char second);
    // 0x871090, 0x871140, 0x871190: an entry of the kind 0, 4 or 3 for one
    // of the player's attributes (none for an attribute it does not have).
    bool addAttribute(unsigned char second, unsigned char first, int attribute, int value, int unk);
    bool addAttributeOfKind4(unsigned char second, unsigned char first, int attribute, int value, int unk);
    bool addAttributeOfKind3(unsigned char second, unsigned char first, int attribute, int value, int unk);
    // 0x8710e0: an entry of the kind 7 for two of the player's attributes.
    bool addAttributePair(unsigned char second, unsigned char first, int attribute, int attribute2, int value,
                          int unk);
    // 0x8711e0: an amount of the points (the kind 12).
    bool addAmount(unsigned char first, int amount, unsigned char second);
    // 0x870d80 to 0x870fe0: a point of each kind (see RGE_Victory_Point),
    // made with addPoint; false when it cannot be had (and, for an
    // attribute, for one the player does not have).
    bool addAttributePoint(unsigned char first, int attribute, int amount, unsigned char second);   // 0x870d80
    bool addDeliverPoint(unsigned char first, RGE_Static_Object *object, RGE_Static_Object *target); // 0x870dc0
    bool addAreaPoint(unsigned char first, RGE_Static_Object *object, float x1, float y1, float x2, float y2); // 0x870e00
    bool addObjectPoint(unsigned char first, RGE_Static_Object *object, unsigned char second);       // 0x870e50
    bool addCountPoint(unsigned char first, int count, int kind, unsigned char second);              // 0x870e80
    bool addCountInAreaPoint(unsigned char first, int count, int kind, float x1, float y1, float x2, float y2,
                             unsigned char second);                                                  // 0x870eb0
    bool addPlayerObjectsPoint(unsigned char first, int count, int kind, int player);                // 0x870f10
    bool addKind9Point(unsigned char first, int count, int unk);                                    // 0x870f50
    bool addDestroyPoint(unsigned char first, RGE_Static_Object *object);                           // 0x870f80
    bool addPlayerPoint(unsigned char first, int player);                                            // 0x870fb0
    bool addExplorationPoint(unsigned char first, int percent, unsigned char second);                // 0x870fe0
    // 0x8717c0: lets go of every point.
    void clearPoints();
    // 0x873710, 0x873760: unlink and free one point, one entry (none when
    // it is not in the list).
    void removePoint(RGE_Victory_Point *point);
    void removeEntry(RGE_Victory_Entry *entry);

    RGE_Victory_Point *m_points;        // +0x4
    int m_pointCount;                   // +0x8
    WorldPlayerBase *m_player;          // +0xc
    unsigned char m_state;             // +0x10, the state (updateState)
    RGE_Victory_Entry *m_entries;       // +0x14
    int m_entryCount;                   // +0x18
    int m_score;                       // +0x1c
    int unk_0x20;                       // +0x20
    int unk_0x24;                       // +0x24, -1 at first
};

// The game's victory conditions (TRIBE_Victory_Conditions, by RTTI; 0x28
// bytes, no member of its own): a point of the kind 100, a technology
// researched. Written in tvictoryconditions.cpp.
class TRIBE_Victory_Conditions : public RGE_Victory_Conditions {
public:
    // 0x869b50: the base's.
    explicit TRIBE_Victory_Conditions(WorldPlayerBase *player);
    // 0x869ae0: the same read back from a saved game (WorldPlayer's slot
    // 74).
    TRIBE_Victory_Conditions(Result *result, WorldPlayerBase *player, class Stream *stream, bool mapPlayers,
                             unsigned char withVersion);
    // Slot 1 (0x869be0): a point of the kind 100 is checked here, any other
    // by the base.
    void checkPoint(RGE_Victory_Point *point) override;
    // 0x869bb0: a point of the kind 100 for a technology (its number in
    // the amount); false when it cannot be had.
    bool addResearchPoint(unsigned char first, int tech);
    // 0x869c00: a technology's point is met (+0x2e = 2) once the player has
    // researched it (its state in the tech tree is 3).
    void checkResearchPoint(RGE_Victory_Point *point);
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Victory_Point) == 0x34, "");
static_assert(sizeof(RGE_Victory_Entry) == 0x28, "");
static_assert(offsetof(RGE_Victory_Conditions, m_entries) == 0x14, "");
static_assert(sizeof(RGE_Victory_Conditions) == 0x28, "");
#endif
