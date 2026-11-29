// mshortpather.h: MShortPather, a pathfinder (for short paths, by its name).
//
// Original path: not known; mshortpather.h, among the files directly under the
// source tree where the class's code lies (mshortpather.cpp), is provisional.
// The category's name, MShortPather, is not known to be either of the two
// classes whose code starts the file (ShortPathPolygon, ShortPathFinder), which keep
// their placeholder names.

#pragma once

#include <stddef.h>

class CommandLine;
class RGE_Obstruction_Manager;
struct RGE_Tile;
class UnitPath;
struct ObstructionRecord;
struct ShortPathNode;

// The file's first class (0x2c bytes; class name not known): a polygon the
// pathfinder goes round (the convex hull of the rectangles of what stands
// in the way that went into it), its corners (+0x4, +0x0 of them in room
// for +0x8) with a word each (+0xc, a mark: the path that reaches the
// corner, -1 for none), their bounds and the rectangles; a buffer all of
// them share (0xafd0c8, its size 0xafd0cc), let go of when the last of them
// (counted in 0xafd0d0) goes.
struct ShortPathPoint {
    float x;                            // +0x0
    float y;                            // +0x4
};
// A line between two places (two ShortPathPoints).
struct ShortPathSegment {
    ShortPathPoint start;               // +0x0
    ShortPathPoint end;                 // +0x8
};
// A rectangle that went into a polygon (0x14 bytes; class name not known):
// its corners and its number (an object's, or a tile's: 0xf0000000, x above
// bit 12, y below).
struct ShortPathRect {
    float left;                         // +0x0
    float top;                          // +0x4
    float right;                        // +0x8
    float bottom;                       // +0xc
    int id;                             // +0x10
};
class ShortPathPolygon {
public:
    ShortPathPolygon();                      // 0x7f6de0
    ~ShortPathPolygon();                     // 0x7f6ef0
    // 0x7f6ff0: a rectangle added to the list (grown by 16); with `unique`
    // (1) one of a number already there is not. Whether it was.
    bool addRect(const ShortPathRect *rect, char unique);
    // 0x7f71f0: how a rectangle (its corners min and max) lies to it: 0
    // apart, 1 crossing its edges (or a corner of it inside the rectangle),
    // 2 some of the rectangle's corners inside it, 3 all of them; for 2 and
    // 3 `outside` holds 1 for each corner (min, then clockwise) that is not.
    int relation(float *min, float *max, char *outside);
    // 0x7f8780: whether a place lies inside (it crosses the edges an odd
    // number of times going toward +x; a place on a left edge counts).
    bool contains(float x, float y);
    // 0x7f8810: the crossing of the line from a node to the goal with the
    // polygon's edges nearest the node (into `hit`), with its edge (the
    // corner the edge ends at, 0 for the last edge); a crossing at the node's
    // own place counts only with `anywhere` (a node not at a corner).
    // Whether there is one.
    bool findCrossing(char anywhere, ShortPathNode *node, float *goal, float *hit, int *edge);
    // 0x7f8ae0: another polygon's rectangles and corners taken in.
    bool absorb(ShortPathPolygon *other);
    // 0x7f8b30: its corners made the convex hull of its corners and the
    // points given (the points at a corner already left out), wrapped from
    // the one of the largest y (and x), and its bounds set to theirs; the
    // file's shared buffer holds them meanwhile.
    void addPoints(const ShortPathPoint *points, int count);
    // 0x7f9050: made a rectangle (its corners min and max), from max round.
    bool setRectangle(float *min, float *max);
    // 0x7fa390: every corner's mark -1.
    void resetMarks();
    // 0x7fa630: whether another polygon's bounds meet its own and a corner
    // of either lies in the other, or one of its edges (but its last)
    // crosses the other's.
    bool overlaps(ShortPathPolygon *other);
    // 0x7fafb0: the mark of a corner, -1 out of range.
    int getMark(int index);
    // 0x7fb160: a corner (x, y) put in at an index with its mark; 0 puts it
    // in last.
    void insertVertex(const ShortPathPoint *point, int index, int mark);
    // 0x7fb8e0: whether a place lies strictly inside one of its rectangles.
    char inRect(float *point);
    // 0x7fbc70: edgeToward for a direction (0 toward smaller y, 1 larger y,
    // 2 smaller x, 3 larger x; false for any other).
    bool edgeToward(float *point, int direction, float *hit, int *edge);
    // 0x7fbce0, 0x7fbe30, 0x7fbf80, 0x7fc0d0: the nearest place of its
    // edges straight from a place toward larger y, smaller x, larger x and
    // smaller y (into `hit`, the other coordinate the place's, but toward
    // smaller x, which sets x first and leaves y as it was), with the
    // edge (the corner it ends at); whether there is one. An edge along the
    // way counts by its end nearer (or the place itself).
    // TODO(decomp): an edge counts as along the way when the float bits of
    // its length across, read as a number, are below 1e-7: only at 0.
    bool edgeTowardHighY(float *point, float *hit, int *edge);
    bool edgeTowardLowX(float *point, float *hit, int *edge);
    bool edgeTowardHighX(float *point, float *hit, int *edge);
    bool edgeTowardLowY(float *point, float *hit, int *edge);
    // 0x7fc220: rectToward for a direction (as edgeToward's).
    bool rectToward(float *point, int direction, int current, float *hit, int *rect, int *face);
    // 0x7fc2b0, 0x7fc360, 0x7fc410, 0x7fc4c0: the nearest side of its
    // rectangles straight from a place toward larger y, smaller x, larger x
    // and smaller y (into `hit`), with the rectangle and the face met (0
    // its larger y, 1 its larger x, 2 its smaller y, 3 its smaller x: the
    // near side, or the far one from inside); a side at the place itself
    // counts but for the rectangle `current`. Whether there is one.
    bool rectTowardHighY(float *point, int current, float *hit, int *rect, int *face);
    bool rectTowardLowX(float *point, int current, float *hit, int *rect, int *face);
    bool rectTowardHighX(float *point, int current, float *hit, int *rect, int *face);
    bool rectTowardLowY(float *point, int current, float *hit, int *rect, int *face);
    // 0x7fc660: the count set; past the room, the room grows by 16 and the
    // corners and marks are copied to new blocks (as many as the new count:
    // past the old ones' ends).
    void setCount(int count);

