// group.h: the world's groups of units (BUnitGroup, by RTTI, derived from
// BMotion; 0x4d4 bytes). The one at the world's +0x48 is the head of a
// circular list of them (+0xbc the next, +0xc0 the previous), which 0x735910
// deletes through their virtual destructor, as the world's destructor does
// the head. An object of a group keeps its number (the object's +0x84).
//
// Original path: group.cpp, the path its checks pass (0x7d7890 to 0x7ea0b0).
// The class name is from RTTI (its virtual table 0x9e0ab4, 41 slots); every
// other name is ours (member names after the Definitive Edition's where it
// has the same thing). Partly reconstructed (group.cpp): the constructor and
// its members' constructors, which the world's constructor reaches, and the
// adding and taking out of units the commands reach, and the save (slot
// 38) and the load (slot 39), with their parts'.

#pragma once

#include "motion.h"

// A list's entry of the group's +0x130 list (0x38 bytes; class not known):
// twelve words, then the next and the previous entries (0x7d7380).
class BStoredPosition {
public:
    BStoredPosition();                      // 0x7d7380

    int m_positionX;                        // +0x0
    int m_positionY;                        // +0x4
    int m_positionZ;                        // +0x8
    int m_forwardX;                        // +0xc
    int m_forwardY;                       // +0x10
    int m_forwardZ;                       // +0x14
    int m_upX;                       // +0x18
    int m_upY;                       // +0x1c
    int m_upZ;                       // +0x20
    int m_sideX;                       // +0x24
    int m_sideY;                       // +0x28
    int m_sideZ;                       // +0x2c
    BStoredPosition *m_next;                // +0x30

    // The twelve words are four vectors (the place passed, the way it
    // faced, its up and its side; pointAlong reads them).
    Vector3 &position() { return *reinterpret_cast<Vector3 *>(&m_positionX); }
    Vector3 &forward() { return *reinterpret_cast<Vector3 *>(&m_forwardX); }
    Vector3 &up() { return *reinterpret_cast<Vector3 *>(&m_upX); }
    Vector3 &side() { return *reinterpret_cast<Vector3 *>(&m_sideX); }
    BStoredPosition *m_previous;            // +0x34
};

class BUnitGroup;

// The list at the group's +0x130 (0x44 bytes; class not known): a count,
// the head entry, and two words (0x7d7350).
class BStoredPositionList {
public:
    BStoredPositionList();                      // 0x7d7350
    ~BStoredPositionList() noexcept(false);     // 0x7d7880 (a jump to 0x7e4350, which empties it)
    // 0x7e4350: every entry deleted, the count 0.
    void clear();
    // 0x7e6a20: the places passed in a saved game: their count, each
    // one's place and ways (12 bytes each), its length and the length
    // wanted.
    Result save(Stream *stream);
    // 0x7df030: emptied, then what save writes read back.
    Result load(Stream *stream);
    // 0x7dd480: the point a distance along the places passed (along the
    // ground, from the first), and the means of the ways faced and of the
    // sides there with the entry before (made of length 1); 0 (all zero)
    // for fewer than two entries or a distance past the last.
    int pointAlong(BUnitGroup *unused, float distance, Vector3 *position, Vector3 *forward, Vector3 *side);
    // 0x7d7cc0: a place passed (flat: its height 0) and the ways it faced
    // put first, the length along them grown by the way from the one
    // before; then, while longer than the length wanted, the oldest ones
    // dropped (one entry kept at least). 0 when no entry could be made.
    int addPoint(BUnitGroup *unused, Vector3 *position, Vector3 *forward, Vector3 *up, Vector3 *side);

    int m_count;                        // +0x0
    BStoredPosition m_head;                 // +0x4
    float m_length;                     // +0x3c
    float m_desiredLength;              // +0x40, the group's units times its spacing (updateUnitStatistics)
};

class BUnitGroup;

// A place of a formation (0x48 bytes; the Definitive Edition's
// TYPE_1034085d0, its member names): the unit that takes it and where.
struct BFormationSlot {
    // As BFormation::resize makes them (inline): no unit, no category.
    BFormationSlot()
        : m_unitId(-1), m_time(0), m_state(0), m_depth(0), m_positionFilled(0), m_desiredCategory(-1),
          m_desiredSubCategory(-1), m_active(0), m_placed(0)
    {
    }

    int m_unitId;                       // +0x0
    Vector3 m_offset;                   // +0x4, from the group's place, in its frame
    Vector3 m_desiredTransformPosition; // +0x10
    Vector3 m_transformPosition;        // +0x1c
    int m_time;                         // +0x28, the world's time when placed
    int m_state;                        // +0x2c
    int m_depth;                        // +0x30
    int m_positionFilled;               // +0x34
    int m_desiredCategory;              // +0x38, formationCategory, -1
    int m_desiredSubCategory;           // +0x3c, -1
    int m_active;                       // +0x40
    int m_placed;                       // +0x44, 1 once transform placed it (not copied by resize)
};

// A line of a formation (0x14 bytes; the Definitive Edition's
// TYPE_103405f40, its member names): the indices of the places in it.
struct BFormationLine {
    BFormationLine();                   // 0x7d72f0
    // 0x7d7870 (a jump to 0x7e52b0, clear).
    ~BFormationLine() { clear(); }
    // 0x7e67a0: its width, depth, indices (width of them), attack range
    // and distance back, for a saved game.
    Result save(Stream *stream);
    // 0x7ded60: what save writes, read back (room made for the width).
    Result load(Stream *stream);
    // 0x7d8470: room for a width of places (all -1), at a depth; 0 for no
    // width, a depth below 0 or no memory.
    int setSize(int width, int depth);
    // 0x7e52b0: the indices deleted, the width, depth and range 0.
    void clear();
    // 0x7dd900: the index of the place at a position, -1 out of range.
    int getIndex(int position);
    // 0x7e8db0: the index of the place at a position set; 0 out of range.
    int setIndex(int position, int index);

    int m_width;                        // +0x0
    int m_depth;                        // +0x4
    int *m_indices;                     // +0x8
    float m_attackRange;                // +0xc
    float m_distanceBack;               // +0x10, behind the group's place (0: by depth)
};

// The places the units of a group take (the group's +0xf0, and +0xec the
// one before; 0x3c bytes; no virtual table, so no RTTI: the Definitive
// Edition's name, BFormation). Its type is the group's formation (0 to 8:
// 0 its units where they stand, 1 a line, 2 a column, 3 a box, 7
// staggered, 8 flanked).
class BFormation {
public:
    BFormation();                       // 0x7d7280
    // 0x7d77c0: the places and the lines deleted (noexcept: the
    // executable's has the frame that calls terminate).
    ~BFormation();
    // 0x7e5bc0: what a saved game keeps of it: its type, its places'
    // count and each place field by field, +0x10 to +0x1c, the lines'
    // room and each line of the room (not of the count), the transform's
    // kind, the lines' count and the last way faced.
    Result save(Stream *stream);
    // 0x7ddd90: what save writes, read back by the version read.
    Result load(Stream *stream);

