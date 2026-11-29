// move_obj.h: RGE_Moving_Object (by RTTI; 0x150 bytes, derived from
// RGE_Animated_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9e82c0); its members are not laid out yet.
//
// Original path: move_obj.cpp, which the code passes
// (analysis/source_anchors.tsv). Partly reconstructed: the constructor
// from a master (0x8a1350, what the master's make_new_obj calls), the
// destructor, init, new_location, new_sprite, the speed (slot 71), slot
// 129, the update (slot 9), the facing (slot 49), the dead object (slot
// 50), whether it moves (slot 168), whether it can reach an object or a
// tile (slots 113 and 114), the copy of its patrol path (slot 131), and
// the path search (slot 174, doIntelligentMovementUpdate) with the step's
// slots it calls (156, 167, 172, 175 to 181), recycle (slot 1), slots 70,
// 77, 116, 117, 130, 149 and 183, and the velocity's setter. Not
// reconstructed yet: the load (slot 143, deferred). The save (slot 12)
// is written.

#pragma once

#include <stddef.h>

#include "ani_obj.h"

class RGE_Master_Moving_Object;
class PathData;
class RGE_Moving_Object;

// What the moving object at +0x130 points to (0x18 bytes; class not known,
// path.cpp's code): its speed's three parts (slot 168 takes their length),
// then three more (the Definitive Edition's has the velocity and the
// acceleration). Only the third of each is used by the move (0x7ff920).
struct ObjectMovement {
    // 0x7fd480: all six cleared.
    ObjectMovement();
    // 0x7ff800: the third part of the velocity set (the caller's file and
    // line are passed and not read).
    void setSpeed(float speed, const char *file, int line);
    // 0x7ff610: the third part of the acceleration set (the file and line
    // not read either).
    void setAccelerationZ(float acceleration, const char *file, int line);
    // 0x7ff7e0 and 0x7ff5f0: the velocity and the acceleration set (the
    // file and line not read).
    void setVelocity(const Vector3 &velocity, const char *file, int line);
    void setAcceleration(const Vector3 &acceleration, const char *file, int line);
    // 0x7ff920: its object's speed after the time step (the object's slot
    // 170, from the third parts at its place), logged, and the object moved
    // on by it over the step (slot 165); 0 without an object.
    int move(RGE_Moving_Object *object, float seconds);

    // The two as vectors (inline: slot 181 adds them).
    Vector3 &velocity() { return *reinterpret_cast<Vector3 *>(m_velocity); }
    Vector3 &acceleration() { return *reinterpret_cast<Vector3 *>(m_acceleration); }

    float m_velocity[3];                // +0x0
    float m_acceleration[3];            // +0xc
};