    int m_count;                        // +0x0
    ShortPathPoint *m_vertices;         // +0x4, 0x20 entries made
    int m_capacity;                     // +0x8, the room of +0x4 and +0xc, 0x20
    int *m_marks;                       // +0xc
    float m_minX;                       // +0x10, the bounds of its corners
    float m_minY;                       // +0x14
    float m_maxX;                       // +0x18
    float m_maxY;                       // +0x1c
    int m_rectCount;                    // +0x20
    int m_rectCapacity;                 // +0x24, 8 when made
    ShortPathRect *m_rects;             // +0x28
};
extern ShortPathPoint *g_hullPoints;
extern int g_hullPointCapacity;
extern int g_shortPathPolygonCount;

// An array of the pathfinder (0xc bytes; class name not known): its block,
// let go of with delete[], and two counts. Its constructor and destructor
// are inline; the copies the arrays of it need are the linker's identical
// ones (0x543fc0, Vector3's constructor, and 0x443430, the destructor of a
// std::unique_ptr<char[]>).
// Its other functions are defined in the class, so that the compiler
// inlines them where it chooses: setSize's copy kept out of line is 0x7fc570
// (the pathfinder's clear expands one with a size of 0), append is expanded
// where it is used.
struct ShortPathNodeArray {
    ShortPathNodeArray() : m_data(NULL), m_count(0), m_capacity(0) {}
    ~ShortPathNodeArray()
    {
        if (m_data != NULL)
            delete[] m_data;
    }

    // The count set to `size`. With `exact` the block is made
    // anew of that size (let go of for none); without it a block too small
    // is made anew, its capacity at least 1 and doubled until it holds
    // `size`. The entries kept are copied over; false when no block could
    // be made (nothing changed then). Inline, defined in mshortpather.cpp
    // (its one user), where its address comment is (0x7fc570).
    inline bool setSize(int size, bool exact);
    // An entry put at the end, the block grown as setSize does (without
    // `exact`); when no block can be made the entry is written past the
    // count all the same.
    void append(void *entry)
    {
        int count = m_count;
        int capacity = m_capacity;
        int size = count + 1;
        if (count >= capacity) {
            if (capacity <= 0) {
                m_capacity = 1;
                capacity = 1;
            }
            if (size > capacity) {
                do
                    capacity *= 2;
                while (count >= capacity);
                m_capacity = capacity;
            }
            void **data = new void *[capacity];
            if (data == NULL)
                goto store;
            int kept = size;
            if (kept >= m_count)
                kept = m_count;
            if (m_data != NULL) {
                for (int i = 0; i < kept; i++)
                    data[i] = m_data[i];
                delete[] m_data;
            }
            m_data = data;
        }
        m_count = size;
    store:
        m_data[count] = entry;
    }