    // 0x7dbdb0 (the Definitive Edition's createColumnLine): a line
    // (columnRatio other than -1: type 1) or a column (2; 7 staggered, 8
    // flanked) of the group's units by formation category (0 to 3): each
    // category's units cut into lines (as square as allowed), the others'
    // lines as long as the longest's; the places laid out line by line
    // behind one another (each line's units side by side about the middle,
    // the masters taken in turn), then put about the group (transform,
    // mode 1 when a column follows a line) and, unless the group turned
    // about, given their units (assignUnitsFromLine with the formation
    // before, else assignUnits). 0 for no group, no units or no room.
    int createColumnLine(BUnitGroup *group, int columnRatio, int lineRatio, BFormation *previous, int staggered,
                         int flanked);
    // 0x7e92c0: each place with a unit given a state (+0x2c).
    void setSlotStates(int state);
    // 0x7e5480: room for that many lines (more than now), new ones (the old
    // deleted, not copied); 0 when not made.
    int resizeLines(int room);
    // 0x7dcc40 (the Definitive Edition's createBox): type 3, lines of 1, 2,
    // 3... places (the last holding what is left) behind one another, the
    // categories' units (0 to 3) in turn; put about the group (transform)
    // and, unless it turned about, given their units (assignUnits). The
    // formation before is not read. 0 for no group, no units or no room.
    int createBox(BUnitGroup *group, BFormation *previous);
    // 0x7db9e0: type 4, the categories' units (3 down to 0) laid out round
    // boxes about the group's place, each about the last one's (spaced by
    // the group's spacing; placeOnPerimeter), moved behind its place, cut
    // into lines by x (createLines), put about the group (transform kind
    // 1) and, unless it turned about, given their units (assignUnits). 0
    // for no group or no units.
    int createPerimeter(BUnitGroup *group);
    // 0x7dcaa0 (the Definitive Edition's "CreateLines"): the lines made
    // again from the places, one for each x (to 1e-7; seventy at most of
    // seventy). The group is not read. 0 when there is no room.
    int createLines(BUnitGroup *group);
    // 0x7e3b00 (the Definitive Edition's "PBP"): count points (x and z;
    // room for `room`) laid out round the box from low to high (grown
    // about its middle when the units, spacing apart, do not fit): up to
    // eight in fixed places, more a step apart round it. Reads neither the
    // formation nor the group. 0 for no points, none or more than the room.
    int placeOnPerimeter(BUnitGroup *group, int count, Vector3 *points, int room, Vector3 *low, Vector3 *high,
                         float spacing);
    // 0x7dd020: type 5, each unit's place where it stands (as
    // createFromUnits, transform kind 1), then all moved back behind the
    // group's place (moveBehind 0.5) and offsets cut to 5. 0 for no group,
    // no units or no room.
    int createFromUnitsBehind(BUnitGroup *group);
    // 0x7e4060: every place's offset moved back along x by the largest x
    // (0 at least) and a margin.
    void moveBehind(float margin);
    // 0x7dc890: type 0, each unit's place where it stands (transform kind
    // 3), offsets cut to 5; the group's bit 8 of +0xfc cleared when in
    // formation. 0 for no group, no units or no room.
    int createFromUnits(BUnitGroup *group);
    // 0x7dd940: the index of the place a unit (its id) takes, -1 for none.
    int findUnit(int unitId);
    // 0x7e5590: room for that many places (more than now), the old ones
    // copied; 0 when not made.
    int resize(int room);
    // 0x7e8c10: every place's offset no longer than a length.
    void clampOffsets(float length);
    // 0x7e9670 ("FormationTransform"): the places put about the group:
    // turned to its way (from +0x30, the way it last faced), line by line
    // (transform kind 0) or each at once (1 to 3). When the group turned
    // about (more than a quarter turn, unless its +0x174 is 2 or more), the
    // units given their places again (mode 1: assignUnitsFromLine with
    // the formation before; else assignUnits) and *turned set. 0 for no group.
    int transform(BUnitGroup *group, int *turned, int mode);
    // 0x7e9ae0: a place (by index) not placed yet put at a point, its
    // offset turned by the matrix (not for transform kinds 2 and 3), kept
    // on the map; its time the world's. 1 when placed.
    int placeSlot(BUnitGroup *group, const struct BMatrix *rotation, const Vector3 *origin, int index,
                   const Vector3 *forward, const Vector3 *side, int kind);
    // 0x7ebf00: every place without a unit and not filled.
    void clearSlots();
    // 0x7d85f0 (the Definitive Edition's "Assigning units from a column to
    // a line"): for a formation other than a line (1) or type 4 after a
    // line, each line's places given their nearest units from its middle
    // outwards, one side then the other; assignUnits when the places put
    // are not whole lines.
    void assignUnitsFromLine(BUnitGroup *group, BFormation *previous);
    // 0x7d87c0: each place put and active given the unit nearest it (of its
    // category and master) not taken yet, in the order of the places: the
    // places tried twice (the second time with the first pass's first unit
    // kept back), and the way with the shorter total distance (flat), and
    // no fewer units, taken.
    void assignUnits(BUnitGroup *group);
    // 0x7e9fd0: each line's range (+0xc) the least of its units' (slot
    // 75; FLT_MAX for none).
    void updateLineRanges();
    // 0x7e48a0: the formation's debug lines for a group (with the debug
    // drawing on; 3 draws the outline).
    void drawDebug(BUnitGroup *group);
    // 0x7e4d90: the outline of the formation's lines, for the debug drawing.
    void drawOutline(BUnitGroup *group);
    // 0x7dc6c0: the formation 6 made from the places about a target (a
    // group's +0x340): each place's unit, offset and place (desired and
    // transformed) taken by the place of the same index (put, filled and
    // active, the world's time, the place's last word as its depth, the
    // unit's category for no target), then put about the group
    // (transform). The formation before is not read. 0 for no group, no
    // units, no places or no room.
    int createFromPlaces(BUnitGroup *group, BAttackPlan *places, BFormation *previous);
    // 0x7dd230: when the group's attack (9) in formation 6 lost units, each
    // active place whose unit is none, gone or dead (hit points below 1)
    // given the group's nearest unit of its category not given one already
    // in this pass (closestUnitForSlot), the place that unit held emptied;
    // none for it: the place emptied. Nothing for no group.
    void refillSlots(BUnitGroup *group);