class RGE_Moving_Object : public RGE_Animated_Object {
public:
    // 0x8a1350: the animated object's part not set up, its own members
    // cleared, then the whole set up when asked to.
    RGE_Moving_Object(RGE_Master_Moving_Object *master, WorldPlayerBase *owner, float x, float y, float z, int setUp);
    // 0x8a1560: the animated object's part made empty (its constructor from
    // a stream without the load), its own members as the other constructor
    // sets them, then the whole read (slot 143) when asked to.
    RGE_Moving_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    ~RGE_Moving_Object() override;                             // slot 0 (0x8a1850 deleting)
    void recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z) override;// slot 1, 0x8aa6f0
    unsigned char update() override;                                    // slot 9, 0x8add80
    Result save(Stream *stream) override;                               // slot 12, 0x8aae90
    float new_location(float x, float y, float z) override;            // slot 14, 0x8ad300
    float setZ(float z) override;                                       // slot 16, 0x8aa080
    void new_sprite(RGE_Sprite *sprite) override;                       // slot 17, 0x8aa420
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x8ada00
    void upgradeTo(RGE_Master_Static_Object *master) override;          // slot 25, 0x8a4230
    void turnByFacets(int steps) override;                                  // slot 33, 0x8aadf0
    void setFacing(float facing) override;                              // slot 49, 0x8aa400
    RGE_Static_Object *makeDeadObject() override;                       // slot 50, 0x8ad0f0
    bool hasSpeed() override;                                           // slot 54, 0x8aa2f0
    // Slot 70 (0x4b0430, its code among actn_obj.cpp's): the way it faces.
    float getFacing() override;
    // Slot 71 (0x8aa310): its speed, the master's by the sprite's
    // multiplier when that is above 0.
    float getSpeed() override;
    int canStandAt(float x, float y, int *ignored, int ignoredCount) override; // slot 77, 0x8aa5a0
    int vfunc_78(float x, float y) override;                            // slot 78, 0x8aa480
    void vfunc_83(char flag) override;                                  // slot 83, 0x8abea0
    char vfunc_84() override;                                           // slot 84, 0x8ae170
    // Slots 113 and 114: canReachPlace (pathsys.cpp) from where it last
    // moved to the target's place or the tile, by the maps of regions.
    int canReachObject(int target, float range, float *length, int, int, int) override; // slot 113, 0x8a3880
    int canReachTile(TilePoint tile, float range, int target, float *length, int, int, int) override; // slot 114, 0x8a3920
    int canShortPathToObject(int target, float range, float *length) override;     // slot 115, 0x8a3bf0
    int canGridPathToObject(int target, float range, float *length, int player, int avoid,
                  ManagedArray<int> *found) override;             // slot 116, 0x8a3a20
    int canGridPathToTile(TilePoint tile, float range, int target, float *length, int player, int avoid,
                  class UnitPath *path) override;                    // slot 117, 0x8a39a0
    int findWaterPointOnPath(float *x, float *y, class UnitPath *path) override;  // slot 118, 0x8a9150
    int findBeachPointOnPath(float *x, float *y, class UnitPath *path) override; // slot 119, 0x8a9000
    int vfunc_120(int fromX, int fromY, int toX, int toY, float within) override; // slot 120, 0x8a36d0
    int vfunc_121(int *from, int *to, float within, int *blocked) override;  // slot 121, 0x8a3500
    int findWaterTileOnLine(int *from, int *to, int *found, int check) override;  // slot 122, 0x8a99f0
    int findBeachTileOnLine(int *from, int *to, int *found, int check) override;  // slot 123, 0x8a9840
    Vector3 *getWaypoint(int index) override;                           // slot 126, 0x8ade90
    int addWaypoint(float x, float y, float z) override;                  // slot 127, 0x8a2680
    void clearWaypoints() override;                                          // slot 128, 0x4b1be0
    void freeWaypoints() override;                                          // slot 129, 0x8aa800
    int getWaypointCount() override;                                           // slot 130, 0x4b0a40
    class UnitPath *copyPatrolPath(int *waypoint) override;               // slot 131, 0x8a9c50
    float distanceToPatrolPath(Vector3 position) override;                         // slot 132, 0x8a4280
    float vfunc_133() override;                                         // slot 133, 0x8a42f0
    // Slot 134 (0x8a8e80): unless the tile's zone differs from its own
    // and none of its tiles lies within the range of it, a new path the
    // pathing system's search fills (its success not read); NULL else.
    class UnitPath *findPathToTile(int *tile, float range, int targetId) override;
    int describePath(class String &text) override;                      // slot 136, 0x8a9da0
    // Slot 143 (0x8abfe0): its movement cleared (0x8aa270), the animated
    // object's load, its type (30), then what slot 12 wrote: its paths
    // (each new, read and put in front of the ones read before it), its
    // path and its motion when it had them, its vectors and its waypoints
    // (room made for them first: "Failed to resize waypoints array"), with
    // the older versions' fields.
    Result load(Stream *stream, class BaseWorld *world) override;
    Vector3 vfunc_147() override;                                       // slot 147, 0x4b0a90
    Vector3 getPositionVector() override;                               // slot 148, 0x4b0a90
    PathData *getCurrentPath() override;                                  // slot 149, 0x4b0450
    int addCurrentPath(class UnitPath *path, int targetId, float range, int level) override; // slot 153, 0x8a1880
    int setGroupPath(class UnitPath *path, int targetId, float range, int state) override; // slot 154, 0x8a1b10
    void stopAndResetPath() override;                                          // slot 155, 0x8ad130
    // Slot 156 (0x8abc70): the static object's, then the way kept (+0x110)
    // and its side (+0x11c: the way x up, of length 1).
    void faceAlong(Vector3 *forward, Vector3 *up) override;
    Vector3 getVelocity() override;                                     // slot 157, 0x8a9d60
    // Slots 158 (0x8abdc0) and 160 (0x8ab970): its velocity and its
    // acceleration set (its motion made first unless the vector's length
    // is 0).
    void setVelocityVector(const Vector3 &velocity, const char *file, int line) override;
    Vector3 getAcceleration() override;                                 // slot 159, 0x8a9ba0
    void setAccelerationVector(const Vector3 &acceleration, const char *file, int line) override;
    float getVelocityZ() override;                                         // slot 161, 0x8a9c30
    void setVelocityZ(float, const char *file, int line) override; // slot 162, 0x8abbb0
    float getAccelerationZ() override;                                         // slot 163, 0x8a9c10
    void setAccelerationZ(float, const char *file, int line) override; // slot 164, 0x8aba70
    void moveForward(float distance) override;                            // slot 165, 0x8aa350
    void setPositionVector(float *position) override;                           // slot 166, 0x8abd50
    void turnByYaw(float yaw) override;                                 // slot 167, 0x8ae1a0
    int isMoving() override;                                            // slot 168, 0x8aa290
    void stopMoving(const char *file, int line) override;               // slot 169, 0x8ad160
    float calcFutureVel(float speed, float acceleration, float seconds, const Vector3 &position) override; // slot 170, 0x8a2a30
    // Slot 171 (0x4b0860): m_lastMoveTime; slot 173 (0x4c8a90, the linker's
    // one copy of identical getters): its id, the higher yielding.
    unsigned int getLastMoveTime() override;
    void pausePath(float seconds) override;                             // slot 172, 0x8aa6d0
    int getMovePriority() override;
    // Slot 174 (0x8aa280, a jump to doIntelligentMovementUpdate).
    int updateMovement() override;
    // Slot 175 (0x8a3060): its speed on a terrain (getSpeed's: the terrain
    // is not read).
    float getSpeedOnTerrain(int terrain) override;
    int calculateOrientation(Vector3 *position, Vector3 *waypoint, Vector3 *orientation) override; // slot 176, 0x8a2930
    float calculateYawAngle(Vector3 *orientation, Vector3 *newOrientation, float seconds, int *limitedYawAngle,
                    const char *file, int line) override;               // slot 177, 0x8a3270
    int checkWaypointReached(Vector3 *waypoint, Vector3 *position, Vector3 *newPosition) override; // slot 178, 0x8a30b0
    // Slot 179 (0x8a3230): its turning radius at its speed, 0 without
    // movement.
    float getTurnRadius() override;
    void checkAcceleration(Vector3 *waypoint, int last, int limitedYawAngle, const char *file, int line) override; // slot 180, 0x8a3d70
    Vector3 calculateNewPosition(Vector3 *orientation, float seconds) override; // slot 181, 0x8ad1c0
    int isPatrolling() override;                                           // slot 182, 0x8aa460
    Vector3 getHeading() override;                                      // slot 183, 0x4b0a50
    int setRunningSprite() override;                                           // slot 184, 0x8abda0
    int setWalkingSprite() override;                                           // slot 185, 0x8abc50
    // Slot 186 (0x8aba50): its master's standing sprite set, 1; 0 when
    // the master has none.
    int setStandingSprite() override;
    // Sets a new object up from its master, facing a random way when its
    // sprite turns.
    virtual int init(RGE_Master_Moving_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 196, 0x8acba0; 1
    // Slot 197 (0x8a1ed0, "ADDMOVE" in its log; move_obj.cpp): a path asked for, to a
    // target (its number, -1 for none) or a place, within a range; patrol,
    // linear and forcedWaypoint as the log names them (the waypoint -1 for
    // none), and a flag the move-to action sets for the order 0x2dd. 1 when
    // the unit moves.
    virtual int addMove(int targetId, float x, float y, float z, float range, int patrol, int linear,
                        int forcedWaypoint, int unk);

    // 0x8a4360: one step along its paths, the work of slot 174 (its log's
    // "doIntelligentMovementUpdate"): 0 while it moves or waits, 1 when it
    // stops, 2 when it is there.
    int doIntelligentMovementUpdate();
    // 0x8aa0f0 (the constructor, the destructor and init call it): its
    // movement cleared (slot 129 first), the place and the two directions
    // set to their starts ((1, 0, 0) and (0, 0, -1)), and the two paths and
    // the speed deleted.
    void resetMovement();
    // 0x8aa270: the same, before a load (the stream is not read).
    void clearForLoad(Stream *stream);
    // 0x8ade60: the obstruction manager told whether it moves (the action
    // object's update calls it last).
    void updateObstructionFlags();
    // 0x8abeb0: the frame its sprite starts on from the way it faces.
    void setFrameFromFacing();
    // 0x8abf50: its facing (+0xd8) from its sprite's frame (+0x39): one
    // angle on for each frame (at least 8), 0 past the last.
    void setFacingFromFrame();
    // 0x8ad1b0 (TRIBE_Action_Hunt's update calls it): the speed its
    // sprites play at (+0xc0) set to 0.
    void clearCurrentSpeed();
    // 0x8a8df0 (a building laid over the unit asks it): a unit without
    // speed (slot 54) sent to the middle of the nearest free tile out of a
    // rectangle of tiles (0x8a9500, its slot 43).
    void moveOutOfRectangle(int left, int top, int right, int bottom);
    // 0x8aa850: room for `size` waypoints (+0xf8, made with new[] and
    // freed with free), the ones there kept; 0 for a size below 1 or not
    // above the room there is (unless there is none).
    int reserveWaypoints(int size);
    // 0x8a2830 (turnToward, and the panel of the selected object's
    // developer numbers): the facets of its sprite between the way it faces
    // and the way to a target (or a place without one).
    float facetsToward(RGE_Static_Object *target, float x, float y);
    // 0x8a9500 (TRIBE_Action_Build's setState, state 0xdf, and 0x8a8df0):
    // the free tile nearest the unit on the ring just outside a rectangle
    // of tiles, into `x`, `y`; whether there is one.
    char findFreeTileAround(int left, int top, int right, int bottom, int *x, int *y);
    // 0x8ada50: whether the unit may stand on a tile and reach it.
    char isTileFree(int x, int y);
    // 0x8adb60 (TRIBE_Action_Build's update, state 6): the unit turned
    // toward a target (or a place): by the whole angle at once for a master
    // that turns at once (+0xf0 0), else one facet of its sprite each time
    // the master's turning time has passed; 1 when it faces it (within half
    // a facet), 0 while it still turns.
    char turnToward(RGE_Static_Object *target, float x, float y);
    // 0x8aa0d0: m_pathRetriesLeft set to 15 for a master of creatable type 1,
    // else 2 (for a combat master).
    void resetPathRetries();
    // 0x8aa990: a place to go to (`to`) pulled back towards where it comes
    // from, to stop short of the still walls, gates and buildings of the
    // obstructions found; how many it met (-1 for none; `to` is moved only
    // for more than 0, or set to `from` when the two are the same place).
    int clipToObstructions(const Vector3 *from, Vector3 *to);
    // 0x8accc0: heading for the last point of its path, the point pulled
    // back short of the still walls, gates and buildings in the way; when
    // nothing of the way is left, whether the point is no nearer any of them
    // than where it stands; else 1 (the target is not read).
    bool clipLastWaypoint(RGE_Static_Object *target);
    // 0x8adec0: a path cut at its first leg where still walls, gates or
    // buildings stand in the way, ending short of them; 0 when it was
    // emptied, else 1.
    char clipPathToObstructions(UnitPath *path);
    // 0x8abfb0: its velocity (+0xcc to +0xd4) set (a missile's flight).
    void setVelocity(float x, float y, float z);

    // +0xc8: how far it has moved since its master's tracking object was
    // last left behind it (tracking mode 2).
    float m_trailDistance;              // +0xc8
    float m_velocityX;                  // +0xcc, a missile's velocity (setVelocity)
    float m_velocityY;                  // +0xd0
    float m_velocityZ;                  // +0xd4
    float m_facing;                     // +0xd8, in radians
    float m_lastTurnTime;               // +0xdc, the world's time (seconds) of its last timed turn (0x8adb60)
    char m_onGround;                      // +0xe0
    int unk_0xe4;                       // +0xe4
    int unk_0xe8;                       // +0xe8
    int unk_0xec;                       // +0xec, -1
    int unk_0xf0;                       // +0xf0, -1
    // +0xf4: a flag the commands set (slot 83) and slot 84 reads; +0xf5 a
    // count the path search keeps (0x8a4360). The constructor, recycle and
    // resetMovement clear both as one.
    union {
        short unk_0xf4_both;            // +0xf4
        struct {
            char m_waitingToMove;              // +0xf4
            unsigned char m_waitDelayCount;     // +0xf5
        };
    };
    // +0xf6: the tries the path search has left before it pauses the unit
    // (resetPathRetries, 0x8aa0d0, sets them).
    unsigned char m_pathRetriesLeft;             // +0xf6
    // +0xf8-+0x100: waypoints (Vector3s from new[]; slot 129 deletes them)
    // and two counts of them.
    void *m_userWaypoints;                     // +0xf8
    int m_userWaypointCount;                       // +0xfc, not set by the constructor
    int m_userWaypointCapacity;                      // +0x100, not set by the constructor
    // +0x104-+0x124: three vectors (resetMovement sets the two last as
    // wholes): a place (0) and two directions ((1, 0, 0) and (0, 0, -1)).
    // +0x104-+0x10c: where it was when it last moved (new_location; in the
    // order x, z, y), and +0x134 the world's time then.
    float m_lastX;                      // +0x104
    float m_lastZ;                      // +0x108
    float m_lastY;                      // +0x10c
    float unk_0x110;                    // +0x110, 1; TODO(decomp): +0x110 and +0x11c are Vector3s (forward, right)
    float unk_0x114;                    // +0x114
    float unk_0x118;                    // +0x118
    float unk_0x11c;                    // +0x11c
    float unk_0x120;                    // +0x120
    float unk_0x124;                    // +0x124, -1
    PathData *m_pathData;             // +0x128, a path, deleted by resetMovement
    PathData *m_futurePathData;             // +0x12c, a path, deleted by resetMovement
    ObjectMovement *m_movement;           // +0x130, deleted by resetMovement
    int m_lastMoveTime;                 // +0x134
    // +0x138: 1 when +0x13c holds a position the next update moves it to
    // (slot 166: stored x, z, y as new_location's +0x104).
    int m_hasSubstitutePosition;                      // +0x138
    float m_substitutePosition[3];                 // +0x13c
    int m_consecutiveSubstituteCount;                      // +0x148
    float unk_0x14c;                    // +0x14c, 0.125
};