    void **m_data;                      // +0x0
    int m_count;                        // +0x4
    int m_capacity;                     // +0x8
};

// A node of the pathfinder's search (0x28 bytes; class not known; deleted
// with its size, so no destructor of its own): a place, the node it is
// reached from, its links in the open list (kept by cost and distance to
// the goal, ascending), and the polygon and corner it lies on (-1 for
// none). Each open list's head is a node of the pathfinder's itself.
struct ShortPathNode {
    float m_x;                          // +0x0
    float m_y;                          // +0x4
    ShortPathNode *m_parent;         // +0x8
    ShortPathNode *m_next;           // +0xc
    ShortPathNode *m_previous;       // +0x10
    float m_toGoal;                     // +0x14, the distance in a line to the goal
    float m_cost;                       // +0x18, the length of the way to it
    int m_polygon;                      // +0x1c
    int m_vertex;                       // +0x20
    int m_cameFrom;                       // +0x24
};

// The obstruction manager's pathfinder (0xd8 bytes; class name not known),
// made for the manager (obstructionmanager.cpp, +0x234): a search over the
// corners of the polygons round what stands in the way.
class ShortPathFinder {
public:
    // 0x7f6e60: everything cleared (init), the manager kept.
    explicit ShortPathFinder(RGE_Obstruction_Manager *manager);
    // 0x7f6f60: everything let go of (clear) and cleared again.
    ~ShortPathFinder();
    // 0x7f70c0: the polygons made and the blocks let go of, then 0x7fa560.
    void clear();
    // 0x7f9130: the tiles searched (+0xb0) forgotten, all -1
    // (WorldPlayer::notify's "reset hulled area").
    void resetBounds();
    // 0x7f7460: the short way from a place to another (or to within a range
    // of an object, by its number, -1 for none) for an object of a radius
    // on the kinds of ground given, into a path. 0 when it lies within the
    // range already, 1 found, 2 found to the target's place only, 3 none
    // nearer than the start, 4 not searched. `keepBounds` keeps the area
    // searched from the last call; `mode` 0 or 1 tries the straight way
    // first (1: only that). The player and the objects listed are passed
    // to the manager's tests.
    int findPath(float fromX, float fromY, float radius, float toX, float toY, int targetId, float range,
                 unsigned int groundKinds, UnitPath *path, char keepBounds, int player, int *others,
                 int otherCount, int mode);
    // 0x7f90e0: whether a place lies within the bounds 0x7f9660 set.
    bool inBounds(float x, float y);
    // 0x7f9160: the members cleared, +0x10 set to 0x40 and the two arrays of
    // four paths made.
    void init();
    // 0x7f9340: room for `size` of the obstructions found (the ones there
    // are kept); 0 lets them go.
    void reserveFound(int size);
    // 0x7f94a0: the objects to ignore (on only with a list and a count): the
    // objects' numbers, then for each of a half-tile radius standing at a
    // tile's centre on a tile marked with other kinds of ground than those
    // given, its tile (0xf0000000, x above bit 12, y below).
    void setIgnored(char on, int *ids, int count, unsigned int groundKinds);
    // 0x7f9660: the bounds within the map for an object of a radius.
    void setMapBounds(float radius);
    // 0x7f9720: a word put at the end of the ignored list (grown by 16).
    void addIgnored(int id);
    // 0x7f97c0: a node made (from +0x7c's when there are) for a place
    // reached from another, its distance to the goal measured: put in the
    // open list `list` by its cost and distance when `sorted`, else in the
    // closed array. Sorted, a node of the same polygon and corner (or, with
    // `byPlace`, at the same place) already there at no greater cost
    // makes none (NULL); a dearer one in the open list is closed first.
    ShortPathNode *addNode(int list, char sorted, ShortPathNode *parent, float *point, float *goal,
                              int polygon, int vertex, int extra, char byPlace);
    // 0x7f9400: room for `size` polygons (grown by 16 at least), the ones
    // there are kept.
    void reservePolygons(int size);
    // 0x7f96b0: the objects on a tile of class 6 (0x600 of its word's
    // 0x3f00) made rectangles of the polygons (addTileObjects, for no
    // player).
    void addClass6Tile(int x, int y, float radius);
    // 0x7f9b70: a rectangle (its corners min and max) put into the polygons:
    // the first it meets takes in its corners outside it, then takes in the
    // others it now overlaps (over again until none does); one it lies in
    // takes nothing; when it meets none a polygon is made of it. The index
    // of that polygon.
    int addRectangle(float *min, float *max);
    // 0x7f9d80: the objects with a height on a tile, grown by the radius,
    // made rectangles of the polygons (into the polygon of the index given,
    // for objects no larger than a tile, when there is one), but those that
    // let the player through, and, unless listed in `others`, the ignored
    // and the moving ones.
    void addTileObjects(RGE_Tile *tile, float radius, int *polygonIndex, int player, int *others,
                        int otherCount);
    // 0x7f9f10: the polygons made anew of what stands in the way within the
    // bounds searched: each row's runs of tiles the kinds of ground given do
    // not allow, or in the way (but of class 5), a rectangle grown by the
    // radius, with each tile's own and its objects' (addTile), then the
    // objects of the tiles round the bounds (addBorderObjects).
    void buildPolygons(unsigned int groundKinds, float radius, int player, int *others, int otherCount);
    // 0x7fa200: the way to a node put into a path: each node whose
    // parent's parent is in sight (nothing in the way) takes it for its
    // parent, then the nodes' places are put in front of the path's points
    // from the node back to the start.
    void makePath(UnitPath *path, ShortPathNode *node, unsigned int groundKinds, int player, int *others,
                  int otherCount);
    // 0x7fa310: the first polygon a place lies in, -1 for none.
    int polygonContaining(float *point);
    // 0x7fa390 is the polygon's resetMarks. 0x7fa3b0, 0x7fa3f0: the four
    // paths to the goal's polygon, from the start's, emptied.
    void clearToPaths();
    void clearFromPaths();
    // 0x7fa430: an open list's nodes moved to its closed array, and every
    // node of the array set to no polygon and corner.
    void closeAll(int list);
    // 0x7fa560: both lists' nodes and arrays moved to +0x7c (0x7fa750), all
    // its nodes deleted and its count set to 0.
    void deleteAllNodes();
    // 0x7fa750: the nodes of a list (0 or 1) appended to +0x7c and the list
    // emptied, then the entries of its array (+0x64) appended and the array's
    // count set to 0.
    void recycleNodes(int list);
    // 0x7fa8a0: the bounds searched grown by two tiles each way (clamped
    // to the map), the tiles of the ring added put into the polygons
    // (addTile) and the objects round the new bounds (addBorderObjects);
    // false, nothing done, when the new bounds would pass 100 tiles. The
    // first argument is not read.
    bool growBounds(int unused, unsigned int groundKinds, float radius, int player, int *others, int otherCount);
    // 0x7fab10: the straight way from a place to another, or round the one
    // obstruction in it (the target's own does not count): by a place to
    // either side of its rectangle's centre, half its width and the radius
    // across, times the square root of 2, from the line; the way's points
    // appended to the path when one is clear. Whether one was.
    bool tryStraightWay(float *from, float *to, unsigned int groundKinds, int targetId, float radius,
                        UnitPath *path, int player, int *others, int otherCount);
    // 0x7fb090: a polygon of the array taken for use (made the first time),
    // its index into `index`.
    ShortPathPolygon *newPolygon(int *index);
    // 0x7fafd0: the nearest place (to the node) where the line from a node
    // to the goal meets a polygon: into `hit`, with the polygon and the
    // corner; false when it meets none.
    bool findHit(char flag, ShortPathNode *node, float *goal, float *hit, int *polygon, int *vertex);
    // 0x7fb940: the objects of the tiles of class 6 in the ring two tiles
    // wide round the bounds searched (clamped to the map) put into the
    // polygons.
    void addBorderObjects(float radius);
    // 0x7fbab0: a tile of the bounds searched put into the polygons: itself
    // when its kind of ground is one of `blocked` (and it is not ignored),
    // into the polygon of the index given or a new one; then its objects,
    // and those of the tile of the building covering it when that lies
    // outside the bounds.
    void addTile(int x, int y, int left, int top, int right, int bottom, float radius, unsigned int blocked,
                 int *polygonIndex, int player, int *others, int otherCount);
    // 0x7fb1d0: a node taken out of its open list and put in the closed
    // array.
    void closeNode(int list, ShortPathNode *node);
    // 0x7fb220: the ways along the sides of a polygon's rectangles from a
    // place (list 1, up to `maxSteps` nodes): from each node straight on
    // in the four directions (but back and into the face it stands on) to
    // the next rectangle's side, or, with none, out to the polygon's edge
    // (`leftRects` set). With a goal (`to`) or a target the search ends
    // where it is in reach or in sight, its way (or the nearest's) into
    // `paths`: 0 reached, 1 the nearest only. Without, each way out to the
    // edge (nudged 0.001 outward with `nudge`) becomes one of `paths`
    // (the cheaper of two ending at one place), its edge into `ranks`, up
    // to `maxPaths`, their count into `count`: 4 found, 5 found from a
    // place inside a rectangle. A place inside a rectangle starts from the
    // places two radii away round it outside them (3 when there is none);
    // 2 nothing found, 6 nothing to search.
    int findWaysOut(ShortPathPolygon *polygon, float *from, float *to, class RGE_Static_Object *target, float radius,
                    float range, unsigned int groundKinds, int maxSteps, char nudge, int player, UnitPath *paths,
                    int *ranks, int maxPaths, int *count, int *others, int otherCount, char *leftRects);
    // The setter of +0x10 (no code of its own: the linker kept the
    // synchroniser's identical one, 0x5aefd0).
    void setMaxSteps(int value);