    int m_type;                         // +0x0
    int m_slotCount;                    // +0x4
    int m_slotRoom;                     // +0x8
    BFormationSlot *m_slots;            // +0xc
    int m_placedCount;                  // +0x10, the places transform put
    int m_width;                       // +0x14
    int m_depth;                       // +0x18
    int m_reversed;                     // +0x1c, facing back along x
    int m_lineRoom;                     // +0x20
    int m_lineCount;                    // +0x24
    BFormationLine *m_lines;            // +0x28
    int m_transformKind;                // +0x2c, 0 to 3 (transform)
    Vector3 m_lastForward;              // +0x30, (1, 0, 0)
};

// The units of a group that share a formation category (formationCategory,
// below): an entry of the group's BUnitTypeStatisticManager (0x1b8 bytes;
// class not known, the Definitive Edition's member names): the next and the
// previous entries, the category (-1), the units' ids, and the masters
// among them with the number of units of each (countTypes).
class BUnitTypeStatistic {
public:
    BUnitTypeStatistic();                      // 0x7d7700
    ~BUnitTypeStatistic() noexcept(false);     // 0x7d7bc0

    // 0x7d8230: a unit (its id) added, its spacing (twice unitSpacing)
    // kept when the largest; room made first (10, then twice as much: both
    // when there was none); 0 for no object or no room.
    int addUnit(int unitId);
    // 0x7db8f0: the masters among the units (by id; at most fifty, a
    // fifty-first written past the table as the executable does) and the
    // number of units of each, worked out in two tables of the file and
    // copied into the entry's.
    void countTypes();
    // 0x7dda60: the index of a unit (its id), -1 for none.
    int unitIndex(int unitId);
    // 0x7e47b0: a unit (its id) taken out (the group is not read); 0 when it
    // is not there.
    int removeUnit(BUnitGroup *group, int unitId);
    // 0x7e53e0: room for that many units (more than now), the new places
    // up to the old room set to -1; 0 when not made.
    int resize(int room);
    // 0x7d8560: whether one of its units is within a range of an object
    // (its edges' distance less a margin; or within the object's own range,
    // slot 75); 0 without units or object.
    int inRangeOf(RGE_Static_Object *target, float range, float margin);
    // 0x7d9a30: the largest range of its units (slot 75) and twice the
    // largest spacing among them, when it has units.
    void updateRanges();
    // 0x7e84c0: its category, units (their count and ids), +0x18 to
    // +0x24 and the two tables of 50, for a saved game.
    Result save(Stream *stream);
    // 0x7e1050: what save writes, read back by the version read.
    Result load(Stream *stream);

    BUnitTypeStatistic *m_next;                // +0x0
    BUnitTypeStatistic *m_previous;            // +0x4
    int m_category;                     // +0x8, -1
    int m_unitCount;                    // +0xc
    int m_unitRoom;                     // +0x10
    int *m_units;                       // +0x14
    int m_used;                         // +0x18
    float m_attackRange;                // +0x1c
    float m_desiredSpacing;             // +0x20
    int m_typeCount;                    // +0x24
    int m_types[50];                    // +0x28, master ids
    int m_typeCounts[50];               // +0xf0
};

// The units of a group by formation category, the list at the group's
// +0x174 (0x1bc bytes): a count and the head entry. The class name is from
// the text of its load ("BUnitTypeStatisticManager Invalid version").
class BUnitTypeStatisticManager {
public:
    BUnitTypeStatisticManager();        // 0x7d7760
    ~BUnitTypeStatisticManager() noexcept(false); // 0x7d7c00

    // 0x7d82d0: a unit (its id) added to the entry of its category for a
    // target (an object's id), the entry made (at the end) when there is
    // none; 0 for no object, no category or no entry.
    int addUnit(int unitId, int targetId);
    // 0x7dda90: the entry of a category, NULL for none.
    BUnitTypeStatistic *find(int category);
    // 0x7e4810: a unit (its id) taken out of the entry of its category (of
    // the first entry that has it when the object is gone); 0 when it was
    // in none.
    int removeUnit(BUnitGroup *group, int unitId);
    // 0x7ddb10: the entry with the largest range (the first of them), the
    // entries used (+0x18 at 1) left out unless asked; NULL for none.
    BUnitTypeStatistic *largestRange(int includeUsed);
    // 0x7d9af0: each entry's updateRanges.
    void updateRanges();
    // 0x7ddac0: the entry of a unit's (by its number) formation category,
    // NULL for none.
    BUnitTypeStatistic *findUnitEntry(int unitId);
    // 0x7ea990: the entries left with no units unlinked and deleted.
    void removeEmpty();
    // 0x7e89d0: the count of entries and each entry's save.
    Result save(Stream *stream);
    // 0x7e1490: the entries saved, each made, added at the end and loaded
    // (a failure for a save before 9.88).
    Result load(Stream *stream);

    int m_count;                        // +0x0
    BUnitTypeStatistic m_head;                 // +0x4
};

// Where one unit of a group goes on its own (0x30 bytes; class not known,
// the Definitive Edition's member names): the group's +0xdc holds one for
// each unit.
struct BGroupSpecificMove {
    BGroupSpecificMove();                      // 0x7d73e0
    // Inline, defined in group.cpp (0x7e52e0, the copy the compiler kept
    // out of line; inlined elsewhere): as the constructor leaves it.
    inline void reset();
    // Where the unit stood when last looked at, as a vector.
    Vector3 &lastPosition() { return *reinterpret_cast<Vector3 *>(&m_lastX); }
    Vector3 &goal() { return *reinterpret_cast<Vector3 *>(&m_goalX); }

    int m_active;                       // +0x0
    int m_pathId;                       // +0x4
    int m_reason;                       // +0x8
    float m_goalX;                      // +0xc
    float m_goalY;                      // +0x10
    float m_goalZ;                      // +0x14
    float m_timer;                      // +0x18
    int m_failures;                     // +0x1c
    float m_distance;                   // +0x20
    float m_lastX;                      // +0x24
    float m_lastY;                      // +0x28
    float m_lastZ;                      // +0x2c
};

// 0x7db790: the formation category of a unit (0 to 3, -1 for none) given
// its target (NULL for none): heroes 3; the transport ships of a human
// player (class 13, masters 0x23, 0x1a6 and 0x224) aimed at a building 0;
// some masters by id, the others by class.
int formationCategory(RGE_Static_Object *unit, RGE_Static_Object *target);
// 0x7d8f60 (the game screen's formation buttons): the formation most of the
// objects' unit AIs hold (+0x198, 0 to 8) as chooseFormation picks it: the
// most common of 0 to 7, 8 when more hold 8; 2 (a line) for 0, 1 and 2, for
// no objects or none.
int mostCommonFormation(RGE_Static_Object **objects, int count);
// 0x7e1730: the room a unit takes in a formation (its master's radius,
// larger for some classes and masters; 0.5 for no object).
float unitSpacing(RGE_Static_Object *unit);