// What the path search shares (move_obj.cpp): the ids it leaves out of its
// searches for obstructions (0xde1b98, room for 128; their count 0xde1a04)
// and the crossings kept (0xde1a08, room for 25; their count 0xde199c).
struct ObstructionCrossing;
// The ways the path search may look (0xaad434 low-level, 0xaad438
// mid-level, 0xaad43c tile-based: 1 each) and the distance from which a
// high-level path looks for a mid-level one first (0xab796c); move_obj.cpp.
extern int g_useLowLevelPaths;
extern int g_useMidLevelPaths;
extern int g_useTilePaths;
extern float g_midLevelPathDistance;
extern int g_pathIgnoredIds[128];
extern int g_pathIgnoredCount;
extern ObstructionCrossing g_pathCrossings[25];
extern int g_pathCrossingCount;
// 0x8aa840: the ids left out emptied; 0x8a2610: an object's id added, and
// for a building its annexes' (false for NULL or when the list fills).
void clearPathIgnoredIds();
bool addPathIgnoredObject(RGE_Static_Object *object);
// 0x8a92a0: what stands in the way of an object between two places (each
// brought onto the map) into g_foundObstructions (obstructionmanager.h),
// the ids given left out (its own for none), its radius scaled; with
// `markTiles` 1 the tiles of ground it may not cross on the line too.
void findObstructionsBetween(RGE_Static_Object *object, const Vector3 *from, const Vector3 *to, int *ignored,
                             int ignoredCount, char markTiles, float radiusScale);
// 0x8aadd0: the building an annex belongs to, else the object (NULL for
// NULL).
RGE_Static_Object *wholeBuildingOf(RGE_Static_Object *object);
// 0x8acf20: a path's points that can be left out dropped (each point after
// the next tried from each kept point; the point between taken out when
// nothing stands in the way, moving objects only when listed).
void straightenPath(RGE_Static_Object *object, UnitPath *path);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Moving_Object, m_facing) == 0xd8, "");
static_assert(offsetof(RGE_Moving_Object, unk_0x14c) == 0x14c, "");
static_assert(sizeof(RGE_Moving_Object) == 0x150, "");
#endif