    RGE_Obstruction_Manager *m_manager; // +0x0
    int m_polygonCount;                 // +0x4, in use
    int m_polygonsMade;                 // +0x8
    ShortPathPolygon **m_polygons;           // +0xc
    int m_maxSteps;                     // +0x10, of the search, 0x40
    ShortPathNode m_open[2];         // +0x14, the open lists' heads
    ShortPathNodeArray m_closed[2];      // +0x64
    ShortPathNodeArray m_free;           // +0x7c, the nodes kept to be used again
    char m_ignoring;                    // +0x88
    int m_ignoredCount;                 // +0x8c
    int m_ignoredCapacity;              // +0x90
    int *m_ignored;                     // +0x94
    void *unk_0x98;                     // +0x98
    int unk_0x9c;                       // +0x9c
    int unk_0xa0;                       // +0xa0
    int m_foundCount;                   // +0xa4, the obstructions the manager finds
    int m_foundCapacity;                // +0xa8
    ObstructionRecord **m_found;  // +0xac
    int m_bounds[4];                    // +0xb0, the tiles searched (left, top, right, bottom)
    UnitPath *m_fromPaths;           // +0xc0, four paths
    UnitPath *m_toPaths;             // +0xc4, four paths
    float m_minX;                       // +0xc8
    float m_minY;                       // +0xcc
    float m_maxX;                       // +0xd0
    float m_maxY;                       // +0xd4
};

// Adds the category "MShortPather" to the command line (0x7fb140).
void installShortPatherOptions(CommandLine *commandLine);

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ShortPathPolygon) == 0x2c, "");
static_assert(sizeof(ShortPathNodeArray) == 0xc, "");
static_assert(sizeof(ShortPathNode) == 0x28, "");
static_assert(offsetof(ShortPathFinder, m_closed) == 0x64, "");
static_assert(offsetof(ShortPathFinder, m_free) == 0x7c, "");
static_assert(offsetof(ShortPathFinder, m_ignoring) == 0x88, "");
static_assert(offsetof(ShortPathFinder, m_bounds) == 0xb0, "");
static_assert(offsetof(ShortPathFinder, m_minX) == 0xc8, "");
static_assert(sizeof(ShortPathFinder) == 0xd8, "");
#endif