// An order a group queues for a later time (0x24 bytes; the class is not
// known): the order (0x2712, a turn of the formation), a target (-1 for
// none), a value (the turn's angle), a place, the world's time it is due
// at, and the links of the group's ring of them (the head is the group's
// +0x370: its links point at itself when the ring is empty).
struct BGroupQueuedOrder {
    // Inline (group.cpp, 0x7d7310: the copy the compiler kept out of line,
    // for the group's load).
    inline BGroupQueuedOrder();

    int m_order;                        // +0x0
    int m_target;                       // +0x4
    float m_value;                      // +0x8
    float m_position[3];                // +0xc
    unsigned long m_time;               // +0x18
    BGroupQueuedOrder *m_next;          // +0x1c
    BGroupQueuedOrder *m_previous;      // +0x20
};

// A place about the object a group attacks (0x28 bytes; class not known):
// the unit sent there (-1 for none yet), the object, a word, the place,
// the way from the object's place to it, and a last word.
struct BAttackPlace {
    BAttackPlace() : m_unitId(-1), m_targetId(-1), unk_0x8(-1), unk_0x24(0) {}

    int m_unitId;                      // +0x0, -1
    int m_targetId;                     // +0x4, -1
    int unk_0x8;                        // +0x8, -1
    Vector3 m_position;                 // +0xc
    Vector3 m_offset;                   // +0x18
    int unk_0x24;                       // +0x24
};

// The places about the object a group attacks (the group's +0x340; class
// not known, the Definitive Edition's "mCurrentAttackPlan", whose code is
// context.cpp's): +0x8 holds +0x0 of them in room for +0x4. Its
// constructor is the linker's one copy of identical code (0x543fc0,
// Vector3's: three zeros).
class BAttackPlan {
public:
    BAttackPlan();
    ~BAttackPlan();                     // 0x7d49b0, the places freed
    // 0x7d49f0: a place added (room made first: 5, then twice as much);
    // 0 when no room could be made.
    int add(int unitId, int targetId, int unk8, int unk24, const Vector3 *position, const Vector3 *offset);
    // The linker's one copy of identical code (0x452310): no places.
    void clear();
    // 0x7d4ef0: whether an object (its id) is a place's unit or object.
    int hasObject(int id);
    // The places are not saved: the linker's one copy of identical code
    // at 0x754770 (a success of one argument; WorldPlayerBase's slot 19).
    Result save(Stream *stream);
    // Nothing is read: the same copy as the save's.
    Result load(Stream *stream);
    // 0x7d6fd0: room for that many places (more than now; each new one as
    // the constructor leaves it), the old ones copied; 0 when not made.
    int resize(int room);

    int m_count;                        // +0x0
    int m_room;                         // +0x4
    BAttackPlace *m_places;         // +0x8
};

// The group's target (BUnitGroup's m_target, +0x34c to +0x367): the object
// the group attacks (attackObject): its number (-1 for none), 1 while set
// (-1 else), its place, the range the group keeps (its least unit range, 0
// in formation) and its radius. The executable keeps it as a member object
// of its own: its three functions are called with `lea ecx, [group + 0x34c]`
// (load 0x7e0977, save 0x7e7f63, clear 0x7ebee1); the group's constructor
// (0x7d7440) and its other functions store the fields in place.
struct BGroupTarget {
    BGroupTarget() : m_id(-1), m_set(-1), m_position(0.0f, 0.0f, 0.0f), m_range(0), m_radius(0) {}
    int m_id;                           // +0x0, -1
    int m_set;                          // +0x4, -1
    Vector3 m_position;                 // +0x8
    float m_range; float m_radius;      // +0x14, +0x18

    // 0x7e5340: no target (-1, -1, the rest 0); called once, by
    // updateMoveCommand (the group's other functions store the fields in place).
    void clear();
    // 0x7e6ec0: the fields in order, for a saved game.
    Result save(Stream *stream);
    // 0x7df610: the fields read back (the range and radius from 9.94).
    Result load(Stream *stream);
};

class BUnitGroup : public BMotion {
public:
    BUnitGroup();                                                       // 0x7d7440
    ~BUnitGroup() noexcept(false) override;                             // slot 0, 0x7d7890 (0x7d7c90)
    // Slot 33 (0x7ebc50): with flag 0 its place and ways added to the
    // places passed (+0x130's addPoint); BMotion's slot 33; bit 1 of +0xfc
    // set when that cleared flag 1.
    void finishStep() override;
    Result save(Stream *stream) override;                               // slot 38, 0x7e7140
    Result load(Stream *stream) override;                               // slot 39, 0x7df8c0
    // 0x7e2dc0: the load of a group saved before 9.73 (what it kept then).
    Result oldLoad(Stream *stream);
    // Slot 40 (0x7ea0b0), the group's update: whether the group is still
    // wanted (0: the world's slot 10 takes it out of the list and deletes
    // it; else its slot 33 runs). With units and a leader: the empty
    // categories dropped, the motion's step (BMotion's slot 32, kind 0 in
    // formation with flag 8), the formation turned about (or the places
    // passed forgotten) when the group was told to move (bit 8 of +0xfc),
    // its units worked out again; the command's update (1: updateMoveCommand, 9:
    // updateAttackOutOfFormation or in formation updateAttackInFormation, others updateOtherCommand; 1
    // from those ends it with 0), the formation built again when units
    // went; each unit with a place sent there (moveUnitToSlot), each unit's
    // own move followed; the queued orders, the idle timer. 1 while it
    // has units.
    virtual int update();

    // 0x7e4650: a unit (its id) taken out of the group: the object told
    // (its slot 155) and its group number cleared when it is this group's,
    // the units and their moves behind it moved up, the last place
    // cleared, and the unit out of its category's entry; bit 1 of +0xfc
    // set. 0 when it was not in the group.
    int removeUnit(int unitId);
    // 0x7da800: in formation, the formation turned about: the target
    // cleared, the transports regrouped, the waits reset and the good
    // order's follow-up (FUN_007e94a0); a group of more than one category
    // queues four turns of pi / 4 a second apart, the others turn by pi at
    // once (bit 1 of +0xfc, the places' states 0 and the formation's +0x1c
    // flipped). 1; 0 out of formation.
    int turnAbout();
    // 0x7e4130: an order queued (at the ring's end) for a time: an order,
    // a target, a value, a place. 0 when it could not be made.
    int queueOrder(int order, int target, float value, const Vector3 &position, unsigned long time);
    // 0x7db640: stops (the command and target cleared, the transport
    // ships regrouped, the waits reset; out of formation each unit's move
    // reset and every unit let go of); 1.
    int stopUnits();
    // 0x7db680: in formation, the formation turned about its up by an
    // angle (radians; the target cleared, the moves reset, the places
    // passed forgotten, every place's state 0); 0 out of formation.
    int rotateFormation(float angle);
    // 0x7e16f0: the group put in a formation (0 to 8; their unit AIs'
    // +0x198): the formation built (buildFormation) and the stance worked out
    // again; 1 and 2 take it out of formation (clearFormation).
    void setFormation(int formation);
    // 0x7e9240: the group's stance (+0xcc) set and, in formation, told to
    // each unit's unit AI (its slot 50).
    void setStance(int stance);
    // 0x7eb740: the group's formation (+0xf0, made when there is none)
    // built for a formation (-1: the one it has (+0xf8), or one chosen: in
    // formation the formation's own (6 as 2); else 1 (a line) when the way
    // left is longer than its player's column distances allow, 2 (a column)
    // when shorter, or with bit 2 of +0xfc; 0 for a group that works it out
    // on its own). A new formation (the old kept at +0xec) when the type
    // changes or one is asked for; made again for its units when the type
    // or their number changed, then put about the group (transform).
    void buildFormation(int formation);
    // 0x7d9db0: the group's stance (+0xcc) the most common of its units'
    // (their unit AIs' +0x171, 0 to 3; the first on a tie), and every
    // unit AI's +0x198 set to a formation (the first argument is not read).
    void updateStance(int unused, int formation);
    // 0x7d7f50: a unit (its id) added for a target (an object's id, -1
    // for none), with what happens logged to the channel "Main" when
    // asked: the unit taken out of the group it was in, its group number
    // set, its move reset, the unit put in its category's entry, and the
    // group's spacing kept when the largest; bit 1 of +0xfc set. 1 when
    // added or already in the group, 0 for no object, no category, no room
    // (70 units at most) or no memory.
    int addUnit(int unitId, int targetId, bool log);
    // 0x7d9380: what the group knows of its units worked out again: the
    // units gone, dead (below 1 hit point), of another player or (unless
    // `all` is 1, for a human's group out of formation) more than 20 from
    // their place of the formation taken out (and stopped); for the others
    // the objects about them listed (+0x3b8), their mean place, radii,
    // spacing, ranges and the slowest speed (the group's top speed, less a
    // sixth with bit 9 of +0xfc), each unit's waiting time (+0x3a0, none
    // while its action is 600); +0x368 for a group with ranges, the
    // categories' ranges, an attack order (9) on an object asked again when
    // +0x368 went, and the formation chosen again with its flag 1.
    void updateUnitStatistics(char all);                                        // 0x7d9380
    // 0x7e8f60: the group placed at its unit nearest its mean place (the
    // height left out; at the mean place without one), its stored places
    // cleared, facing its units' mean heading (faceMeanHeading); bit 10 of
    // +0xfc set.
    void setInitialPosition();
    // 0x7e8da0: its number (+0xc4) set (the world's newUnitGroup, 0x72c600).
    void setNumber(int number);
    // 0x7e8de0: facing the mean of its units' headings (their slot 183),
    // made a unit vector, with y up, as its start too.
    void faceMeanHeading();
    // 0x7da540: the group sent to work on a target (an object and a place):
    // the kind of action of the first unit alive with a task for it (and
    // the task's range); a group of units of the classes 4, 0x3a, 0x15 and
    // 0x3d only works it out on its own (sendUnits, 1 for no task);
    // else moved there for none (moveToPlace), an attack order for 7, 9,
    // 0x68 and 0x7d (1 moves there first), the order for the others of
    // 3, 5, 0xc, 0x65, 0x69, 0x6a, 0x6e, 0x6f, 0x84 and 0x88; on 1,
    // resetUnitMoves. What that gave (0 for another kind).
    int workOnTarget(RGE_Static_Object *target, float x, float y);
    // 0x7d8400: whether every unit (that is there) is of the classes 4,
    // 0x3a, 0x15 or 0x3d.
    int FUN_007d8400();
    // 0x7daee0: the group's units sent each on its own at a target (an
    // object or a place, within a range): the target kept (its number,
    // place, the range and 2, its radius; or the place and the range), the
    // way found from its leader (findLeader; none: bit 6 of +0xfc and 0) by
    // the leader's map of regions or else the grid, each unit given a copy
    // of it (from its second point for the others; a way of one point
    // deleted instead) and sent (its slot 41 with 1); the order the
    // group's command, bit 6 of +0xfc set; 1.
    int sendUnits(int order, RGE_Static_Object *target, float x, float y, float range);
    // 0x7dd350: the leader (BMotion's +0xb8) the unit nearest the group's
    // place, NULL for none.
    void findLeader();
    // 0x7e9140: a unit's (its id) own move (+0xdc) set: a path's number,
    // a reason, a goal, a timer and a distance, and where it stands now;
    // for the reason -1 the move reset instead. 0 for a unit not of the
    // group or gone, else 1.
    int setUnitMove(int unitId, int pathId, int reason, Vector3 goal, float timer, float distance);
    // 0x7e3980: each unit of the formation (+0xf0) that has a place given
    // a short path to it (the world's new path, findShortPath from where
    // it stands for its radius and restriction, the group's units
    // ignored): kept, followed (slot 153) and its move set (reason 1) when
    // found with two points or more, else deleted.
    void sendUnitsToSlots();
    // 0x7e94a0: what follows a good order: each unit told (its slots 45
    // and 155) and its move (+0xdc) reset.
    void resetUnitMoves();
    // 0x7e8cd0: the numbers of the groups it may merge with (+0xe4, the
    // other groups of the same command) made a copy of these; 0 (and none
    // kept) when there is no memory.
    int setMergeGroups(int *groups, int count);
    // 0x7d90a0: its formation chosen from its units' (their unit AIs'
    // +0x198, 0 to 8): the most common of 0 to 7, 8 when the 8s are as many
    // or more (setFormation); for 0, 1 or 2, clearFormation and every unit
    // AI's +0x198 cleared.
    void chooseFormation();
    // 0x7e9c20: out of formation (+0xf4 and +0xf8 cleared), the formation
    // built again for none and the stance worked out again.
    void clearFormation();
    // 0x7ddd10: whether a unit (its id) is idle: its action in state 0 to
    // 3, 13 or 14 and its unit AI (if any) carrying out no action.
    int isUnitIdle(int unitId);
    // 0x7e43d0: every unit let go of (those still of this group stopped
    // when moving and idle), each taken out of its category's entry; bits
    // 1 and 5 of +0xfc set.
    void removeAllUnits();
    // 0x7e9610: the command and the target cleared (slot 31 first).
    void clearCommand();
    // 0x7e4390: the queued orders deleted (the head's links left as they
    // are), their count 0.
    void clearQueuedOrders();
    // 0x7db770: whether a unit (its id) is in the group.
    int hasUnit(int unitId);
    // 0x7da360 (the Definitive Edition's "ClosestUnit"): the id of the unit
    // nearest a point of a formation category and master (-1 for any; the
    // category as the group's target makes it), not among the ids taken
    // (NULL for none); -1 for none.
    int closestUnit(const Vector3 *position, int category, int subCategory, int *taken, int takenCount);
    // 0x7da180: the id of the unit nearest a point of a formation category
    // (-1 for any; the category without a target), not among the ids taken
    // (NULL for none) and not holding a place of the formation (NULL for
    // none) at that depth or less; -1 for none.
    int closestUnitForSlot(const Vector3 *position, int category, int *taken, int takenCount, BFormation *formation,
                           int depth);
    // 0x7dda20: the index of a unit (its id), -1 for none.
    int unitIndex(int unitId);
    // 0x7e4600: a group's number taken out of +0xe4 (made -1); whether it
    // was there.
    int removeMergeGroup(int number);
    // 0x7e5790: room for that many units (more than now) in the ids (-1),
    // the moves and the times at +0x3a0 (FLT_MAX), the old ones copied;
    // 0 when not made.
    int resize(int room);
    // 0x7daa30: a waypoint (x, its height, y) added to the group's way
    // (its target cleared, the transport ships regrouped, the waits reset);
    // 0 when no room could be made.
    int addWaypoint(float x, float y);
    // 0x7e5a70: room for that many waypoints (more than now), the old ones
    // copied; 0 when not made.
    int resizeWaypoints(int room);
    // 0x7dab30: the group sent to attack an object (its head building for
    // an annex) at a place; 1 when it moves there (the command 9).
    int attackObject(RGE_Static_Object *target, float x, float y);
    // 0x7d9b10: the units sent first at an attacked object (+0x3a8).
    void chooseFirstUnits(RGE_Static_Object *target);
    // 0x7e4250: the transport ships taken out and added again for a
    // target (an object's number, -1 for none).
    void regroupTransports(int targetId);
    // 0x7e4520: the units within their range of a target taken out and
    // sent at it alone.
    void releaseUnitsInRange(RGE_Static_Object *target);
    // 0x7e53b0: the units' waiting times (+0x3a0) back to FLT_MAX.
    void resetWaitTimes();
    // 0x7e5ba0 (does not read the group): an annex's head building, else
    // the target.
    RGE_Static_Object *headOf(RGE_Static_Object *target);
    // 0x7dad40: an order for the whole group at a target (NULL for none)
    // or a place: the target forgotten, the transport ships regrouped and
    // the waits reset, the group moved there (moveToPlace, the target
    // forgotten again); on 0 nothing more (0). Else the target kept (an
    // object: its number, its place, the range and 2, its radius; none:
    // the place and the range) and the order the group's command; 1.
    int giveGroupOrder(int order, RGE_Static_Object *target, float x, float y, float range);
    // 0x7db2a0: the group sent to a place (for a target, NULL for none,
    // within a range): the target forgotten first when asked; a group that
    // works it out on its own does (sendUnits, kind 1); else, when it
    // can move, a path of the world made through its place, its waypoints
    // (then cleared) and the place (at its height), flagged (bit 0 with
    // `flagged`, then bit 5 as asked and bit 1 for a place 5 or more away;
    // else bit 1 alone), followed (the command 1), the units' notifications
    // forgotten and the formation built: in formation the one it has
    // (unless flag 1 of +0xac is set), else one for a short way (2: within
    // its player's least column distance) or a long one (1). 1 when it
    // moves, 0 when it cannot.
    int moveToPlace(RGE_Static_Object *target, float x, float y, float range, int flagged, int forgetTarget,
                     int flag20);
    // 0x7ddc20: whether the group lets a unit of it act on its own (the
    // unit AI's turn passes 0, canUnitGoForTarget 1): always with bit 5 of +0xfc,
    // or for a command 1 whose path has its flag (FUN_007ddcf0); else not
    // while the group moves or waits for its path, else with no command
    // (-1), for `kind` 0, for a kind other than 1, or for kind 1 under the
    // command 9.
    int canUnitsActAlone(int kind);
    // 0x7ddcf0: whether the path it follows has bit 0 of its +0x14 set.
    int FUN_007ddcf0();
    // 0x7dd9d0: why a unit of the group (by its number) waits, its move's
    // m_reason, -1 for a unit not of it; and whether the
    // unit's entry in the list at +0xf0 is at 3 (0x7ddbc0). The moving
    // object's next speed (slot 170) reads both.
    int unitMoveReason(int unitId);
    // 0x7dd970, 0x7ddb90: a unit's (its id) own move's goal (none: 0, 0, 0)
    // and whether it is on (0 for none).
    Vector3 unitMoveGoal(int unitId);
    int unitMoveActive(int unitId);
    int isUnitInPlace(int unitId);                                       // 0x7ddbc0
    // 0x7e2c80: a unit of the group (its number) was damaged by another
    // (the unit AI's damage notification passes 0, the attacker, 0, 0): in
    // formation (+0xf4), for 0 and while the group lets its units go
    // (canUnitsActAlone(0)), each idle unit that may go for the attacker
    // (canUnitGoForTarget) and reaches it within its range (slots 75, 113)
    // stops and attacks it (slot 41). The unit's number is not read.
    void onUnitDamaged(int unitId, int unk1, int attacker, int unk2, int unk3);
    // 0x7d9f40: whether a unit of the group (its number) may go for a
    // target (an object's number, -1 for none): not for a unit or a target
    // that is gone, a group that does not let it (canUnitsActAlone(1)) or with
    // +0xcc at 3; with its place in the formation, not when it (or the
    // target) is further from that place than +0xcc allows (2: 2.5, 1: 5,
    // 0: 15; beyond the unit's range for a target). 0 lets the unit AI's
    // slot 57 stop the unit.
    int canUnitGoForTarget(int unitId, int targetId);
    // 0x7dd8c0: whether a bit of the flags at +0xfc is set (a bit array
    // by words).
    int testFlag(int bit);
    // 0x7dd8a0: its formation's type, -1 for none.
    int formationType();
    // 0x7d9240: its units' ids copied to s_unitIds (their number to
    // s_unitCount), the objects the update's searches leave out.
    void copyUnitIds();
    // 0x7da0e0: the queued orders that are due (their time reached) carried
    // out (0x2712: rotateFormation by the value) and deleted.
    void runQueuedOrders();
    // 0x7db740: whether a computer plays its player (the result is not
    // used by its one caller).
    int isComputerPlayer();
    // 0x7e5380: the idle timer (+0x36c) a random number of milliseconds,
    // below 750.
    void resetIdleTimer();
    // 0x7ebf40, 0x7ddc00: a unit's (by its index) move's failures (+0x1c)
    // cleared, counted up; nothing for -1.
    void clearMoveFailures(int index);
    void countMoveFailure(int index);
    // 0x7e20b0: a unit of the group (its id and index) taken to its place
    // of the formation (slot).
    void moveUnitToSlot(int unitId, int index, BFormationSlot *slot);
    // 0x7e1860 (after a move order, out of formation): the group placed
    // (its places passed forgotten) at a unit: at its units' mean place
    // (its own without flag 1) when its formation is 8 and its leader can
    // stand there; else, of the units in the middle across its way
    // (within half its spacing), the one nearest (flat) the point a
    // distance ahead, unless none is, or it stands more than twice its
    // radius from the middle and further ahead than the nearest of all,
    // whom it takes then.
    void movePositionToFrontUsingCentroid(float distance);
    // Not reconstructed yet (the update calls them): the command's updates (1: 0x7ebe40, 9: 0x7eb280 and in formation
    // 0x7ea9e0, the others 0x7ebcc0; each told whether the formation is to
    // be built again), and 0x7e4cc0 at the update's end.
    // 0x7e1ef0 (in formation, after a move order): the group placed at
    // its unit nearest (flat) the point a distance ahead of it, its places
    // passed forgotten.
    void movePositionToFront(float distance);
    // 0x7ebe40: the move's (command 1) update: *rebuild set while it
    // moves (or out of formation with flag 1); once it stopped with its
    // path done, the command ended (-1, bit 2 cleared): out of formation
    // its units let go (bit 5) and sent to their places (FUN_007d8bb0, 1;
    // returns 1), in formation the target cleared. 0 else.
    int updateMoveCommand(int *rebuild);
    // 0x7d8bb0: each unit of a formation (with a place and there) sent:
    // one in its place (state 3) only at the target (an object's id) for
    // the command 9; the others stopped and given a short path to their
    // place (its words the ids given) to follow within the group's target,
    // then sent to the place (the command 1) or at the target (9).
    void sendUnitsToFormation(BFormation *formation, int command, int targetId, int *ids, int count);
    // 0x7ea9e0: the attack's (command 9) update in formation (1 out of
    // formation). The target gone (an object, or a group of +0x34c with
    // +0x350 at 2): the command cleared (the places' states back to 0 for
    // a group with objects listed, else the group sent to the target's
    // place), the formation built again, *rebuild cleared. Else the
    // distance to the target (an object's edges less half the spacing, a
    // group's unit nearest or its place, flat) less 2 unless +0x368, and
    // the category with the largest range: within it (bit 3 clear) the
    // group stopped (bit 3 set) when one of the category is within its
    // range or +0x368 is 0; out of it while not moving, the target attacked
    // again (more than 1 away or +0x368) or the group stopped. A target
    // object that moved more than 0.1 is attacked again where it is (when
    // seen) or the group sent to the kept place. Else *rebuild set while it
    // moves, bit 3 when its path is not pending (flag 3 clear); with bits
    // 3 and 4 the places about the target worked out (bit 4 cleared) and
    // the formation 6 made from them, the units left out stopped and the
    // others sent to their places (or, with no places, the command
    // cleared and the group sent to the target's place); with bit 3 each
    // idle unit with a unit AI that takes the target (slot 19) and is at
    // its place or within its range sent at the target object unless its
    // action is 9. 0.
    int updateAttackInFormation(int *rebuild);
    // 0x7dc5c0: the formation 6 made from places (nothing for NULL): the
    // formation before deleted, the current one kept as that and a new one
    // made (createFromPlaces; none: the one before deleted too).
    void createAttackFormation(BAttackPlan *places);
    // 0x7e9570: each unit of the formation before (+0xec) that has no place
    // in the current one stopped (slots 169 and 186).
    void stopUnitsLeftOut();
    // 0x7eb280: the attack's (command 9) update out of formation: nothing
    // in formation or without a first unit. Without a target (gone, or a
    // group of none) the command cleared and the group sent to the
    // target's place (moveToPlace, the target forgotten), *rebuild set.
    // Else each category (0 to 3) with units, a range and one of them
    // within it of the target (2 more) sent at it: placed about it
    // (placeAttackers, ranges under 7) and sent to the places (sendUnitsToPlaces)
    // or at it alone (sendUnitsAtTarget, taken out). A target followed by object
    // that moved more than 1 from its kept place is attacked again where it
    // is when seen (15, or 128 for a master that stays seen) or the group
    // sent to the kept place (0). Else *rebuild set while the group moves,
    // bit 3 of +0xfc when its path is not pending or it is within its
    // range (stopped); with bits 3 and 4 the whole group placed and sent
    // as a category is (bit 4 cleared; 1). 0 else.
    int updateAttackOutOfFormation(int *rebuild);
    // 0x7e9c50: each unit of the places (with its object) sent there: a
    // path of the world made from the unit to the place (to the object's
    // id) and followed when found (1 or 2; else deleted), the unit taken
    // out of the group and sent at the object (slot 41); one of the units
    // sent first that moves told to wait (the unit AI's retarget timer)
    // twice the seconds the way (or the distance) takes it.
    void sendUnitsToPlaces(BAttackPlan *places, int *ids, int count);
    // 0x7e9e80: units (their ids) sent at an object (its id) each alone:
    // those with a unit AI taken out of the group when asked, stopped and
    // sent at it (slot 41); one of the units sent first that moves told to
    // wait twice the seconds the distance takes it.
    void sendUnitsAtTarget(int *ids, int count, int targetId, int remove);
    // 0x7e92f0: units (their ids) in the order of their flat distance from
    // the group's place, the nearest first (a file's list, 0xafbe90, and
    // its count, 0xafbe8c; a unit gone gives -1).
    void sortByDistance(int *ids, int count);
    // 0x7ddc90: whether a unit (its id) is among the units sent first
    // (+0x3a8).
    int isFirstUnit(int unitId);
    // 0x7ebcc0: the update of the other commands: *rebuild set while it
    // moves and the target (+0x34c) is gone or further than its range;
    // else each unit told (slots 45, 155) and sent at the target (slot 41;
    // slot 198, kind 3, for 0x2713), the command ended and cleared, bit 2
    // cleared. Whether out of formation.
    int updateOtherCommand(int *rebuild);
    // 0x7e4cc0: with the debug drawing on, for the group drawn
    // (0xaad430, -1 any) with units and a formation: the formation's
    // debug lines (drawDebug) and, unless the drawing is 3, its way.
    void drawDebug();

    BUnitGroup *m_next;                 // +0xbc
    BUnitGroup *m_previous;             // +0xc0
    int m_number;                       // +0xc4, -1 for the head
    int m_owner;                       // +0xc8, -1; its player's index in the world
    int m_stance;                       // +0xcc, -1; DE's mState
    int m_unitCount;                       // +0xd0, the number of its units
    int m_unitRoom;                       // +0xd4, the room in +0xd8
    int *m_units;                      // +0xd8, its units' ids
    BGroupSpecificMove *m_specificMoves;              // +0xdc, each unit's move
    int m_differentiatorId;                       // +0xe0, -1
    // +0xe4: the numbers of the groups it may merge with (-1 for one
    // taken out, removeMergeGroup), as many as +0xe8.
    int *m_differentiatorGroups;
    int m_differentiatorGroupCount;                       // +0xe8
    BFormation *m_previousFormation;    // +0xec, the formation before, NULL for none
    BFormation *m_formation;            // +0xf0, NULL for none
    int m_isInFormation;                       // +0xf4, 1: not merged with (BaseWorld 0x739b30); only the load sets 1 so far; DE has mFormationLockedType here
    int m_chosenFormation;                       // +0xf8; DE has mHibernating here: the layouts differ
    int m_groupFlags;                       // +0xfc, 0x100
    // +0x100 to +0x12c: what updateUnitStatistics works out from the units (the
    // Definitive Edition's names).
    Vector3 m_centroid;                 // +0x100, the units' mean place
    float m_desiredHeight;              // +0x10c, never summed: 0
    float m_largestUnitRadius;          // +0x110, of unitSpacing
    float m_smallestUnitRadius;         // +0x114
    float m_desiredSpacing;             // +0x118, twice the largest unit's spacing
    float m_smallestUnitRange;          // +0x11c, of the units' slot 75
    float m_smallestRangedUnitRange;    // +0x120, the least above 0
    // +0x124: the largest; +0x128 is the least above 0 again (the Definitive
    // Edition's mLargestRangedUnitRange: this build keeps the least).
    float m_largestUnitRange;
    float m_largestRangedUnitRange;     // +0x128
    float m_totalSpacing;               // +0x12c, the units' spacings and the largest, twice
    BStoredPositionList m_storedPositions;              // +0x130
    BUnitTypeStatisticManager m_unitTypes; // +0x174
    // +0x330: the waypoints of its way (addWaypoint), +0x334 of them in
    // room for +0x338; moveToPlace puts them in the path it makes.
    Vector3 *m_waypoints;
    int m_waypointCount;                // +0x334
    int m_waypointRoom;                 // +0x338
    int m_currentCommand;                      // +0x33c, -1
    BAttackPlan m_attackPlaces;         // +0x340, the places about its target
    // +0x34c to +0x364: the object the group attacks (attackObject), a
    // member object with its own clear, save and load (BGroupTarget, above):
    // m_id +0x34c, m_set +0x350, m_position +0x354, m_range +0x360 and
    // m_radius +0x364.
    BGroupTarget m_target;              // +0x34c
    int unk_0x368;                      // +0x368, 1 when +0xf4 is 1 and a unit has a range
    // +0x36c: the idle timer (milliseconds; resetIdleTimer): counted up
    // while the group lets its units act on their own, reset past 3000.
    int m_idleTimer;
    // +0x370: the head of the ring of orders it queued (queueOrder), and
    // +0x394 their count.
    BGroupQueuedOrder m_queuedOrders;   // +0x370
    int m_queuedOrderCount;             // +0x394
    int unk_0x398;                      // +0x398, 1 when a unit's +0x3a is 1
    float m_secondsNotUnderAttack;                    // +0x39c, the time no unit's slot 66 was 1
    float *m_secondsSinceAttacking;                   // +0x3a0, a time for each unit (FLT_MAX)
    // +0x3a4: the units sent first at an attacked object (FUN_007d9b10),
    // a quarter of the group (1 to 4), their numbers at +0x3a8.
    int m_firstUnitCount;
    int m_firstUnits[4];                // +0x3a8
    // +0x3b8: what the units' AIs list around them (0x4e22f0), +0x4d0 of
    // them (70 at most).
    int m_nearbyIds[70];
    int m_nearbyCount;                  // +0x4d0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(BStoredPosition) == 0x38, "");
static_assert(sizeof(BStoredPositionList) == 0x44, "");
static_assert(sizeof(BUnitTypeStatistic) == 0x1b8, "");
static_assert(sizeof(BUnitTypeStatisticManager) == 0x1bc, "");
static_assert(sizeof(BGroupSpecificMove) == 0x30, "");
static_assert(offsetof(BUnitTypeStatistic, m_types) == 0x28, "");
static_assert(offsetof(BUnitTypeStatistic, m_typeCounts) == 0xf0, "");
static_assert(offsetof(BUnitGroup, m_next) == 0xbc, "");
static_assert(offsetof(BUnitGroup, m_storedPositions) == 0x130, "");
static_assert(offsetof(BUnitGroup, m_unitTypes) == 0x174, "");
static_assert(offsetof(BUnitGroup, m_attackPlaces) == 0x340, ""); static_assert(offsetof(BUnitGroup, m_target) == 0x34c, "");
static_assert(sizeof(BAttackPlace) == 0x28, "");
static_assert(sizeof(BAttackPlan) == 0xc, "");
static_assert(offsetof(BUnitGroup, m_queuedOrders) == 0x370, "");
static_assert(sizeof(BGroupQueuedOrder) == 0x24, "");
static_assert(offsetof(BUnitGroup, m_formation) == 0xf0, "");
static_assert(offsetof(BUnitGroup, m_totalSpacing) == 0x12c, "");
static_assert(offsetof(BUnitGroup, m_secondsSinceAttacking) == 0x3a0, "");
static_assert(offsetof(BUnitGroup, m_nearbyIds) == 0x3b8, "");
static_assert(sizeof(BFormationSlot) == 0x48, "");
static_assert(offsetof(BFormationSlot, m_transformPosition) == 0x1c, "");
static_assert(offsetof(BFormation, m_slots) == 0xc, "");
static_assert(offsetof(BFormation, m_lines) == 0x28, "");
static_assert(sizeof(BFormation) == 0x3c, "");
static_assert(sizeof(BFormationLine) == 0x14, "");
static_assert(sizeof(BUnitGroup) == 0x4d4, "");
#endif
