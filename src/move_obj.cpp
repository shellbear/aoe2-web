// move_obj.cpp: the moving objects (move_obj.h).

#include "move_obj.h"

#include <algorithm>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "engine/render/sprite.h"
#include "game/basegame.h"
#include "masterobject.h"
#include "map.h"
#include "x87.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "motion.h"
#include "obstructionmanager.h"
#include "mshortpather.h"
#include "group.h"
#include "t_b_obj.h"
#include "terrain.h"
#include "zonemap.h"
#include "game/ai/managedarray.h"
#include "tmasterobject.h"
#include "engine/strings/strings.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// The value of pi the code multiplies by 2 each time (/fp:strict keeps the
// multiplications).
static const float PI = 3.1415927f;

// 0xde1998, 0xde19a0, 0xde1da8 (obstructionmanager.h).
int g_foundObstructionCount;
ObstructionRecord *g_foundObstructions[25];
int g_ignoredObstructionId;

// 0xdd904c: set while slot 117's grid search runs (nothing reads it).
char g_gridSearchRunning;

// 0xde1db0: the one id slot 77 leaves out of its search (the object's own)
// when it is given none.
static int s_standIgnoredId;

// The ids the path search leaves out of its searches for obstructions
// (0xde1b98, room for 128) and their count (0xde1a04), and the crossings
// it keeps (0xde1a08, room for 25) with their count (0xde199c).
int g_pathIgnoredIds[128];
int g_pathIgnoredCount;
ObstructionCrossing g_pathCrossings[25];
int g_pathCrossingCount;

// The point lastPoint gives for a path of fewer than two points (0xafd184,
// as group.cpp's s_noEnd): (0, 0, 0).
static Vector3 s_noLastPoint;


// The ways the path search may look (0xaad434, 0xaad438, 0xaad43c: 1 each):
// low-level (the short pather), mid-level (the maps of regions) and
// tile-based (the grid); and the distance to a waypoint from which a
// high-level path looks for a mid-level one first (0xab796c).
int g_useLowLevelPaths = 1;
int g_useMidLevelPaths = 1;
int g_useTilePaths = 1;
float g_midLevelPathDistance = 5.0f;

// 0xab7970: the up of the world, (0, 1, 0): the axis slot 167 turns about.
Vector3 g_worldUp(0.0f, 1.0f, 0.0f);

// 0xde1dc8: the units the path search must not cross (their ids; 256 at
// most), gathered from the collisions of its steps and handed to the short
// pather (doIntelligentMovementUpdate).
int g_pathMustCollisions[256];

// 0x4b0a90 (folded with slot 147)
Vector3 RGE_Moving_Object::getPositionVector()
{
    return *reinterpret_cast<Vector3 *>(&m_lastX);
}

// The linker's one body with getPositionVector (0x4b0a90).
Vector3 RGE_Moving_Object::vfunc_147()
{
    return *reinterpret_cast<Vector3 *>(&m_lastX);
}

// 0x4b0430 (its code lies among actn_obj.cpp's)
float RGE_Moving_Object::getFacing()
{
    return m_facing;
}

// 0x4b0450 (its code lies among actn_obj.cpp's)
// Slot 149: its path (+0x128).
PathData *RGE_Moving_Object::getCurrentPath()
{
    return m_pathData;
}

// 0x4b0860 (its code lies among actn_obj.cpp's)
unsigned int RGE_Moving_Object::getLastMoveTime()
{
    return m_lastMoveTime;
}

// 0x4c8a90 (the linker's one copy of identical getters)
int RGE_Moving_Object::getMovePriority()
{
    return m_id;
}

// 0x4b0a40 (its code lies among actn_obj.cpp's)
// Slot 130: the count of the block at +0xf8.
int RGE_Moving_Object::getWaypointCount()
{
    return m_userWaypointCount;
}

// 0x4b0a50 (its code lies among actn_obj.cpp's)
// Slot 183: the way it faces (+0x110).
Vector3 RGE_Moving_Object::getHeading()
{
    return *reinterpret_cast<Vector3 *>(&unk_0x110);
}

// 0x4b1be0 (its code lies among actn_obj.cpp's)
// Slot 128: the count of the block at +0xf8 cleared (the commands ask it
// before a new order).
void RGE_Moving_Object::clearWaypoints()
{
    m_userWaypointCount = 0;
}

// 0x8a1350
// Exact: +0xf4 and +0xf5 cleared as two
// bytes, which the compiler joins into the one word store the executable
// has; written as the union's short, this build kept a zero in a register
// for the rest of the stores.
RGE_Moving_Object::RGE_Moving_Object(RGE_Master_Moving_Object *master, WorldPlayerBase *owner, float x, float y,
                                     float z, int setUp)
    : RGE_Animated_Object(master, owner, x, y, z, 0)
{
    m_trailDistance = 0;
    m_velocityX = 0;
    m_velocityY = 0;
    m_velocityZ = 0;
    m_facing = 0.0f;
    m_lastTurnTime = 0;
    m_onGround = 0;
    unk_0xe4 = 0;
    unk_0xe8 = 0;
    unk_0xec = -1;
    unk_0xf0 = -1;
    m_waitingToMove = 0;
    m_waitDelayCount = 0;
    m_pathRetriesLeft = 0;
    m_userWaypoints = NULL;
    m_lastX = 0;
    m_lastZ = 0;
    m_lastY = 0;
    unk_0x110 = 1.0f;
    unk_0x114 = 0;
    unk_0x118 = 0;
    unk_0x11c = 0;
    unk_0x120 = 0;
    unk_0x124 = -1.0f;
    m_pathData = 0;
    m_futurePathData = 0;
    m_movement = 0;
    m_lastMoveTime = 0;
    m_hasSubstitutePosition = 0;
    m_substitutePosition[0] = 0;
    m_substitutePosition[1] = 0;
    m_substitutePosition[2] = 0;
    m_consecutiveSubstituteCount = 0;
    unk_0x14c = 0.125f;
    resetMovement();
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x8a1560
// Exact: +0xf4 and +0xf5 cleared as two
// bytes, as in the other constructor.
RGE_Moving_Object::RGE_Moving_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Animated_Object(result, stream, world, 0)
{
    m_trailDistance = 0;
    m_velocityX = 0;
    m_velocityY = 0;
    m_velocityZ = 0;
    m_facing = 0.0f;
    m_lastTurnTime = 0;
    m_onGround = 0;
    unk_0xe4 = 0;
    unk_0xe8 = 0;
    unk_0xec = -1;
    unk_0xf0 = -1;
    m_waitingToMove = 0;
    m_waitDelayCount = 0;
    m_pathRetriesLeft = 0;
    m_userWaypoints = NULL;
    m_lastX = 0;
    m_lastZ = 0;
    m_lastY = 0;
    unk_0x110 = 1.0f;
    unk_0x114 = 0;
    unk_0x118 = 0;
    unk_0x11c = 0;
    unk_0x120 = 0;
    unk_0x124 = -1.0f;
    m_pathData = 0;
    m_futurePathData = 0;
    m_movement = 0;
    m_lastMoveTime = 0;
    m_hasSubstitutePosition = 0;
    m_substitutePosition[0] = 0;
    m_substitutePosition[1] = 0;
    m_substitutePosition[2] = 0;
    m_consecutiveSubstituteCount = 0;
    unk_0x14c = 0.125f;
    *result = Result(*result);
    if (!result->failure) {
        resetMovement();
        if (load)
            *result = RGE_Moving_Object::load(stream, world);
    }
}

// 0x8a17f0, 0x8a1850 (deleting)
RGE_Moving_Object::~RGE_Moving_Object()
{
    resetMovement();
}

// 0x8a1880 ("AddCurrentPath")
// Its future path (+0x12c) reset, then its path (+0x128, made when there
// is none, else reset) given the path: as a high-level path, the range
// and target kept, at level 0; else followed from its point 1. 1 when it
// is; 0 for no path or when none can be made.
// 0.951: the waypoints' loop index logged as
// a temporary, `+i` (a named copy or a cast kept the frame cookie the
// executable lacks). What is left: it repeats its epilogue at each return
// (layout only).
int RGE_Moving_Object::addCurrentPath(UnitPath *path, int targetId, float range, int level)
{
    if (path == NULL) {
        if (g_syncLogger->FUN_0076bc60(8)) {
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, "AddCurrentPath:  Path is NULL, failing."); // :2587
            return 0;
        }
        // TODO(decomp): with the log off the executable goes on through the
        // NULL path (its number at 0x8, its count at 0x28: the log asked
        // again, its points read), then returns 0, as setGroupPath does.
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_008a05a0(__FILE__, __LINE__, 8, // :2590
                                       "AddCurrentPath: Path=%d, targetID=%d, range=%f, pathType=%d.",
                                       path->number(), targetId, range, level);
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 8, "  Position=(%f, %f, %f).", // :2591
                                       getPositionVector().x, getPositionVector().y, getPositionVector().z);
        for (int i = 0; i < path->numPoints(); i++) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 8, "  Waypoint[%2d]=(%f, %f, %f).", +i, // :2593
                                           path->getPoint(i)->x, path->getPoint(i)->y, path->getPoint(i)->z);
        }
        return 0;
    }
    if (m_futurePathData != NULL)
        m_futurePathData->reset();
    if (m_pathData != NULL) {
        m_pathData->reset();
    } else {
        m_pathData = new PathData();
        if (m_pathData == NULL)
            return 0;
    }
    m_pathData->m_waypointLevel = level;
    if (level == 0) {
        m_pathData->followPath(path);
        m_pathData->m_range = range;
        m_pathData->m_targetId = targetId;
    } else {
        m_pathData->setPath(path, range, targetId);
    }
    return 1;
}

// 0x8a1b10 ("AddFuturePath")
// 0.939 (the waypoints' index, the path's number
// and the target logged as temporaries, `+i`, `+path->m_number`, `+targetId`, which drops the
// frame cookie). Besides: the calls, their arguments, the tests and the stores follow the
// executable's, the log's included; the executable logs copies of the
// paths' numbers (a temporary at -0x10, which the waypoints' index
// shares) and has no frame cookie of its own beside the exception
// frame's, and it shares one call for its two one-text messages (layout
// only; two attempts).
// 0.943: the future path's test written
// `== NULL` first (the executable's block order; lever ifflip).
int RGE_Moving_Object::setGroupPath(UnitPath *path, int targetId, float range, int state)
{
    if (path == NULL) {
        if (g_syncLogger->FUN_0076bc60(8)) {
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, // :2638
                                       "AddFuturePath:  Path is NULL, returning FALSE.");
            return 0;
        }
        // TODO(decomp): with the log off the executable goes on through the
        // NULL path (its number at 0x8, its count at 0x28: the log asked
        // again, its points read), then returns 0.
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_008a05a0(__FILE__, __LINE__, 8, // :2641
                                       "AddFuturePath:  PathID=%d, targetID=%d, range=%f, pathType=%d.",
                                       +path->m_number, +targetId, range, state);
        for (int i = 0; i < path->m_pointCount; i++) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 8, "  Waypoint[%2d]=(%f, %f, %f).", +i, // :2643
                                           path->getPoint(i)->x, path->getPoint(i)->y, path->getPoint(i)->z);
        }
        return 0;
    }
    if (path->m_pointCount < 2)
        return 0;
    if (m_futurePathData == NULL) {
        m_futurePathData = new PathData();
        if (m_futurePathData == NULL) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, // :2656
                                           "  Could not allocate future path data, failing.");
            return 0;
        }
    } else {
        m_futurePathData->reset();
    }
    // Unless the group asked for the units' own paths (2), a high-level
    // path from its first point to its last goes first.
    PathData *high = NULL;
    UnitPath *highPath;
    if (state != 2 && (highPath = g_baseGame->world->newPath()) != NULL) {
        highPath->prependPoint(*path->getPoint(0));
        highPath->appendPoint(*path->getPoint(path->m_pointCount - 1));
        highPath->m_creationTime = g_baseGame->world->m_worldTime;
        high = new PathData();
        if (high != NULL) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 8, // :2686
                                           "  We have a non-high level path, creating high level first, ID=%d.",
                                           highPath->m_number);
            high->m_waypointLevel = 2;
            high->followPath(highPath);
            high->m_range = range;
            high->m_targetId = targetId;
        } else {
            // TODO(decomp): the executable deletes the path given, not the
            // high-level one, and goes on to follow it.
            g_baseGame->world->deletePath(path);
        }
    }
    m_futurePathData->setPath(path, range, targetId);
    m_futurePathData->m_waypointLevel = state;
    if (high != NULL)
        m_futurePathData->setNext(high, 1);
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 8, "  Future path ID=%d added successfully.", // :2713
                                   path->m_number);
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, "  Full future path stack:"); // :2714
    for (PathData *node = m_futurePathData; node != NULL && g_syncLogger->FUN_0076bc60(8); node = node->m_next)
        node->logState(this);
    return 1;
}

// 0x8a1ed0 ("ADDMOVE")
// 0.970: the logged values passed as temporaries (`+i` (twice), `+count`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The calls, their arguments, the
// tests and the stores follow the executable's, the log's included; the
// executable keeps the loops'
// indices, the logged count and the distance in one frame slot (-0x2c)
// where this build spreads them (layout only; two attempts).
// The path asked for is the world's new one: from the future path when one
// is kept ready (the group's, setGroupPath: from where it stands when away
// from its first point, then its points, its level, its words and the one
// it leads on to; the future path reset), else from where it stands (unless
// a waypoint is forced), through the user's waypoints, to the goal when
// away from the last point (the heights left out); patrol (bit 0, bit 5
// for `unk`) and linear (bit 1) kept in the path's flags.
int RGE_Moving_Object::addMove(int targetId, float x, float y, float z, float range, int patrol, int linear,
                               int forcedWaypoint, int unk)
{
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_0089f6f0(__FILE__, __LINE__, 8, // :2405
                                   "ADDMOVE: targetID=%d, targetPos=(%f, %f, %f), range=%f, patrol=%d, linear=%d, "
                                   "forcedWaypoint=%d.",
                                   targetId, x, z, y, range, patrol, linear, forcedWaypoint);
    if (m_pathData == NULL) {
        m_pathData = new PathData();
    } else {
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, "  Resetting current path data."); // :2415
        m_pathData->reset();
    }
    UnitPath *path = g_baseGame->world->newPath();
    if (path == NULL) {
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, "Couldn't get a new path, failing."); // :2425
        return 0;
    }
    path->m_creationTime = g_baseGame->world->m_worldTime;
    if (m_futurePathData != NULL && m_futurePathData->m_path != NULL && m_futurePathData->m_state == 2) {
        if (g_syncLogger->FUN_0076bc60(8)) {
            int count = m_futurePathData->m_path->m_pointCount;
            g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 8, // :2439
                                       "  I have a future path with %d waypoints of level %d.", +count,
                                       m_futurePathData->m_waypointLevel);
        }
        Vector3 offset = *reinterpret_cast<Vector3 *>(&m_lastX) - *m_futurePathData->m_path->getPoint(0);
        offset.y = 0.0f;
        if (offset.length() > 1e-7f) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 8, // :2448
                                           "  Adding startPoint of (%f, %f, %f) which is my current position.",
                                           m_lastX, m_lastZ, m_lastY);
            path->prependPoint(*reinterpret_cast<Vector3 *>(&m_lastX));
        }
        for (int i = 0; i < m_futurePathData->m_path->m_pointCount; i++) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 8, // :2457
                                           "  Adding futurePath WP[%2d] of (%f, %f, %f).",
                                           +i, m_futurePathData->m_path->getPoint(i)->x,
                                           m_futurePathData->m_path->getPoint(i)->y,
                                           m_futurePathData->m_path->getPoint(i)->z);
            path->appendPoint(*m_futurePathData->m_path->getPoint(i));
        }
        m_pathData->m_waypointLevel = m_futurePathData->m_waypointLevel;
        if (m_futurePathData->m_waypointLevel == 2) {
            m_pathData->setPath(path, range, targetId);
        } else {
            m_pathData->followPath(path);
            m_pathData->m_range = range;
            m_pathData->m_targetId = targetId;
        }
        path->setWords((const int *)m_futurePathData->m_path->m_words, m_futurePathData->m_path->m_wordCount);
        if (m_futurePathData->m_next != NULL) {
            m_pathData->setNext(m_futurePathData->m_next, m_futurePathData->m_linkType);
            m_futurePathData->m_next = NULL;
        }
        m_futurePathData->reset();
        clearWaypoints();
    } else {
        if (forcedWaypoint == -1) {
            path->prependPoint(*reinterpret_cast<Vector3 *>(&m_lastX));
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 8, // :2497
                                           "  Adding startPoint of (%f, %f, %f) which is my current position.",
                                           m_lastX, m_lastZ, m_lastY);
        }
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 8, "  I have %d user defined waypoints.", m_userWaypointCount); // :2502
        for (int i = 0; i < m_userWaypointCount; i++)
            path->appendPoint(((Vector3 *)m_userWaypoints)[i]);
        clearWaypoints();
        if (m_futurePathData != NULL)
            m_futurePathData->reset();
        if (forcedWaypoint == -1) {
            Vector3 goal(x, z, y);
            Vector3 offset = goal - *path->getPoint(path->m_pointCount - 1);
            offset.y = 0.0f;
            if (offset.length() > 1e-7f) {
                path->appendPoint(goal);
                if (g_syncLogger->FUN_0076bc60(8))
                    g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 8, "  Adding goalPoint of (%f, %f, %f).", // :2526
                                               goal.x,
                                               goal.y, goal.z);
            }
        }
        m_pathData->setPath(path, range, targetId);
        m_pathData->m_waypointLevel = 2;
        if (forcedWaypoint != -1) {
            if (g_syncLogger->FUN_0076bc60(8))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 8, // :2537
                                           "  Setting current waypoint to the forced waypoint of %d.", forcedWaypoint);
            m_pathData->m_waypoint = forcedWaypoint;
        }
    }
    if (patrol == 1) {
        if (unk != 0) {
            path->m_flags |= 0x20;
            path->m_flags |= 1;
        } else {
            path->m_flags &= ~0x20;
            path->m_flags |= 1;
        }
    } else {
        path->m_flags &= ~1;
    }
    if (linear == 1)
        path->m_flags |= 2;
    else
        path->m_flags &= ~2;
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 8, "  Final Waypoints:"); // :2567
    for (int i = 0; i < path->m_pointCount; i++) {
        if (g_syncLogger->FUN_0076bc60(8))
            g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 8, "  WP [%2d] (%f, %f, %f).", +i, // :2569
                                       path->getPoint(i)->x,
                                       path->getPoint(i)->y, path->getPoint(i)->z);
    }
    if (g_syncLogger->FUN_0076bc60(8))
        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 8, "  Leaving: speed=%f.", m_currentSpeed); // :2575
    return 1;
}

// 0x8a2610
// An object's id added to the ids the path search leaves out, and for a
// building those of its annexes; false when it is NULL or the list fills.
bool addPathIgnoredObject(RGE_Static_Object *object)
{
    if (g_pathIgnoredCount >= 128 || object == NULL)
        return false;
    g_pathIgnoredIds[g_pathIgnoredCount++] = object->m_id;
    if (object->m_type == 'P') {
        TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(object);
        for (int i = 0; i < 4; i++) {
            if (building->m_annexes[i] != NULL) {
                if (g_pathIgnoredCount >= 128)
                    return false;
                g_pathIgnoredIds[g_pathIgnoredCount++] = building->m_annexes[i]->m_id;
            }
        }
    }
    return true;
}

// 0x8a2680
// Slot 127: a waypoint added (x, the height, y kept as x, z, y), the room
// made first when full: 5 when there is none, then (again) twice the
// room. A place on a tile's edge is moved to its middle. 0 without room.
int RGE_Moving_Object::addWaypoint(float x, float y, float z)
{
    if (m_userWaypointCount >= m_userWaypointCapacity) {
        if (m_userWaypointCapacity == 0 && reserveWaypoints(5) == 0)
            return 0;
        if (reserveWaypoints(m_userWaypointCapacity * 2) == 0)
            return 0;
    }
    static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].x = x;
    static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].y = z;
    static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].z = y;
    float tileX = (float)floor(static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].x);
    float tileY = (float)floor(static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].z);
    if ((float)fabs(static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].x - tileX) < 1e-07f)
        static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].x = tileX + 0.5f;
    if ((float)fabs(static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].z - tileY) < 1e-07f)
        static_cast<Vector3 *>(m_userWaypoints)[m_userWaypointCount].z = tileY + 0.5f;
    m_userWaypointCount++;
    return 1;
}

// 0x8a2830
// The facets of its sprite (at least 8 to a turn) between the way it
// faces (+0xd8) and the way to a target (or to a place without one), from
// -half a turn to half a turn; 0 without a sprite or with no facets.
float RGE_Moving_Object::facetsToward(RGE_Static_Object *target, float x, float y)
{
    int angles;
    if (m_sprite == NULL || (angles = m_sprite->m_angleCount) < 8)
        angles = 8;
    if (m_sprite == NULL || m_sprite->m_angleCount <= 0)
        return 0.0f;
    if (target != NULL) {
        x = target->m_x;
        y = target->m_y;
    }
    float angle = (float)atan2((double)(y - m_y), (double)(x - m_x));
    if (angle < 0.0f)
        angle += 2.0f * PI;
    angle -= m_facing;
    if (angle > PI)
        angle -= 2.0f * PI;
    if (angle < -PI)
        angle += 2.0f * PI;
    return (float)angles / (2.0f * PI) * angle;
}

// 0x8a2930
// Slot 176: the way to face from a place toward a waypoint (on the ground,
// of length 1), into `orientation`; the way it faces (+0x110) when the
// waypoint lies on the place or within 1e-7 of it. 1.
// A length that is not a number is divided by, as the executable's test
// lets it (the test in its sense, 0.986).
int RGE_Moving_Object::calculateOrientation(Vector3 *position, Vector3 *waypoint, Vector3 *orientation)
{
    if (position->x != waypoint->x || position->z != waypoint->z) {
        *orientation = *waypoint;
        *orientation -= *position;
        orientation->y = 0.0f;
        float length = orientation->length();
        if (!(length < 1e-07f)) {
            orientation->x /= length;
            orientation->z /= length;
            return 1;
        }
    }
    *orientation = *reinterpret_cast<Vector3 *>(&unk_0x110);
    return 1;
}

// 0x8a2a30
// "calcFutureVel": the speed after a time step at an acceleration (the
// place is not read), logged. A unit of a group that is not moving, or
// whose entry is not at 3, takes the group's: 0 when it waits for reason 2;
// for a reason other than none the group's most forward velocity while its
// path is at 3, else 0; with no reason, a speed below 10 is kept (0 below
// 0) and any other is held as for a unit without a group: to its most (its
// master's speed by its sprite's multiplier), and to 0 below 0.
float RGE_Moving_Object::calcFutureVel(float speed, float acceleration, float seconds, const Vector3 &position)
{
    float result = seconds * acceleration + speed;
    String logText;
    if (g_syncLogger->FUN_0076bc60(16))
        logText = "calcFutureVel: ";
    if (g_syncLogger->FUN_0076bc60(16) && (seconds >= 1.0f || speed > 1000.0f || isinf(result)))
        logText.Format("POSSIBLE OVERFLOW: ");
    if (g_syncLogger->FUN_0076bc60(16))
        logText += String("seconds = %s, currVel = %s, accel = %s, rVal = %s", String::fromFloat(seconds),
                          String::fromFloat(speed), String::fromFloat(acceleration), String::fromFloat(result));
    BUnitGroup *group = m_owner->m_world->getUnitGroup(m_unitGroupId);
    if (group != NULL && (group->isMoving() == 1 || !group->isUnitInPlace(m_id))) {
        if (group->unitMoveReason(m_id) == 2) {
            if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
                g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 16, "%s: ret 0.0f due to pause reason", // :3069
                                           logText);
            return 0.0f;
        }
        if (group->unitMoveReason(m_id) != -1) {
            if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
                g_syncLogger->FUN_007f2550(__FILE__, __LINE__, 16, "%s: ret %s getMaxVelFwd", logText, // :3080
                                           String::fromFloat(group->m_maxVelocityForward));
            if (m_pathData->m_state != 3)
                return 0.0f;
            return group->m_maxVelocityForward;
        }
        if (result < 10.0f) {
            if (result < 0.0f) {
                if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
                    g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 16, "%s: ret 0.0f vel (prevent -vel a)", // :3102
                                               logText);
                return 0.0f;
            }
            if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
                g_syncLogger->FUN_007f2550(__FILE__, __LINE__, 16, "%s: ret %s vel < 10.f", logText, // :3108
                                           String::fromFloat(result));
            return result;
        }
    }
    float maxSpeed;
    if (m_sprite != NULL && m_sprite->m_speedMultiplier > 0.0)
        maxSpeed = static_cast<RGE_Master_Animated_Object *>(m_master)->m_speed * m_sprite->m_speedMultiplier;
    else
        maxSpeed = static_cast<RGE_Master_Animated_Object *>(m_master)->m_speed;
    if (result > maxSpeed) {
        if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_007f2550(__FILE__, __LINE__, 16, "%s: ret %s cap unit max vel", logText, // :3129
                                       String::fromFloat(maxSpeed));
        return maxSpeed;
    }
    if (result < 0.0f) {
        if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 16, "%s: ret 0.0f vel (prevent -vel b)", // :3138
                                       logText);
        return 0.0f;
    }
    if (g_syncLogger->FUN_0076bc60(16) && g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_007f2550(__FILE__, __LINE__, 16, "%s: ret %s vel", logText, // :3145
                                   String::fromFloat(result));
    return result;
}

// 0x8a3060
float RGE_Moving_Object::getSpeedOnTerrain(int terrain)
{
    if (m_sprite != NULL) {
        float multiplier = m_sprite->m_speedMultiplier;
        if (multiplier > 0.0)
            return ((RGE_Master_Animated_Object *)m_master)->m_speed * multiplier;
    }
    return ((RGE_Master_Animated_Object *)m_master)->m_speed;
}

// 0x8a30b0
// Slot 178: whether a step from a place to a new one reaches a waypoint
// (on the ground for the checks 3 and 4): 1 when the new place lies on it
// (within 1e-7), 0 while the step is no longer than the way to it, 1 when
// the new place lies no farther from it than the place did, else 2 (it
// steps past it). A length that is not a number gives 0 at the step's test
// and 1 at the second, as the executable's tests do (the tests in
// its sense, exact; `<=` forms would return 2 there).
int RGE_Moving_Object::checkWaypointReached(Vector3 *waypoint, Vector3 *position, Vector3 *newPosition)
{
    Vector3 toPosition = *waypoint - *position;
    Vector3 toNewPosition = *waypoint - *newPosition;
    Vector3 step = *newPosition - *position;
    if (passesMoveCheck(3) || passesMoveCheck(4)) {
        toNewPosition.y = 0.0f;
        toPosition.y = 0.0f;
    }
    float distance = toPosition.length();
    float newDistance = toNewPosition.length();
    float stepLength = step.length();
    if (newDistance < 1e-07f)
        return 1;
    if (stepLength > distance) {
        if (newDistance > distance)
            return 2;
        return 1;
    }
    return 0;
}

// 0x8a3230
float RGE_Moving_Object::getTurnRadius()
{
    ObjectMovement *movement = m_movement;
    if (movement == NULL)
        return 0.0f;
    RGE_Master_Static_Object *master = m_master;
    return master->getTurnRadius() * movement->m_velocity[2] / master->getTurnRadiusSpeed();
}

// 0x8a3270
// Slot 177 ("calculateYawAngle" in its log): the angle to turn by from the
// way it faces to a new way within a time step, held to what its master
// turns in that time (slot 22), whether it was held into
// `limitedYawAngle`; negative for a turn the other way (the cross product
// of the two pointing up).
float RGE_Moving_Object::calculateYawAngle(Vector3 *orientation, Vector3 *newOrientation, float seconds, int *limitedYawAngle,
                                   const char *file, int line)
{
    float yawAngle = newOrientation->angleTo(*orientation);
    float maxYaw = m_master->getMaxYawPerSecondMoving() * seconds;
    if (g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_008a0ef0(file, line, 16,
                                   "calculateYawAngle() objId=%d (interval=%.10f, yawAngle=%.10f, maxYaw=%s, "
                                   "maxYawPerSec=%s)",
                                   m_id, seconds, yawAngle, String::fromFloat(maxYaw),
                                   String::fromFloat(m_master->getMaxYawPerSecondMoving()));
    if (g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_008a0320(file, line, 16, "  curOF = (%.10f, %.10f, %.10f), newOF = (%.10f, %.10f, %.10f)",
                                   orientation->x, orientation->y, orientation->z, newOrientation->x,
                                   newOrientation->y, newOrientation->z);
    float angle = yawAngle;
    if (yawAngle > maxYaw) {
        angle = yawAngle < 0.0f ? -maxYaw : maxYaw;
        yawAngle = angle;
        if (g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_007666e0(file, line, 16, "    Limited yawAngle to maxYaw of %s",
                                       String::fromFloat(angle));
        *limitedYawAngle = 1;
    } else {
        if (g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_0053ce20(file, line, 16, "    Did not limit yawAngle");
        *limitedYawAngle = 0;
    }
    Vector3 cross = newOrientation->cross(*orientation);
    if (cross.y > 0.0f) {
        if (g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_0053ce20(file, line, 16, "  Reversing yawAngle");
        yawAngle = -angle;
    }
    if (g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_007f2150(file, line, 16, "  yawAngle = %.10f", yawAngle);
    return yawAngle;
}

// 0x8a3500
// Used by the information AI's findLandingPlace.
// The two lengths' absolute values in float locals (the
// executable's frame slots, lever bn), the second's first.
// 0.847 (two attempts): the calls, their arguments, the tests and the
// stores are the executable's in order; the executable keeps the first
// test as "not equal" jumps to the body, the point along the line in its
// first argument's slot and the tile in two frame slots it never reads
// again; frame slots and registers otherwise. 0.904 with the
// step count and the tile's x in one-element arrays (lever ag, arr3).
// The lengths compared `!(absY > absX)`, the executable's sense
// (cmovbe; the same result for these whole-number lengths): 0.911.
// lastY declared before lastX (declup swap: order 0.811).
int RGE_Moving_Object::vfunc_121(int *from, int *to, float within, int *blocked)
{
    int dx = to[0] - from[0];
    int dy = to[1] - from[1];
    float deltaX = (float)dx;
    float deltaY = (float)dy;
    if (deltaX == 0.0f && deltaY == 0.0f)
        return 0;
    int longest = dy;
    float absY;
    absY = (float)fabs((double)deltaY);
    float absX;
    absX = (float)fabs((double)deltaX);
    if (!(absY > absX))
        longest = dx;
    int steps[1] = {abs((int)(float)longest) * 2};
    int lastY = -999;
    int lastX = -999;
    float stepX = deltaX / (float)steps[0];
    float stepY = deltaY / (float)steps[0];
    float x = (float)from[0];
    float y = (float)from[1];
    for (int i = 0; i < steps[0]; i++) {
        x += stepX;
        y += stepY;
        int tileX[1] = {(int)x};
        int tileY = (int)y;
        if (tileX[0] != lastX || tileY != lastY) {
            if (vfunc_78(x, y) == 0) {
                blocked[0] = tileX[0];
                blocked[1] = tileY;
                return 0;
            }
            if ((float)sqrt((double)(((float)to[0] - x) * ((float)to[0] - x) + ((float)to[1] - y) * ((float)to[1] - y)))
                <= within)
                return 1;
            lastX = tileX[0];
            lastY = tileY;
        }
    }
    return 1;
}

// 0x8a36d0
// Slot 120: slot 121's walk without the tile it stops at: 0 at the first
// tile it could not stand on, 1 once within the distance of the second
// tile or at its end; 0 for the same tile. 0.878 with the absolute
// values in float locals as in slot 121. 0.872 (two attempts, as slot
// 121): the calls, tests and stores are the executable's in order; frame
// slots and registers differ (it keeps the step count and the tile in
// frame slots, its argument slots reused). Layout only. 0.886 with
// the step count in a one-element array (lever ag, arr3).
// The lengths compared `!(absY > absX)`, the executable's sense
// (cmovbe; the same result for these whole-number lengths): 0.894.
// 0.895 with `lastX` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
int RGE_Moving_Object::vfunc_120(int fromX, int fromY, int toX, int toY, float within)
{
    int lastX = -999;
    int dx = toX - fromX;
    int dy = toY - fromY;
    float deltaX = (float)dx;
    float deltaY = (float)dy;
    if (deltaX == 0.0f && deltaY == 0.0f)
        return 0;
    int longest = dy;
    float absY;
    absY = (float)fabs((double)deltaY);
    float absX;
    absX = (float)fabs((double)deltaX);
    if (!(absY > absX))
        longest = dx;
    int steps[1] = {abs((int)(float)longest) * 2};
    int lastY = -999;
    float stepX = deltaX / (float)steps[0];
    float stepY = deltaY / (float)steps[0];
    float x = (float)fromX;
    float y = (float)fromY;
    for (int i = 0; i < steps[0]; i++) {
        x += stepX;
        y += stepY;
        if ((int)x != lastX || (int)y != lastY) {
            if (vfunc_78(x, y) == 0)
                return 0;
            float distance = (float)sqrt((double)(((float)toX - x) * ((float)toX - x) + ((float)toY - y) * ((float)toY - y)));
            lastX = (int)x;
            lastY = (int)y;
            if (distance <= within)
                return 1;
        }
    }
    return 1;
}

// 0x8a3880
int RGE_Moving_Object::canReachObject(int target, float range, float *length, int unk1, int unk2, int unk3)
{
    if (target != -1) {
        RGE_Static_Object *object = m_owner->m_world->getObject(target);
        if (object != NULL)
            return canReachPlace(this, target, *reinterpret_cast<Vector3 *>(&m_lastX), object->getPositionVector(),
                                 range, length, unk1, unk2, 1, 0, unk3);
    }
    return 0;
}

// 0x8a3920
int RGE_Moving_Object::canReachTile(TilePoint tile, float range, int target, float *length, int unk1, int unk2,
                                 int unk3)
{
    return canReachPlace(this, target, *reinterpret_cast<Vector3 *>(&m_lastX),
                         Vector3((float)tile.m_x, 0.0f, (float)tile.m_y), range, length, unk1, unk2, 1, unk3, 0);
}

// 0x8a39a0
// Slot 117: whether the grid search finds a way from its tile to a tile of
// the map (within a range, of an object, its number) into a path; 0 off
// the map or without a path. 0xdd904c is set while it searches.
int RGE_Moving_Object::canGridPathToTile(TilePoint tile, float range, int target, float *length, int player, int avoid,
                                 UnitPath *path)
{
    if (tile.m_x < 0 || tile.m_y < 0 || tile.m_x >= m_owner->m_world->m_map->m_width ||
        tile.m_y >= m_owner->m_world->m_map->m_height || path == NULL)
        return 0;
    g_gridSearchRunning = 1;
    int found = g_pathingSystem.findPath((int)m_x, (int)m_y, tile.m_x, tile.m_y, this, range, target, length, player,
                                         avoid, path, 0);
    g_gridSearchRunning = 0;
    return found;
}

// 0x8a3a20
// Slot 116: when its zone reaches an object (its number; the same zone, or
// a tile of its own zone within the range of the object's), the grid
// search from its tile to the object's, into a path of its own; with
// `avoid` other than -1 the objects of the player found next to the way
// into the array (emptied first). Whether the search found a way; 0 when
// the object does not exist or its zone map is not there.
int RGE_Moving_Object::canGridPathToObject(int target, float range, float *length, int player, int avoid,
                                 ManagedArray<int> *found)
{
    RGE_Static_Object *object = m_owner->m_world->getObject(target);
    if (object == NULL)
        return 0;
    if (m_zoneMapIndex == -1)
        m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    RGE_Zone_Map *zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    if (zoneMap == NULL)
        return 0;
    int zone = (unsigned short)zoneMap->getZone((int)m_x, (int)m_y);
    if ((unsigned short)zoneMap->getZone((int)object->m_x, (int)object->m_y) != zone &&
        zoneMap->zoneReaches((int)m_x, (int)m_y, (int)object->m_x, (int)object->m_y, range, NULL) == 0)
        return 0;
    UnitPath path;
    found->m_count = 0;
    int reached = g_pathingSystem.findPath((int)m_x, (int)m_y, (int)object->m_x, (int)object->m_y, this, range,
                                           target, length, player, avoid, &path, 0);
    if (avoid != -1)
        g_pathingSystem.copyNearIds(found);
    return reached;
}

// 0x8a3bf0
// Slot 115: whether the short pather finds a way from its place to an
// object (its number) within a range, on the ground its terrain
// restriction allows, the object itself ignored (0 or 1 from the search:
// within range already, or found); the way's length into `length` then.
// The list of objects to ignore holds two words, the second never set (0).
int RGE_Moving_Object::canShortPathToObject(int targetId, float range, float *length)
{
    static int s_ignoredIds[2];         // 0xde1db8
    RGE_Static_Object *target = m_owner->m_world->getObject(targetId);
    if (target == NULL)
        return 0;
    UnitPath path;
    s_ignoredIds[0] = targetId;
    unsigned int groundKinds = g_obstructionManager->getGroundKinds(m_master->m_terrainRestriction, __FILE__, __LINE__); // :1413
    g_obstructionManager->m_pather->setIgnored(1, s_ignoredIds, 2, groundKinds);
    int result = g_obstructionManager->m_pather->findPath(m_x, m_y, m_master->m_radiusX, target->m_x, target->m_y, targetId,
                                                  range, groundKinds, &path, 0, m_owner->m_index, NULL, 0, 1);
    if (result != 0 && result != 1)
        return 0;
    if (length != NULL) {
        path.computeLength();
        *length = path.m_length;
    }
    return 1;
}

// 0x8a3d70
// Slot 180 ("checkAcceleration" in its log): its acceleration toward a
// waypoint (slots 162 and 164, by its master's slots 16 and 17 on its
// tile's terrain): slowing down to a stop when its turn was held to its
// limit, slowing down when the waypoint lies inside the circle it turns
// on at its speed, else speeding up while below the speed on its terrain;
// speeding up without movement.
// 0.953 (the acceleration logged as a temporary,
// `+acceleration`, as the executable has it, so no frame cookie): the
// calls, their arguments, the tests and the stores follow the executable's;
// the frame slots and the order the two logged ids and the caller's file
// are kept in differ (layout only).
void RGE_Moving_Object::checkAcceleration(Vector3 *waypoint, int last, int limitedYawAngle, const char *file, int line)
{
    if (g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_008a0c40(file, line, 16,
                                   "checkAcceleration() objId=%d, currentPos=(%.10f, %.10f, %.10f), destPos=(%.10f, "
                                   "%.10f, %.10f)",
                                   m_id, m_lastX, m_lastZ, m_lastY, waypoint->x, waypoint->y, waypoint->z);
    if (last != 0 && g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_0053ce20(file, line, 16, "  Final path point");
    if (limitedYawAngle != 0 && g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_0053ce20(file, line, 16, "  Yaw angle limited");
    float acceleration =
        m_master->getAcceleration(m_owner->m_world->m_map->m_tileRows[(int)m_lastY][(int)m_lastX].m_terrain);
    float deceleration =
        m_master->getDeceleration(m_owner->m_world->m_map->m_tileRows[(int)m_lastY][(int)m_lastX].m_terrain);
    if (m_movement == NULL) {
        if (g_syncLogger->FUN_0076bc60(16))
            g_syncLogger->FUN_007f2150(file, line, 16, "    NULL movementData", +acceleration);
        setAccelerationZ(acceleration, __FILE__, __LINE__); // :5401
        return;
    }
    float speed = getSpeedOnTerrain(m_owner->m_world->m_map->m_tileRows[(int)m_lastY][(int)m_lastX].m_terrain);
    Vector3 &position = *reinterpret_cast<Vector3 *>(&m_lastX);
    Vector3 toWaypoint = *waypoint - position;
    Vector3 direction = toWaypoint;
    float length = toWaypoint.length();
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    Vector3 &forward = *reinterpret_cast<Vector3 *>(&unk_0x110);
    float angle = forward.angleTo(direction);
    float turnRadius = getTurnRadius();
    if (limitedYawAngle == 1) {
        setAccelerationZ(deceleration, __FILE__, __LINE__); // :5427
        setVelocityZ(0.0f, __FILE__, __LINE__); // :5428
        return;
    }
    if (m_movement->m_velocity[2] > 0.0f) {
        angle = (float)fabs(angle);
        if (angle > 1e-07f) {
            Vector3 cross = direction.cross(forward);
            Vector3 turnCenter = *reinterpret_cast<Vector3 *>(&unk_0x11c);
            if (cross.y > 0.0f)
                turnCenter = -turnCenter;
            turnCenter.x = turnCenter.x * turnRadius + position.x;
            turnCenter.y = turnCenter.y * turnRadius + position.y;
            turnCenter.z = turnCenter.z * turnRadius + position.z;
            Vector3 turnDiff = *waypoint - turnCenter;
            if (g_syncLogger->FUN_0076bc60(16))
                g_syncLogger->FUN_008a0070(file, line, 16,
                                           "      turnCenter=(%.10f, %.10f, %.10f), turnDiff=(%.10f, %.10f, %.10f), "
                                           "length=%.10f",
                                           turnCenter.x, turnCenter.y, turnCenter.z, turnDiff.x, turnDiff.y,
                                           turnDiff.z, turnDiff.length());
            if (turnRadius > turnDiff.length()) {
                setAccelerationZ(deceleration, __FILE__, __LINE__); // :5458
                return;
            }
        }
    }
    if (speed > m_movement->m_velocity[2])
        setAccelerationZ(acceleration, __FILE__, __LINE__); // :5483
}

// 0x8a4230
// Slot 25: a walking or running sprite swapped for the new master's (when
// it has one), then the static object's upgrade.
void RGE_Moving_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    RGE_Master_Moving_Object *oldMaster = static_cast<RGE_Master_Moving_Object *>(m_master);
    RGE_Master_Moving_Object *newMaster = static_cast<RGE_Master_Moving_Object *>(master);
    RGE_Sprite *sprite;
    if (m_sprite == oldMaster->m_walkingSprite)
        sprite = newMaster->m_walkingSprite;
    else if (m_sprite == oldMaster->m_runningSprite)
        sprite = newMaster->m_runningSprite;
    else
        sprite = NULL;
    if (sprite != NULL)
        new_sprite(sprite);
    RGE_Static_Object::upgradeTo(master);
}

// 0x8a4280
// Slot 132: the distance from a place to its patrol path (the last of its
// paths, its own or the world's of the number), 0 with none.
float RGE_Moving_Object::distanceToPatrolPath(Vector3 position)
{
    if (m_pathData != NULL) {
        UnitPath *path = m_pathData->lastPath();
        if (path != NULL || (path = g_baseGame->world->findPath(m_pathData->lastPathNumber())) != NULL)
            return path->distanceToPath(position);
    }
    return 0.0f;
}

// 0x8a42f0
// Slot 133: the same from where it was when it last moved (+0x104).
float RGE_Moving_Object::vfunc_133()
{
    if (m_pathData != NULL) {
        UnitPath *path = m_pathData->lastPath();
        if (path != NULL || (path = g_baseGame->world->findPath(m_pathData->lastPathNumber())) != NULL)
            return path->distanceToPath(*reinterpret_cast<Vector3 *>(&m_lastX));
    }
    return 0.0f;
}

// 0x8a4360
// Order 0.752 (same 0.915): two if/else pairs written
// un-negated with their branches swapped (lever cy, ifflip): the tile
// path's no-length block first under `length < 1e-07f`, the mid-level
// path's farther-away block first under `lastLen > waypointDiffLength`;
// a NaN still takes the executable's way (the long-path and valid blocks).
// The retries' test as `>= 10` (lever am), the executable's
// compare (same 0.913).
// Three if/else pairs with
// their branches swapped under a negated test (the executable's block
// order; a NaN goes the same way).
// The path's length test in the executable's sense
// (a NaN length goes on to the long-path block, lever be; it is
// the else of `length < 1e-07f`) and the follow
// link's kind a call per branch (lever u, the executable pushes 1 or 2).
// The logged values passed as temporaries (`+logged`, `+range`, `+i`, `+player`, `+pathingAttempts`, `+posDistance`): a
// named local's address given to the log made this build add a frame cookie
// or slot the executable does not have. 0.910 (lever cc)
// with the path's points log taking `+i` too. More notes below.
// Slot 174's work ("doIntelligentMovementUpdate" in its log): one step of
// the unit along its stack of paths (+0x128, the current one first, each
// leading on to the one it was made for): 0 while it moves or waits, 1
// when it stops (no path, none found, or given up), 2 when it is there.
// After the pause the current path may hold, a loop over its states until
// one moves the unit: the waypoint reached last time counted (flag 0;
// flag 1 put the unit on it), then by the state: done (4) or given up (5)
// pops the current path (by its link to the one under it: 1 the parent,
// 2 the parent-incomplete subpath, 3 a follow link), waiting for a path
// (2) looks for one to the waypoint (mid-level by the maps of regions,
// low-level by the short pather, a straight line, tile-based by the grid,
// the mid-level one again) and puts it on top of the stack, and the rest
// steps toward the waypoint: what stands at the new place is looked at
// (the target, the units of its group and those it was told to ignore
// let through; a unit with a higher priority told to pause), and the
// object turned and moved.
// 0.890 (0.968 with the frame slots set aside): the calls, their
// arguments, the tests, the random draws and the stores follow the
// executable's, its log's included. The executable's frame is 0x164 bytes
// against this build's 0x1d8 (its log's temporaries share a few words),
// it calls the log's test once ahead of two branches where this build
// calls it in each, merges one log call fewer and places some blocks
// elsewhere (layout only; two attempts).
// The straight line's waypoint bounds as `!(to.x >= radius) ||
// ...`: the executable leaves for the log on jb (a NaN place is outside),
// where `to.x < radius || ...` took a NaN place as inside (a behaviour
// fix; 0.913 both ways). The new waypoint's edge test (:3547) has the
// executable's sense; the pause log's min is cmova on the two values'
// addresses there, minss here (a log argument). After the fixes below the
// float tests' jump families agree (39 ja/jbe in the executable, 38 here
// plus that minss; 9 jb/jae each): 0.914.
// The two `newPath->m_length < 0.01f` tests are strict, as
// the executable's (comiss 0.01, length; jbe): `<= 0.01f` took a length of
// exactly 0.01 as too short (a behaviour fix; motion.cpp has `<`).
// And three tests the executable takes the other way on a NaN: the tile
// path's length (jbe to the long-path block, the else of `length <
// 1e-07f`), its last point `lastLen > diffLen` (jbe to
// taking it) and the mid-level path's length (jbe to the valid block, the
// else of `lastLen > waypointDiffLength`).
int RGE_Moving_Object::doIntelligentMovementUpdate()
{
    if (passesMoveCheck(2))
        return 1;
    float seconds = m_owner->m_world->getWorldTimeDeltaSeconds();
    if (g_syncLogger->FUN_0076bc60(0x13))
        g_syncLogger->FUN_008a09e0(__FILE__, __LINE__, 0x13, // :3290
            "doIntelligentMovementUpdate() objId=%d Pos=(%.10f, %.10f, %.10f) Radius=%.10f", m_id,
            m_lastX, m_lastZ, m_lastY, m_master->m_radiusX);
    int pathingAttempts = 0;
    if (m_pathData != NULL && m_pathData->m_pauseTime > 0.0f) {
        if (g_syncLogger->FUN_0076bc60(0x13))
            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, "  Pause time is %.10f, taking off %.10f", // :3299
                                       m_pathData->m_pauseTime, (std::min)(seconds, m_pathData->m_pauseTime));
        m_pathData->m_pauseTime -= seconds;
        if (m_pathData->m_pauseTime > 0.0f) {
            if (g_syncLogger->FUN_0076bc60(0x13)) {
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3304
                                           "    Pause time is still > 0 (isMoving = %d), returning MoveResultNone",
                                           isMoving());
            }
            stopMoving(__FILE__, __LINE__); // :3306
            return 0;
        }
        m_pathData->m_pauseTime = 0.0f;
    }
    Vector3 newOrientation;
    Vector3 waypoint;
    int mustCollisionCount = 0;
    while (m_pathData != NULL) {
        UnitPath *path = m_pathData->m_path;
        if (path == NULL) {
            path = m_owner->m_world->findPath(m_pathData->m_pathId);
            if (path == NULL)
                return 1;
            m_pathData->m_path = path;
        }
        if (g_syncLogger->FUN_0076bc60(0x13)) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3438
                                           "Top of doIntelligentMovementUpdate() state loop:");
            RGE_Static_Object *target;
            if (m_pathData->m_targetId != -1 && (target = m_owner->m_world->getObject(m_pathData->m_targetId)) != NULL)
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_007f2310(__FILE__, __LINE__, 0x13, // :3445
                                               "  TargetPos=(%.10f, %.10f, %.10f) Radius=%.10f",
                                               target->getPositionVector().x, target->getPositionVector().y,
                                               target->getPositionVector().z, target->m_master->m_radiusX);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_007f2310(__FILE__, __LINE__, 0x13, // :3447
                                           "  OurPos   =(%.10f, %.10f, %.10f) Radius=%.10f",
                                           getPositionVector().x, getPositionVector().y, getPositionVector().z,
                                           m_master->m_radiusX);
        }
        int pathNumber = 0;
        for (PathData *node = m_pathData; node != NULL && g_syncLogger->FUN_0076bc60(8); node = node->m_next) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, "  PATH #%d:", pathNumber); // :3457
            node->logState(this);
            pathNumber++;
        }

        // How far the target is (a gate from the nearer of its parts), and
        // the goal: the target, else the end of the last path.
        float goalDistance = FLT_MAX;
        float targetDistance = FLT_MAX;
        RGE_Static_Object *target = NULL;
        if (m_pathData->m_targetId > -1 && (target = m_owner->m_world->getObject(m_pathData->m_targetId)) != NULL) {
            targetDistance = distance_to(target);
            if (target->m_master->m_objectClass == 0x27) {
                for (int i = 0; i < 2; i++) {
                    RGE_Static_Object *part = g_baseGame->world->getObject(target->getAnnexId(i));
                    if (part != NULL) {
                        float distance = distance_to(part) - 0.1f;
                        if (distance < targetDistance)
                            targetDistance = distance;
                    }
                }
            }
        }
        if (target != NULL) {
            goalDistance = targetDistance;
        } else {
            PathData *last = m_pathData->lastNode();
            if (last != NULL) {
                UnitPath *lastPath = last->m_path;
                if (lastPath != NULL || (lastPath = g_baseGame->world->findPath(last->m_pathId)) != NULL) {
                    int count = lastPath->m_pointCount;
                    goalDistance = distance_to_place(lastPath->getPoint(count - 1)->x, lastPath->getPoint(count - 1)->z,
                                                     0.0f);
                }
            }
        }
        if (g_syncLogger->FUN_0076bc60(0x13))
            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :3506
                                       "  DistanceToTarget=%.10f, DistanceToGoal=%.10f",
                                       targetDistance, goalDistance);

        // The waypoint reached last time.
        if (m_pathData->m_flags[0] & 1) {
            bool teleportToWaypoint = (m_pathData->m_flags[0] >> 1) & 1;
            if (teleportToWaypoint) {
                if (m_pathData->m_waypoint < path->m_pointCount) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3520
                                                   "  Teleporting to exact waypoint");
                    new_location(path->getPoint(m_pathData->m_waypoint)->x, path->getPoint(m_pathData->m_waypoint)->z,
                                 path->getPoint(m_pathData->m_waypoint)->y);
                }
                m_pathData->setFlag(1, 0);
            }
            m_pathData->setFlag(0, 0);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, "  Incrementing waypoint for path ID=%d:", // :3529
                                           m_pathData->m_pathId);
            m_pathData->m_waypoint++;
            if (g_syncLogger->FUN_0076bc60(0x13)) {
                g_syncLogger->FUN_005ac7f0(__FILE__, __LINE__, 0x13, // :3533
                                           "    Now at wp#%d of %d, waypointLevel=%d",
                                           m_pathData->m_waypoint, path->numPoints(), m_pathData->m_waypointLevel);
            }
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "      Position(%.10f, %.10f, %.10f)", // :3534
                                           m_lastX, m_lastZ,
                                           m_lastY);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "      Waypoint(%.10f, %.10f, %.10f)", // :3535
                                           path->getPoint(m_pathData->m_waypoint - 1)->x,
                                           path->getPoint(m_pathData->m_waypoint - 1)->y,
                                           path->getPoint(m_pathData->m_waypoint - 1)->z);
            if (m_pathData->m_waypoint < path->m_pointCount
                && (path->getPoint(m_pathData->m_waypoint)->x < m_master->m_radiusX
                    || path->getPoint(m_pathData->m_waypoint)->z < m_master->m_radiusY
                    || path->getPoint(m_pathData->m_waypoint)->x
                    > (float)m_owner->m_world->m_map->m_width - m_master->m_radiusX
                    || path->getPoint(m_pathData->m_waypoint)->z
                    > (float)m_owner->m_world->m_map->m_width - m_master->m_radiusY)) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, // :3547
                    "    New WP (%.10f, %.10f, %.10f) is too close to the edge of the map, skipping it",
                    path->getPoint(m_pathData->m_waypoint)->x, path->getPoint(m_pathData->m_waypoint)->y,
                    path->getPoint(m_pathData->m_waypoint)->z);
                m_pathData->m_waypoint++;
            }
            bool unkBit5 = (path->m_flags >> 5) & 1;
            if ((path->m_flags & 1) && !unkBit5) {
                m_pathData->m_waypoint = m_pathData->m_path->nextWaypoint(m_pathData->m_waypoint - 1, 1);
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3666
                                               "    We're patrolling, setting waypoint to %d",
                                               m_pathData->m_waypoint);
                m_pathData->m_state = 2;
            } else {
                float posDistance = distance_to_place(path->getPoint(m_pathData->m_waypoint - 1)->x,
                                                      path->getPoint(m_pathData->m_waypoint - 1)->z, 0.0f);
                float rangeDistance;
                if (target != NULL) {
                    rangeDistance = X87(distance_to(target)) - m_pathData->m_range - 0.1f; // x87: one rounding
                    if (target->m_master->m_objectClass == 0x27) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :3566
                                "    We have a gate, range to main gate is %.10f", rangeDistance);
                        for (int i = 0; i < 2; i++) {
                            RGE_Static_Object *part = g_baseGame->world->getObject(target->getAnnexId(i));
                            if (part != NULL) {
                                float partRange = X87(distance_to(part)) - m_pathData->m_range - 0.1f; // x87
                                float logged = partRange;
                                if (g_syncLogger->FUN_0076bc60(0x13))
                                    g_syncLogger->FUN_007fcbd0(__FILE__, __LINE__, 0x13, // :3575
                                                               "      Range to Child #%d is %.10f",
                                                               i, logged);
                                if (partRange < rangeDistance)
                                    rangeDistance = partRange;
                            }
                        }
                    }
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :3583
                                                   "    We have a valid target, rangeDistance=%.10f", rangeDistance);
                    bool hitTarget = (m_pathData->m_flags[0] >> 2) & 1;
                    if (hitTarget) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3587
                                "      We hit our target, though, setting rangeDistance to 0.0f");
                        rangeDistance = 0.0f;
                        m_pathData->setFlag(2, 0);
                    }
                } else {
                    rangeDistance = posDistance - m_pathData->m_range - 0.1f;
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :3597
                            "    We don't have a valid target, rangeDistance=%.10f", rangeDistance);
                }
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :3599
                                               "    posDistance=%f, rangeDistance=%f.", +posDistance,
                                               rangeDistance);
                if (m_pathData->m_waypoint >= path->m_pointCount) {
                    if (rangeDistance < 1e-07f) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3606
                                "    We're not patrolling and we're in range, setting state to ReachedGoal");
                        m_pathData->m_state = 4;
                    } else if (target == NULL && rangeDistance < 1.0f && m_pathData->m_waypointLevel != 0) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3612
                                "    We're not patrolling, we don't have a target, and we're within a tile "
                                "of our last mid or high-level waypoint, setting state to ReachedGoal");
                        m_pathData->m_state = 4;
                    } else if (posDistance < 1e-07f) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3621
                                "    We're not patrolling and we aren't in range, but we're at the last "
                                "waypoint of this path");
                        if (m_pathData->m_waypointLevel == 2) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3633
                                                           "      We're on a high level path, though, failing");
                            m_pathData->m_state = 6;
                            stopMoving(__FILE__, __LINE__); // :3636
                            return 1;
                        }
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3626
                                "      We're not on a high level path, setting state to reached goal");
                        m_pathData->m_state = 4;
                    } else {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3642
                                "    We're not patrolling but we aren't in range, going back to previous "
                                "waypoint and setting state to WaitingForPath");
                        m_pathData->m_waypoint--;
                        m_pathData->m_state = 2;
                    }
                } else if (m_pathData->m_waypointLevel > 0) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3655
                            "    Our current path is a non-low level path, setting state to WaitingForPath");
                    m_pathData->m_state = 2;
                }
            }
        }

        PathData *current = m_pathData;
        if (current->m_state == 4 || current->m_state == 5) {
            if (current->m_state == 4) {
                // The original's log macro took the else: state 5 logs nothing.
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3676
                                               "  We've reached the goal of Path ID=%d",
                                               m_pathData->m_pathId);
                else if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3678
                        "  We've given up on Path ID=%d and need to move to the next waypoint in the "
                        "parent path",
                        m_pathData->m_pathId);
            }
            current = m_pathData;
            PathData *next = current->m_next;
            if (next == NULL || !(targetDistance > current->m_range)) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3733
                                               "    We have no link, so we must be done");
                m_pathData->reset();
                stopMoving(__FILE__, __LINE__); // :3737
                return 2;
            }
            if (current->m_linkType == 1) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3688
                                               "    We have a parent link, popping it");
                m_pathData->m_next = NULL;
                delete m_pathData;
                m_pathData = next;
                m_pathData->setFlag(0, 1);
                continue;
            }
            if (current->m_linkType == 2) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3700
                        "    We have a parent-incomplete subpath link, popping it and going into waiting "
                        "for a path");
                m_pathData->m_next = NULL;
                delete m_pathData;
                m_pathData = next;
                next->m_state = 2;
                if (m_pathData->m_path != NULL && (m_pathData->m_path->m_flags & 1)) {
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3710
                            "      Wait, we have a patrol path (ID=%d), we need to move along to "
                            "the next waypoint",
                            m_pathData->m_path->number());
                    }
                    m_pathData->m_waypoint = m_pathData->m_path->nextWaypoint(m_pathData->m_waypoint, 1);
                }
                continue;
            }
            if (current->m_linkType == 3) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3720
                                               "    We have a follow link, popping it");
                m_pathData->m_next = NULL;
                delete m_pathData;
                m_pathData = next;
                next->m_state = 2;
                continue;
            }
        }
        if (current->m_state == 2) {
            if (target != NULL && targetDistance <= 1e-07f) {
                current->m_state = 4;
                continue;
            }
            Vector3 waypointDiff = *reinterpret_cast<Vector3 *>(&m_lastX) - *path->getPoint(current->m_waypoint);
            waypointDiff.y = 0.0f;
            float length = waypointDiff.length();
            if (length == 0.0f) {
                if (target == NULL || distance_to(target) > 1e-07f)
                    m_pathData->setFlag(1, 1);
                m_pathData->setFlag(0, 1);
                continue;
            }
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, "  Waiting for path: current waypoint=%d", // :3770
                                           m_pathData->m_waypoint);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "    Position=(%.10f, %.10f, %.10f)", // :3771
                                           m_lastX, m_lastZ,
                                           m_lastY);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "    Waypoint=(%.10f, %.10f, %.10f)", // :3772
                    path->getPoint(m_pathData->m_waypoint)->x, path->getPoint(m_pathData->m_waypoint)->y,
                    path->getPoint(m_pathData->m_waypoint)->z);
            if (g_syncLogger->FUN_0076bc60(0x13)) {
                g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, "    WaypointDiff.length=%.10f", // :3773
                                           waypointDiff.length());
            }

            // A player looks for so many paths in a turn, and this unit
            // for three in an update.
            if (passesMoveCheck(1)) {
                if (!m_owner->canAttemptPathing(m_waitDelayCount) || pathingAttempts >= 3) {
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        int player = m_owner->m_index;
                        g_syncLogger->FUN_005ac7f0(__FILE__, __LINE__, 0x13, // :3781
                                                   "    Out of pathing attempts for Player #%d (%d attempts) or this "
                                                   "unit (numberPathingAttempts=%d), returning MoveResultNone",
                                                   +player, m_owner->getPathingAttempts(), +pathingAttempts);
                    }
                    stopMoving(__FILE__, __LINE__); // :3783
                    m_waitDelayCount++;
                    return 0;
                }
                if (g_syncLogger->FUN_0076bc60(0x13)) {
                    int player = m_owner->m_index;
                    g_syncLogger->FUN_008a07d0(__FILE__, __LINE__, 0x13, // :3789
                                               "    Incrementing pathing attempts for Player #%d, UnitID=%d, "
                                               "newNumPathingAttempts=%d",
                                               +player, m_id, m_owner->getPathingAttempts() + 1);
                }
                m_owner->addPathingAttempt();
                pathingAttempts++;
                m_waitDelayCount = 0;
            }
            UnitPath *highest = m_pathData->lastPath();
            if (!((highest != NULL || (highest = g_baseGame->world->findPath(m_pathData->lastPathNumber())) != NULL)
                  && (highest->m_flags & 1))
                      && m_pathData->continuesLeft(1) <= 0) {
                      if (m_pathData->m_waypointLevel < 2 && m_pathData->hasPointsLeft() == 1) {
                      if (g_syncLogger->FUN_0076bc60(0x13))
                      g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3813
                      "        We have a non-high level path, we're out of other waypoints to go "
                      "to, but our parent isn't, so we'll give up on this one");
                    m_pathData->m_state = 5;
                    continue;
                }
                if (m_pathData->m_waypointLevel == 2 && m_pathData->m_waypoint < m_pathData->m_path->m_pointCount - 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3820
                            "        We have a high level path, we have other waypoints to go to, so "
                            "we'll continue to next waypoint.");
                    m_pathData->setFlag(0, 1);
                    m_pathData->m_continueCounter = 10;
                    continue;
                }
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3827
                                               "    Not on a patrol and out of continues, returning MoveResultStop");
                m_pathData->resetFailed();
                stopMoving(__FILE__, __LINE__); // :3829
                return 1;
            }

            vfunc_83(0);
            PathData *newData = new PathData();
            if (newData == NULL) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3841
                                               "    Couldn't create a new path data");
                m_pathData->resetFailed();
                stopMoving(__FILE__, __LINE__); // :3844
                return 1;
            }
            UnitPath *newPath = g_baseGame->world->newPath();
            if (newPath == NULL) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, "    Couldn't create a new path"); // :3851
                delete newData;
                m_pathData->resetFailed();
                stopMoving(__FILE__, __LINE__); // :3855
                return 1;
            }
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_007fc730(__FILE__, __LINE__, 0x13, // :3866
                    "    Finding path, waypoint level=%d (HighLevel=%d, MidLevel=%d, LowLevel=%d)",
                    m_pathData->m_waypointLevel, 2, 1, 0);
            int found = 0;
            int midLevelFound = 0;
            float waypointDiffLength;
            if (!passesMoveCheck(1)) {
                newPath->prependPoint(*reinterpret_cast<Vector3 *>(&m_lastX));
                newPath->appendPoint(*path->getPoint(m_pathData->m_waypoint));
                newPath->computeLength();
                found = 1;
            } else {
                Vector3 diff = *path->getPoint(m_pathData->m_waypoint) - *reinterpret_cast<Vector3 *>(&m_lastX);
                diff.y = 0.0f;
                waypointDiffLength = diff.length();
                float loggedDiffLength = waypointDiffLength;
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, "      WaypointDiffLength=%.10f", // :3897
                                               loggedDiffLength);

                // A mid-level path, by the maps of regions.
                if (m_pathData->m_waypointLevel == 2 && g_useMidLevelPaths == 1 && waypointDiffLength > g_midLevelPathDistance) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3901
                                                   "      Looking for a MID-LEVEL path:");
                    TerrainRegionMap *regions = g_baseGame->world->m_regionMaps->findFor(m_master);
                    if (regions == NULL) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3966
                                                       "        Found the default path");
                        newPath->prependPoint(*reinterpret_cast<Vector3 *>(&m_lastX));
                        newPath->appendPoint(*path->getPoint(m_pathData->m_waypoint));
                        midLevelFound = 1;
                        found = 1;
                    } else {
                        float targetRadius = 0.0f;
                        RGE_Static_Object *goal;
                        if (m_pathData->m_targetId != -1
                            && (goal = g_baseGame->world->getObject(m_pathData->m_targetId)) != NULL)
                            targetRadius = goal->m_master->m_radiusX;
                        float range = m_pathData->m_range;
                        unsigned char result =
                            regions->findPath(newPath, m_lastX, m_lastY, path->getPoint(m_pathData->m_waypoint)->x,
                                              path->getPoint(m_pathData->m_waypoint)->z,
                                              targetRadius + m_master->m_radiusX, range, 0, 0, NULL);
                        if (result == 3 || result == 4 || result == 0) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3962
                                                           "        Could not find a valid mid-level path at all");
                        } else {
                            if (g_syncLogger->FUN_0076bc60(0x13)) {
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3926
                                                               "        Found a valid mid-level path with %d waypoints",
                                                               newPath->numPoints());
                                }
                                for (int i = 0; i < newPath->m_pointCount; i++)
                                    if (g_syncLogger->FUN_0076bc60(0x13))
                                        g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 0x13, // :3929
                                                                   "          WP[%d]=(%.10f, %.10f, %.10f)",
                                                                   i, newPath->getPoint(i)->x, newPath->getPoint(i)->y,
                                                                   newPath->getPoint(i)->z);
                            }
                            midLevelFound = 1;
                            found = 1;
                            straightenPath(this, newPath);
                            if (m_master->m_masterType == 'F')
                                resetPathRetries();
                            Vector3 lastDiff =
                                *path->getPoint(m_pathData->m_waypoint) - *newPath->getPoint(newPath->m_pointCount - 1);
                            lastDiff.y = 0.0f;
                            if (g_syncLogger->FUN_0076bc60(0x13)) {
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3945
                                        "          After smoothing, path has %d waypoints", newPath->numPoints());
                                }
                                for (int i = 0; i < newPath->m_pointCount; i++)
                                    if (g_syncLogger->FUN_0076bc60(0x13))
                                        g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 0x13, // :3948
                                                                   "            WP[%d]=(%.10f, %.10f, %.10f)", i,
                                                                   newPath->getPoint(i)->x, newPath->getPoint(i)->y,
                                                                   newPath->getPoint(i)->z);
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :3949
                                        "            DistanceFromLastWPToGoal=%.10f", lastDiff.length());
                                }
                            }
                            if (lastDiff.length() > waypointDiffLength) {
                                if (g_syncLogger->FUN_0076bc60(0x13))
                                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3955
                                        "            That path takes us farther away, though, chucking it");
                                newPath->m_pointCount = 0;
                                found = 0;
                            }
                        }
                    }
                    newPath->computeLength();
                    newPath->m_creationTime = m_owner->m_world->m_worldTime;
                }

                // A low-level path, by the short pather.
                float lowLevelLastDistance = FLT_MAX;
                if ((!found || newPath->m_pointCount <= 2) && g_useLowLevelPaths == 1
                    && (waypointDiffLength <= 10.0f || m_pathData->m_waypointLevel == 1)) {
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        if (found == 1) {
                            // The original's log macro took the else.
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3990
                                    "      Looking for a LOW LEVEL path (because we found a mid-level path "
                                    "with only two waypoints):");
                            else if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3992
                                    "      Looking for a LOW LEVEL path (mid-level path failed):");
                        }
                        if (mustCollisionCount > 0) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :3995
                                                           "        There are %d must-collisions:",
                                                           mustCollisionCount);
                            for (int i = 0; i < mustCollisionCount; i++)
                                if (g_syncLogger->FUN_0076bc60(0x13))
                                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, "          Unit #%d", // :3997
                                                               g_pathMustCollisions[i]);
                        } else {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4000
                                                           "        There are no must-collisions");
                        }
                    }
                    midLevelFound = 0;
                    newPath->m_pointCount = 0;
                    clearPathIgnoredIds();
                    addPathIgnoredObject(this);
                    float range = 0.0f;
                    if ((m_pathData->m_targetId != -1 ? targetDistance : goalDistance) - m_pathData->m_range < 1e-07f)
                        range = m_pathData->m_range;
                    if (target != NULL)
                        addPathIgnoredObject(target);
                    int result = findShortPath(reinterpret_cast<Vector3 *>(&m_lastX),
                                               path->getPoint(m_pathData->m_waypoint),
                                               m_master->m_radiusX, range, m_pathData->m_targetId, g_pathIgnoredIds,
                                               g_pathIgnoredCount, g_pathMustCollisions, mustCollisionCount, newPath,
                                               (unsigned short)m_master->m_terrainRestriction, 0, m_owner->m_index);
                    newPath->computeLength();
                    newPath->m_creationTime = m_owner->m_world->m_worldTime;
                    if (result == 3 || result == 4 || !(newPath->m_length > 1e-07f)) {
                        if (result == 0 && (newPath->m_pointCount < 2 || newPath->m_length < 1e-07f)) {
                            m_pathData->setFlag(0, 1);
                            continue;
                        }
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4072
                                                       "        Could not find a valid low level path");
                    } else if (clipPathToObstructions(newPath)) {
                        found = 1;
                        Vector3 lastDiff =
                            *path->getPoint(m_pathData->m_waypoint) - *newPath->getPoint(newPath->m_pointCount - 1);
                        lastDiff.y = 0.0f;
                        lowLevelLastDistance = lastDiff.length();
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0089f4e0(__FILE__, __LINE__, 0x13, // :4061
                                "        Found a valid low level path (result=%d), llpLWPDistance=%.10f "
                                "(wpDiffLength=%.10f)",
                                result, lowLevelLastDistance, loggedDiffLength);
                    }
                }

                // A straight line.
                if (!found && (waypointDiffLength < 1.0f || targetDistance < 1.0f)) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4079
                                                   "      Looking for a STRAIGHT LINE path:");
                    midLevelFound = 0;
                    Vector3 to = *path->getPoint(m_pathData->m_waypoint);
                    if (!(to.x >= m_master->m_radiusX) || !(to.z >= m_master->m_radiusZ)
                        || !((float)m_owner->m_world->m_map->m_width - m_master->m_radiusX >= to.x)
                        || !((float)m_owner->m_world->m_map->m_height - m_master->m_radiusY >= to.z)) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :4115
                            "        The waypoint outside the boundaries of where this's unit's radii "
                            "(%.10f, %.10f) will go",
                            m_master->m_radiusX, m_master->m_radiusY);
                    } else {
                        clearPathIgnoredIds();
                        addPathIgnoredObject(this);
                        if (target != NULL)
                            addPathIgnoredObject(target);
                        findObstructionsBetween(this, reinterpret_cast<Vector3 *>(&m_lastX),
                                                path->getPoint(m_pathData->m_waypoint), g_pathIgnoredIds,
                                                g_pathIgnoredCount, 1, 1.0f);
                        if (g_foundObstructionCount == 0) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4102
                                    "        There are no non-target collisions there, so we can do the "
                                    "straight line path");
                            newPath->m_pointCount = 0;
                            newPath->prependPoint(*reinterpret_cast<Vector3 *>(&m_lastX));
                            newPath->appendPoint(*path->getPoint(m_pathData->m_waypoint));
                            newPath->m_creationTime = m_owner->m_world->m_worldTime;
                            newPath->computeLength();
                            found = 1;
                        } else {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4112
                                    "        There are %d non-target collisions there, though, so we "
                                    "can't do the straight line path",
                                    g_foundObstructionCount);
                        }
                    }
                }

                // A tile-based path, by the grid.
                if ((!found || newPath->m_pointCount < 2 || newPath->m_length < 0.01f)
                    && (target != NULL ? (distance_to(target) >= 1.0f || target->m_master->m_id == 0x2d)
                                       : waypointDiffLength >= 1.0f)
                    && g_useTilePaths == 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4134
                                                   "      Looking for a TILE-BASED path:");
                    newPath->m_pointCount = 0;
                    midLevelFound = 0;
                    float range = m_pathData->m_range;
                    found = (unsigned char)g_pathingSystem.findPath(
                        (int)m_lastX, (int)m_lastY, (int)path->getPoint(m_pathData->m_waypoint)->x,
                        (int)path->getPoint(m_pathData->m_waypoint)->z, this, range, m_pathData->m_targetId, NULL, -1, -1,
                        newPath, 0);
                    newPath->m_creationTime = m_owner->m_world->m_worldTime;
                    newPath->computeLength();
                    if (newPath->m_length < 1e-07f) {
                        if (g_syncLogger->FUN_0076bc60(0x13)) {
                            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4153
                                "        The path has %d waypoints, but no length", newPath->numPoints());
                        }
                        if (m_pathRetriesLeft != 0) {
                            if ((unsigned char)--m_pathRetriesLeft >= 10)
                                m_pathData->m_continueCounter = 10;
                            if (static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_creatableType == 1) {
                                m_pathData->m_pauseTime =
                                    (float)(debug_rand(__FILE__, __LINE__) % 100) * 0.0055f + 0.25f; // :4167
                                if (g_syncLogger->FUN_0076bc60(7))
                                    g_syncLogger->FUN_0089f9b0(__FILE__, __LINE__, 7, // :4168
                                                               "%5d unit pausing for %f seconds with %d retries "
                                                               "(villager pause)",
                                                               m_id, m_pathData->m_pauseTime, m_pathRetriesLeft);
                            } else {
                                m_pathData->m_pauseTime =
                                    (float)(debug_rand(__FILE__, __LINE__) % 100) * 0.0015f + 0.25f; // :4172
                                if (g_syncLogger->FUN_0076bc60(7))
                                    g_syncLogger->FUN_0089f9b0(__FILE__, __LINE__, 7, // :4173
                                                               "%5d unit pausing for %f seconds with %d retries "
                                                               "(military pause)",
                                                               m_id, m_pathData->m_pauseTime, m_pathRetriesLeft);
                            }
                            g_baseGame->world->deletePath(newPath);
                            stopMoving(__FILE__, __LINE__); // :4181
                            return 0;
                        }
                        if (m_pathData->m_waypointLevel == 1) {
                            m_pathData->setFlag(0, 1);
                            resetPathRetries();
                            g_baseGame->world->deletePath(newPath);
                            continue;
                        }
                        found = 0;
                    } else {
                        Vector3 lastDiff =
                            *path->getPoint(m_pathData->m_waypoint) - *newPath->getPoint(newPath->m_pointCount - 1);
                        lastDiff.y = 0.0f;
                        if (lastDiff.length() > diff.length()) {
                            if (g_syncLogger->FUN_0076bc60(0x13)) {
                                g_syncLogger->FUN_007fcbd0(__FILE__, __LINE__, 0x13, // :4202
                                    "        The path has %d waypoints, dFromLastWPtoGoal=%.10f, so "
                                    "we're NOT taking it",
                                    newPath->numPoints(), lastDiff.length());
                            }
                            lowLevelLastDistance = lastDiff.length();
                            newPath->m_pointCount = 0;
                            newPath->m_length = 0.0f;
                        } else {
                            char clear = 1;
                            if (passesMoveCheck(1) && newPath->m_pointCount > 1) {
                                clearPathIgnoredIds();
                                addPathIgnoredObject(this);
                                if (target != NULL)
                                    addPathIgnoredObject(target);
                                for (int i = 0; i < newPath->m_pointCount - 1; i++) {
                                    if (!clear)
                                        break;
                                    int next = i + 1;
                                    findObstructionsBetween(this, newPath->getPoint(i), newPath->getPoint(next),
                                                            g_pathIgnoredIds, g_pathIgnoredCount, 0, 0.6f);
                                    for (int j = 0; j < g_foundObstructionCount; j++) {
                                        short objectClass = g_foundObstructions[j]->m_object->m_master->m_objectClass;
                                        if ((objectClass == 0x1b || objectClass == 0x27 || objectClass == 0x34
                                             || objectClass == 3)
                                                 && m_master->m_objectClass != 4) {
                                                 if (g_syncLogger->FUN_0076bc60(0x13))
                                                 g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4245
                                                 "        There are %d non-target collisions there, "
                                                 "though, so we can't do the straight line path",
                                                 g_foundObstructionCount);
                                            if (next == 1) {
                                                newPath->m_pointCount = 0;
                                                clear = 0;
                                                found = 0;
                                            } else {
                                                newPath->truncate(next);
                                            }
                                            break;
                                        }
                                    }
                                }
                            }
                            if (clear) {
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    g_syncLogger->FUN_007fcbd0(__FILE__, __LINE__, 0x13, // :4264
                                        "        The path has %d waypoints, dFromLastWPtoGoal=%.10f, "
                                        "so we're taking it",
                                        newPath->numPoints(), lastDiff.length());
                                }
                            }
                        }
                        if (found == 1) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4270
                                                           "        Found a complete path using tile pathing");
                            else if (g_syncLogger->FUN_0076bc60(0x13))
                                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4272
                                        "        Could not find a complete path with the tile pathing");
                        }
                    }
                }

                // The mid-level path again, for a waypoint near enough.
                if ((!found || newPath->m_pointCount < 2 || newPath->m_length < 0.01f) && m_pathData->m_waypointLevel == 2
                    && g_useMidLevelPaths == 1 && waypointDiffLength < g_midLevelPathDistance) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4280
                                                   "      Looking for a backend MID-LEVEL path:");
                    TerrainRegionMap *regions = g_baseGame->world->m_regionMaps->findFor(m_master);
                    UnitPath midPath;
                    if (regions != NULL) {
                        float targetRadius = 0.0f;
                        RGE_Static_Object *goal;
                        if (m_pathData->m_targetId != -1
                            && (goal = g_baseGame->world->getObject(m_pathData->m_targetId)) != NULL)
                            targetRadius = goal->m_master->m_radiusX;
                        float range = m_pathData->m_range;
                        int result = regions->findPath(&midPath, m_lastX, m_lastY,
                                                       path->getPoint(m_pathData->m_waypoint)->x,
                                                       path->getPoint(m_pathData->m_waypoint)->z,
                                                       targetRadius + m_master->m_radiusX, range, 0, 0, NULL);
                        Vector3 lastDiff =
                            *path->getPoint(m_pathData->m_waypoint) - *midPath.getPoint(midPath.m_pointCount - 1);
                        lastDiff.y = 0.0f;
                        if (lastDiff.length() > waypointDiffLength) {
                            if (g_syncLogger->FUN_0076bc60(0x13)) {
                                g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :4308
                                                           "        Found a mid-level path, but it takes us farther "
                                                           "away (lWPToGoal=%.10f, curWPDiffLength=%.10f) though, "
                                                           "chucking it",
                                                           lastDiff.length(), loggedDiffLength);
                            }
                            newPath->m_pointCount = 0;
                        } else {
                            if (result != 3 && result != 4 && result != 0 && lastDiff.length() < lowLevelLastDistance) {
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    g_syncLogger->FUN_0089f4e0(__FILE__, __LINE__, 0x13, // :4320
                                        "        Found a valid mid-level path with %d waypoints "
                                        "(lastWPLength=%.10f, llPathingLWPDistance=%.10f)",
                                        midPath.numPoints(), lastDiff.length(), lowLevelLastDistance);
                                }
                                newPath->m_pointCount = 0;
                                for (int i = 0; i < midPath.m_pointCount; i++) {
                                    newPath->appendPoint(*midPath.getPoint(i));
                                    if (g_syncLogger->FUN_0076bc60(0x13))
                                        g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 0x13, // :4328
                                                                   "          WP[%d]=(%.10f, %.10f, %.10f)",
                                                                   +i, newPath->getPoint(i)->x, newPath->getPoint(i)->y,
                                                                   newPath->getPoint(i)->z);
                                }
                                midLevelFound = 1;
                                found = 1;
                                straightenPath(this, newPath);
                                if (g_syncLogger->FUN_0076bc60(0x13)) {
                                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4337
                                                                   "          After smoothing, path has %d waypoints",
                                                                   newPath->numPoints());
                                    }
                                    for (int i = 0; i < newPath->m_pointCount; i++)
                                        if (g_syncLogger->FUN_0076bc60(0x13))
                                            g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 0x13, // :4341
                                                                       "            WP[%d]=(%.10f, %.10f, %.10f)", +i,
                                                                       newPath->getPoint(i)->x, newPath->getPoint(i)->y,
                                                                       newPath->getPoint(i)->z);
                                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :4343
                                            "            DistanceFromLastWPToGoal=%.10f", lastDiff.length());
                                    }
                                }
                                newPath->computeLength();
                                newPath->m_creationTime = m_owner->m_world->m_worldTime;
                                if (newPath->m_length < g_midLevelPathDistance) {
                                    if (g_syncLogger->FUN_0076bc60(0x13))
                                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4359
                                            "            That path isn't useful, though, chucking it");
                                    newPath->m_pointCount = 0;
                                    found = 0;
                                }
                                // The executable jumps over the log below.
                                goto midPathDone;
                            }
                        }
                        if (g_syncLogger->FUN_0076bc60(0x13)) {
                            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :4367
                                                       "        Could not find a valid mid-level path at all (or it "
                                                       "took us farther away)(lastWPLength=%.10f, "
                                                       "llPathingLWPDistance=%.10f)",
                                                       lastDiff.length(), lowLevelLastDistance);
                        }
                    }
                midPathDone:;
                }

                // A path much longer than the way to the waypoint is asked
                // for again after a while.
                if (newPath->m_length > waypointDiffLength * 1.25f && newPath->m_length > 5.0f)
                    newData->m_repathTime = (float)debug_rand(__FILE__, __LINE__) * 0.5f / 32767.0f + 2.0f; // :4379
            }

            if (!(newPath->m_pointCount > 1 && !(newPath->m_length < 1e-07f))) {
                // None found.
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4389
                                               "      We really couldn't find any path at all, result=%d", found);
                delete newData;
                g_baseGame->world->deletePath(newPath);
                // The point before the waypoint (argsrcscan),
                // as the executable reads it (`dec eax` at 0x8a756e and
                // 0x8a758d); this build measured to the waypoint itself.
                float distance = distance_to_place(path->getPoint(m_pathData->m_waypoint - 1)->x,
                                                   path->getPoint(m_pathData->m_waypoint - 1)->z, 0.0f);
                float rangeDistance;
                if (target != NULL) {
                    rangeDistance = X87(distance_to(target)) - m_pathData->m_range - 0.1f; // x87: one rounding
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :4406
                                                   "    We have a valid target, rangeDistance=%.10f", rangeDistance);
                    bool hitTarget = (m_pathData->m_flags[0] >> 2) & 1;
                    if (hitTarget) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4410
                                "      We hit our target, though, setting rangeDistance to 0.0f");
                        m_pathData->setFlag(2, 0);
                    }
                } else {
                    rangeDistance = distance - m_pathData->m_range - 0.1f;
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :4420
                            "    We don't have a valid target, rangeDistance=%.10f", rangeDistance);
                }
                if (found == 1 && goalDistance <= m_pathData->m_range) {
                    if (!(path->m_flags & 1)) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4436
                                "        But, we're already in range and we're not patrolling, so I'm "
                                "stopping");
                        stopMoving(__FILE__, __LINE__); // :4438
                        return 2;
                    }
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4429
                            "        But, we're already in range and we're patrolling, going to next "
                            "waypoint");
                    m_pathData->setFlag(0, 1);
                    continue;
                }
                if (m_pathData->m_waypoint < path->m_pointCount - 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4446
                                                   "        We'll try going to the next waypoint, then");
                    m_pathData->setFlag(0, 1);
                    continue;
                }
                // Only read here (the executable pushes 0 at 0x8a774d): the
                // count went down at the top of the update. Counting
                // down here too would count down twice per failed search, so a
                // blocked unit would give up after 5 tries instead of 10.
                if (m_pathData->continuesLeft(0) > 0) {
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4454
                            "        We still have %d continues left, though, so we'll try again "
                            "next update",
                            m_pathData->continuesLeft(0));
                    }
                    pausePath(0.25f);
                    stopMoving(__FILE__, __LINE__); // :4457
                    return 0;
                }
                if (path->m_flags & 1) {
                    pausePath(0.5f);
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4467
                                                   "        We're patrolling, so I'm just going to pause for a bit");
                    return 0;
                }
                if (m_pathData->m_waypointLevel < 2 && m_pathData->hasPointsLeft() == 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4477
                            "        We have a non-high level path, we're out of other waypoints to go "
                            "to, but our parent isn't, so we'll give up on this one");
                    m_pathData->m_state = 5;
                    continue;
                }
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4484
                        "        We have a high level path and we're out of other waypoints to go to, so "
                        "we have to stop");
                stopMoving(__FILE__, __LINE__); // :4486
                m_pathData->resetFailed();
                return 1;
            } else {
                if (g_syncLogger->FUN_0076bc60(0x13)) {
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 0x13, // :4497
                                                   "      Found a path with %d waypoints, setting path to PathID=%d",
                                                   newPath->numPoints(), newPath->number());
                    }
                    for (int i = 0; i < newPath->m_pointCount; i++)
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 0x13, // :4500
                                "      WP[%2d]=(%.10f, %.10f, %.10f)", +i,
                                newPath->getPoint(i)->x, newPath->getPoint(i)->y, newPath->getPoint(i)->z);
                }
                m_pathData->m_state = 0;
                m_pathData->m_continueCounter = 10;
                if (m_pathData->m_waypointLevel == 2 && midLevelFound == 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4513
                            "        We have a high level path and this new path is a mid level path, so "
                            "we setting it that way");
                    newData->setPath(newPath, m_pathData->m_range, m_pathData->m_targetId);
                    if (found == 1)
                        newData->setNext(m_pathData, 1);
                    else
                        newData->setNext(m_pathData, 2);
                    newData->m_waypointLevel = 1;
                    newData->m_range = m_pathData->m_range;
                    newData->m_targetId = m_pathData->m_targetId;
                    m_pathData = newData;
                    path = newPath;
                    if (g_useLowLevelPaths == 1 || g_useTilePaths == 1)
                        continue;
                } else {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4536
                                                   "        We have a new low level path");
                    newData->followPath(newPath);
                    if (found == 1)
                        newData->setNext(m_pathData, 1);
                    else
                        newData->setNext(m_pathData, 2);
                    newData->m_waypointLevel = 0;
                    newData->m_range = m_pathData->m_range;
                    newData->m_targetId = m_pathData->m_targetId;
                    m_pathData = newData;
                    path = newPath;
                }
            }
        }

        // The step toward the waypoint.
        Vector3 toWaypoint = *reinterpret_cast<Vector3 *>(&m_lastX) - *path->getPoint(m_pathData->m_waypoint);
        toWaypoint.y = 0.0f;
        if (toWaypoint.length() < 1e-07f) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, // :4558
                    "  wayPt =(%.10f, %.10f, %.10f), BUT WE'RE ALREADY THERE",
                    path->getPoint(m_pathData->m_waypoint)->x, path->getPoint(m_pathData->m_waypoint)->y,
                    path->getPoint(m_pathData->m_waypoint)->z);
            m_pathData->setFlag(1, 1);
            m_pathData->setFlag(0, 1);
            continue;
        }
        calculateOrientation(reinterpret_cast<Vector3 *>(&m_lastX), path->getPoint(m_pathData->m_waypoint), &newOrientation);
        Vector3 newPosition = calculateNewPosition(&newOrientation, seconds);
        if (g_syncLogger->FUN_0076bc60(0x13)) {
            if (g_syncLogger->FUN_0076bc60(0x13)) {
                g_syncLogger->FUN_007f2310(__FILE__, __LINE__, 0x13, // :4573
                                           "  wayPt =(%.10f, %.10f, %.10f), distanceToWP=%f",
                                           path->getPoint(m_pathData->m_waypoint)->x,
                                           path->getPoint(m_pathData->m_waypoint)->y,
                                           path->getPoint(m_pathData->m_waypoint)->z, toWaypoint.length());
            }
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "  newOF =(%.10f, %.10f, %.10f)", // :4574
                                           newOrientation.x,
                                           newOrientation.y, newOrientation.z);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "  newPos=(%.10f, %.10f, %.10f)", // :4575
                                           newPosition.x,
                                           newPosition.y, newPosition.z);
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "  curPos=(%.10f, %.10f, %.10f)", m_lastX, // :4576
                                           m_lastZ,
                                           m_lastY);
        }
        int reach = checkWaypointReached(path->getPoint(m_pathData->m_waypoint), reinterpret_cast<Vector3 *>(&m_lastX), &newPosition);
        if (reach == 2) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4583
                    "  We've reached our current sub waypoint, setting cIncrementWaypointNextUpdate");
            if (clipLastWaypoint(target))
                m_pathData->setFlag(1, 1);
            m_pathData->setFlag(0, 1);
            continue;
        }
        if (reach == 1) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4599
                    "  We will reach our current waypoint next time, setting cIncrementWaypointNextUpdate");
            if (clipLastWaypoint(target))
                m_pathData->setFlag(1, 1);
            m_pathData->setFlag(0, 1);
        } else if (m_consecutiveSubstituteCount > 2) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 0x13, // :4611
                    "  We won't reach our waypoint either this or the next update, but we have a "
                    "mConsecutiveSubstituteCount count of %d, faking it",
                    m_consecutiveSubstituteCount);
            if (clipLastWaypoint(target))
                m_pathData->setFlag(1, 1);
            m_pathData->setFlag(0, 1);
        }
        waypoint = *path->getPoint(m_pathData->m_waypoint);
        // The waypoint after it (the last one's self) is asked for and not
        // read.
        path->getPoint(m_pathData->m_waypoint < path->m_pointCount - 1 ? m_pathData->m_waypoint + 1 : m_pathData->m_waypoint);
        BUnitGroup *group = m_owner->m_world->getUnitGroup(m_unitGroupId);
        if (passesMoveCheck(1)) {
            clearPathIgnoredIds();
            addPathIgnoredObject(this);
            findObstructionsBetween(this, reinterpret_cast<Vector3 *>(&m_lastX), &newPosition, g_pathIgnoredIds,
                                    g_pathIgnoredCount, 0, 1.0f);
            if (g_foundObstructionCount > 0) {
                if (g_syncLogger->FUN_0076bc60(0x13)) {
                    g_syncLogger->FUN_007f1cc0(__FILE__, __LINE__, 0x13, // :4645
                                               "  We have %d ObSystem collisions at our new position, "
                                               "pathCreationTime=%d:",
                                               g_foundObstructionCount, path->creationTime());
                }
                int targetCollision = 0;
                int nonPastCount = 0;
                int terrainCount = 0;
                for (int i = 0; i < g_foundObstructionCount; i++) {
                    if (g_foundObstructions[i]->m_object == NULL) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, "    Collision with terrain"); // :4655
                        terrainCount++;
                        continue;
                    }
                    RGE_Static_Object *other =
                        wholeBuildingOf(m_owner->m_world->getObject(g_foundObstructions[i]->m_object->m_id));
                    if (other == NULL) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 0x13, // :4663
                                                       "    Collision with Invalid Unit #%d",
                                                       g_foundObstructions[i]->m_object->m_id);
                        continue;
                    }
                    if (g_syncLogger->FUN_0076bc60(0x13)) {
                        const char *name = other->m_master->m_name.cString();
                        g_syncLogger->FUN_0089fbc0(__FILE__, __LINE__, 0x13, // :4669
                            "    Unit #%d: %s Pos=(%.10f, %.10f, %.10f), Radius=(%5.2f, %5.2f), "
                            "lastMoveTime=%d, isMoving=%d",
                            other->m_id, name, other->m_x, other->m_z, other->m_y,
                            other->m_master->m_radiusX, other->m_master->m_radiusY, other->getLastMoveTime(),
                            other->isMoving());
                    }
                    if (path->hasWord(other->m_id) == 1) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4674
                                                       "      That's a path ignore unit");
                        continue;
                    }
                    UnitPath *highest = m_pathData->lastPath();
                    if (highest != NULL && highest->hasWord(other->m_id) == 1) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4682
                                                       "      That's a highest linked path ignore unit");
                        continue;
                    }
                    if (m_pathData->m_targetId >= 0 && other->m_id == m_pathData->m_targetId) {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4689
                                                       "      That's a target collision");
                        targetCollision = 1;
                    } else {
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4694
                                                       "      That's a non-target collision");
                    }
                    short objectClass;
                    if (group == NULL || group->unitMoveReason(m_id) != 0
                        || (objectClass = g_foundObstructions[i]->m_object->m_master->m_objectClass) == 3
                        || objectClass == 0x1b || objectClass == 0x27 || objectClass == 0x34) {
                        if ((unsigned int)path->m_creationTime < (unsigned int)other->getLastMoveTime()) {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4709
                                                           "      That's a non past collision");
                            nonPastCount++;
                            if (mustCollisionCount < 0x100) {
                                g_pathMustCollisions[mustCollisionCount] = other->m_id;
                                mustCollisionCount++;
                            }
                        } else {
                            if (g_syncLogger->FUN_0076bc60(0x13))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4720
                                                           "      That's a past collision");
                        }
                    }
                }
                clipToObstructions(reinterpret_cast<Vector3 *>(&m_lastX), &newPosition);
                if (g_foundObstructionCount == 1 && targetCollision == 1) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4733
                                                   "    That collision is with our target, so we're done");
                    m_pathData->setFlag(0, 1);
                    m_pathData->setFlag(2, 1);
                    continue;
                }
                if (nonPastCount > 0) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 0x13, // :4747
                            "    We have %d non-past collisions and %d terrain collisions, repathing",
                            nonPastCount, terrainCount);
                    for (int i = 0; i < g_foundObstructionCount; i++) {
                        if (g_foundObstructions[i]->m_object != NULL
                            && (m_pathData->m_targetId < 0
                                || g_foundObstructions[i]->m_object->m_id != m_pathData->m_targetId)) {
                            RGE_Static_Object *other =
                                wholeBuildingOf(m_owner->m_world->getObject(g_foundObstructions[i]->m_object->m_id));
                            // The other is told to pause when its
                            // number is the higher one (the executable: cmp then jle
                            // past the pause); the test was the other way round, and a
                            // replay of the original's recording drifted at the first
                            // two sheep that met.
                            if (other != NULL && getMovePriority() < other->getMovePriority()) {
                                other->pausePath((float)debug_rand(__FILE__, __LINE__) * 1.25f / 32767.0f // :4762
                                                 + 0.25f);
                                if (g_syncLogger->FUN_0076bc60(0x13))
                                    g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 0x13, // :4763
                                                               "    TOLD TO PAUSE BY UNIT %d", m_id);
                            }
                        }
                    }
                    PathData *parent = m_pathData->m_next;
                    if (parent != NULL) {
                        parent->m_state = 2;
                        m_pathData->m_next = NULL;
                        delete m_pathData;
                        m_pathData = parent;
                        continue;
                    }
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4771
                                                   "    We don't have a parent path, so we're stopping");
                    stopMoving(__FILE__, __LINE__); // :4773
                    return 1;
                }
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4786
                                               "    Don't know what to do about my collision(s)");
            } else {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, "  No collisions at new position"); // :4790
            }
        }
        if (target != NULL) {
            float range = distance_to(target) - m_pathData->m_range;
            if (target->m_master->m_objectClass == 0x27) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, // :4803
                                               "    We have a gate, range to main gate is %.10f",
                                               +range);
                for (int i = 0; i < 2; i++) {
                    RGE_Static_Object *part = g_baseGame->world->getObject(target->getAnnexId(i));
                    if (part != NULL) {
                        float partRange = distance_to(part) - m_pathData->m_range;
                        float logged = partRange;
                        if (g_syncLogger->FUN_0076bc60(0x13))
                            g_syncLogger->FUN_007fcbd0(__FILE__, __LINE__, 0x13, // :4811
                                                       "      Range to Child #%d is %.10f", i,
                                                       +logged);
                        if (partRange < range)
                            range = partRange;
                    }
                }
            }
            if (range < 1e-07f) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4821
                                               "    We're in range of our target, so we'll increment our waypoint");
                m_pathData->setFlag(0, 1);
                continue;
            }
            if (g_syncLogger->FUN_0076bc60(0x13)) {
                g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :4826
                                           "    We're not in range (%.10f) of our target (dis=%.10f)",
                                           m_pathData->m_range, distance_to(target));
            }
        } else if (!(path->m_flags & 1) && m_pathData->m_range > 0.1f) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4831
                    "    We're not on a patrol and we have more than a 0.0f range, so we're checking "
                    "distance to goal point");
            UnitPath *highest = m_pathData->lastPath();
            if (highest != NULL) {
                int count = highest->m_pointCount;
                float distance =
                    distance_to_place(highest->getPoint(count - 1)->x, highest->getPoint(count - 1)->z, 0.0f)
                    - m_pathData->m_range;
                if (distance < 1e-07f) {
                    if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4839
                            "      We're in range of our goal position, so we'll just return done");
                    m_pathData->reset();
                    stopMoving(__FILE__, __LINE__); // :4843
                    return 2;
                }
                if (g_syncLogger->FUN_0076bc60(0x13)) {
                    g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 0x13, // :4847
                                               "    We're not in range (%.10f) of our goal position (dis=%.10f)",
                                               m_pathData->m_range,
                                               distance_to_place(highest->getPoint(count - 1)->x,
                                               highest->getPoint(count - 1)->z, 0.0f));
                }
            } else {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4850
                                               "      Highest path is NULL, skipping check");
            }
        }
        if (g_syncLogger->FUN_0076bc60(0x13)) {
            if (m_movement != NULL) {
                if (g_syncLogger->FUN_0076bc60(0x13))
                    g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 0x13, "  DOING MOVEMENT, velocity.z=%.10f", // :4869
                                               m_movement->m_velocity[2]);
                else if (g_syncLogger->FUN_0076bc60(0x13))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :4871
                                                   "  DOING MOVEMENT, movementData is NULL");
            }
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 0x13, "  currentOF=(%.10f, %.10f, %.10f)", // :4872
                                           unk_0x110, unk_0x114,
                                           unk_0x118);
        }
        Vector3 orientation = *reinterpret_cast<Vector3 *>(&unk_0x110);
        if (passesMoveCheck(3) || passesMoveCheck(4)) {
            orientation.y = 0.0f;
            orientation.normalize();
        }
        int limitedYawAngle = 0;
        float yaw = calculateYawAngle(&orientation, &newOrientation, seconds, &limitedYawAngle, __FILE__, __LINE__); // :4887
        if (!m_pathData->getFlag(0) || yaw != 0.0f) {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0089fea0(__FILE__, __LINE__, 0x13, // :4896
                                           "  Doing yaw of %.10f, limitedYawAngle=%d", yaw,
                                           limitedYawAngle);
            turnByYaw(yaw);
        } else {
            if (g_syncLogger->FUN_0076bc60(0x13))
                g_syncLogger->FUN_0089fea0(__FILE__, __LINE__, 0x13, // :4901
                    "  NOT Doing yaw of %.10f because we'll hit the point the next time, limitedYawAngle=%d",
                    yaw, limitedYawAngle);
        }
        UnitPath *highest = m_pathData->lastPath();
        if (highest != NULL && fabs(highest->lastPoint()->x - waypoint.x) < 0.5f
            && fabs(highest->lastPoint()->z - waypoint.z) < 0.5f)
            checkAcceleration(&waypoint, 1, limitedYawAngle, __FILE__, __LINE__); // :4910
        else
            checkAcceleration(&waypoint, 0, limitedYawAngle, __FILE__, __LINE__); // :4912
        if (m_pathData != NULL && m_pathData->m_state == 2)
            stopMoving(__FILE__, __LINE__); // :4920
        return 0;
    }
    if (g_syncLogger->FUN_0076bc60(0x13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0x13, // :3414
                                   "    We don't have a valid path data, returning MoveResultStop");
    return 1;
}

// 0x8a8df0
void RGE_Moving_Object::moveOutOfRectangle(int left, int top, int right, int bottom)
{
    int x = 0;
    int y = 0;
    if (!hasSpeed() && findFreeTileAround(left, top, right, bottom, &x, &y))
        moveTo(NULL, (float)x + 0.5f, (float)y + 0.5f, m_z);
}

// 0x8a9000
// Slot 119: the first tile on a beach (slot 123) along the lines between
// the points of a path (their x and second coordinate), its middle into
// x, y; 1 when there is one. With none (the path walked to its end) -1,
// -1, except when the last line was the one looked along (then nothing
// set), as the executable has it.
int RGE_Moving_Object::findBeachPointOnPath(float *x, float *y, UnitPath *path)
{
    int found[2];
    int from[2];
    int to[2];
    if (path != NULL && path->numPoints() >= 2) {
        from[0] = (int)path->getPoint(0)->x;
        from[1] = (int)path->getPoint(0)->y;
        to[0] = (int)path->getPoint(1)->x;
        to[1] = (int)path->getPoint(1)->y;
        int i = 1;
        while (i < path->numPoints()) {
            if (findBeachTileOnLine(from, to, found, 1) == 1) {
                *x = (float)found[0] + 0.5f;
                *y = (float)found[1] + 0.5f;
                return 1;
            }
            i++;
            from[0] = to[0];
            from[1] = to[1];
            if (i >= path->numPoints())
                return 0;
            to[0] = (int)path->getPoint(i)->x;
            to[1] = (int)path->getPoint(i)->y;
        }
        *x = -1.0f;
        *y = -1.0f;
    }
    return 0;
}

// 0x8a9150
// Slot 118: the same on water (slot 122).
int RGE_Moving_Object::findWaterPointOnPath(float *x, float *y, UnitPath *path)
{
    int found[2];
    int from[2];
    int to[2];
    if (path != NULL && path->numPoints() >= 2) {
        from[0] = (int)path->getPoint(0)->x;
        from[1] = (int)path->getPoint(0)->y;
        to[0] = (int)path->getPoint(1)->x;
        to[1] = (int)path->getPoint(1)->y;
        int i = 1;
        while (i < path->numPoints()) {
            if (findWaterTileOnLine(from, to, found, 1) == 1) {
                *x = (float)found[0] + 0.5f;
                *y = (float)found[1] + 0.5f;
                return 1;
            }
            i++;
            from[0] = to[0];
            from[1] = to[1];
            if (i >= path->numPoints())
                return 0;
            to[0] = (int)path->getPoint(i)->x;
            to[1] = (int)path->getPoint(i)->y;
        }
        *x = -1.0f;
        *y = -1.0f;
    }
    return 0;
}

// 0x8a8e80
UnitPath *RGE_Moving_Object::findPathToTile(int *tile, float range, int targetId)
{
    if (m_zoneMapIndex == -1)
        m_owner->m_world->m_map->m_mapZones->getZoneMap(
            m_owner->m_world->m_terrainRestrictions[m_master->m_terrainRestriction], false,
            (unsigned int *)&m_zoneMapIndex);
    RGE_Zone_Map *zoneMap = m_owner->m_world->m_map->m_mapZones->m_zoneMaps[m_zoneMapIndex].get();
    int zone = (unsigned short)zoneMap->getZone((int)m_x, (int)m_y);
    // Both zones are compared (intformscan) as unsigned shorts
    // (the executable: movzx of each result); the tile's was sign-extended
    // against the zero-extended own one, unequal for a zone of 0x8000 up
    // (the own zone an int, as the executable keeps it: 0.992 -> 1.000).
    if ((unsigned short)zoneMap->getZone(tile[0], tile[1]) != zone &&
        zoneMap->zoneReaches((int)m_x, (int)m_y, tile[0], tile[1], range, NULL) == 0)
        return NULL;
    UnitPath *path = new UnitPath(-1);
    if (path == NULL)
        return NULL;
    g_pathingSystem.findPath((int)m_x, (int)m_y, tile[0], tile[1], this, range, targetId, NULL, -1, -1, path, 0);
    return path;
}

// 0x8a92a0
// What stands in the way of an object between two places (each brought onto
// the map: below 0 to 0, at or past its size to the size less 0.1) into
// g_foundObstructions, the ids given left out (the object's own for none),
// its radius scaled; the crossings kept in g_pathCrossings; the tiles of
// ground it may not cross on the line marked first when asked.
void findObstructionsBetween(RGE_Static_Object *object, const Vector3 *from, const Vector3 *to, int *ignored,
                             int ignoredCount, char markTiles, float radiusScale)
{
    static int s_ownId;                 // 0xde1d98
    if (object == NULL)
        return;
    g_foundObstructionCount = 0;
    g_pathCrossingCount = 0;
    g_obstructionManager->setCrossingBuffer(g_pathCrossings, &g_pathCrossingCount, 25);
    if (ignored != NULL && ignoredCount > 0) {
        g_obstructionManager->setIgnoredObjects(1, ignored, ignoredCount);
    } else {
        s_ownId = object->m_id;
        g_obstructionManager->setIgnoredObjects(1, &s_ownId, 1);
    }
    g_obstructionManager->setGrowBounds(1, object->m_master->m_radiusX * radiusScale);
    RGE_Map *map = g_baseGame->world->m_map;
    float x1 = from->x;
    if (x1 < 0)
        x1 = 0;
    else if (x1 >= (float)map->m_width)
        x1 = (float)map->m_width - 0.1f;
    float y1 = from->z;
    if (y1 < 0)
        y1 = 0;
    else if (y1 >= (float)map->m_height)
        y1 = (float)map->m_height - 0.1f;
    float x2 = to->x;
    if (x2 < 0)
        x2 = 0;
    else if (x2 >= (float)map->m_width)
        x2 = (float)map->m_width - 0.1f;
    float y2 = to->z;
    if (y2 < 0)
        y2 = 0;
    else if (y2 >= (float)map->m_height)
        y2 = (float)map->m_height - 0.1f;
    unsigned int groundKinds = g_obstructionManager->getGroundKinds(object->m_master->m_terrainRestriction, __FILE__, 214);
    if (markTiles == 1)
        g_obstructionManager->markTilesOnLine(x1, y1, x2, y2, groundKinds);
    g_obstructionManager->findObstructions(x1, y1, x2, y2, 0x10, &g_foundObstructionCount, g_foundObstructions, 25, -2,
                                   NULL, 0);
    g_obstructionManager->setGrowBounds(0, 0.0f);
    if (markTiles == 1)
        g_obstructionManager->unmarkTiles();
}

// 0x8a9500
// 0.910 with the walk's `i` declared after the two
// directions' stores (declup4, constant-initialised; not used between).
// The free tile nearest the unit (by the distance past its radii) on the
// ring of tiles just outside a rectangle of tiles: the walk starts on the
// left or right side (whichever its tile is nearer), level with its tile,
// and two walkers go round the ring from there in opposite ways, taking
// turns, one tile each, until the whole ring is seen. Into `x`, `y`;
// whether there is one.
// 0.77: the calls, arguments, tests and stores match in order (the turns at
// the corners merged the same way); the executable keeps the best distance
// in the first argument's slot and reuses the tile's slots for the second
// walker's direction and a distance, a frame layout this build does not
// reproduce (two attempts). 0.906 with the ring's count in a
// one-element array (lever ag, arr3) and the corner tests of directions 0
// and 3 written with the corner first (the executable's block order).
char RGE_Moving_Object::findFreeTileAround(int left, int top, int right, int bottom, int *x, int *y)
{
    int tileX = (int)m_x;
    int tileY = (int)m_y;
    float bestDistance = 999999.0f;
    int walkX[2];
    int walkY[2];
    int direction[2];
    walkX[0] = 0;
    walkY[0] = 0;
    int count[1] = {(bottom - top) * 2 + (right - left) + 3};
    char found = 0;
    int side = (tileX - left <= right - tileX) ? 0 : 2;
    switch (side) {
    case 2:
        walkX[0] = right + 1;
        walkY[0] = tileY;
        break;
    case 0:
        walkX[0] = left - 1;
        walkY[0] = tileY;
        break;
    case 1:
        walkX[0] = tileX;
        walkY[0] = top - 1;
        break;
    case 3:
        walkX[0] = tileX;
        walkY[0] = bottom + 1;
        break;
    }
    if (isTileFree(walkX[0], walkY[0])) {
        *x = walkX[0];
        *y = walkY[0];
        float centerX = (float)*x + 0.5f;
        float centerY = (float)*y + 0.5f;
        float dx = (float)fabs(centerX - m_x);
        float dy = (float)fabs(centerY - m_y);
        found = 1;
        dx -= m_master->m_radiusX;
        dx = dx < 0.0f ? 0.0f : dx;
        dy -= m_master->m_radiusY;
        dy = dy < 0.0f ? 0.0f : dy;
        bestDistance = dx * dx + dy * dy;
    }
    walkX[1] = walkX[0];
    walkY[1] = walkY[0];
    direction[0] = 0;
    direction[1] = 1;
    int i = 0;
    do {
        count[0]--;
        // Directions: 0 up, 1 down (along a side), 2 left, 3 right (along
        // the top or bottom); at a corner the walker turns onto the next side.
        switch (direction[i]) {
        case 0:
            if (walkY[i] <= top) {
                // At a corner of the top or bottom: along it, toward the
                // rectangle.
                int atLeft = walkX[i] <= left;
                walkX[i] += atLeft ? 1 : -1;
                direction[i] = atLeft + 2;
            } else
                walkY[i]--;
            break;
        case 1:
            if (walkY[i] < bottom)
                walkY[i]++;
            else {
                // At a corner of the top or bottom: along it, toward the
                // rectangle.
                int atLeft = walkX[i] <= left;
                walkX[i] += atLeft ? 1 : -1;
                direction[i] = atLeft + 2;
            }
            break;
        case 2:
            if (walkX[i] > left)
                walkX[i]--;
            else {
                int atTop = walkY[i] <= top;
                walkY[i] += atTop ? 1 : -1;
                direction[i] = atTop;
            }
            break;
        case 3:
            if (walkX[i] >= right) {
                int atTop = walkY[i] <= top;
                walkY[i] += atTop ? 1 : -1;
                direction[i] = atTop;
            } else
                walkX[i]++;
            break;
        }
        if (isTileFree(walkX[i], walkY[i])) {
            float centerX = (float)walkX[i] + 0.5f;
            float centerY = (float)walkY[i] + 0.5f;
            float dx = (float)fabs(centerX - m_x);
            float dy = (float)fabs(centerY - m_y);
            dx -= m_master->m_radiusX;
            dx = dx < 0.0f ? 0.0f : dx;
            dy -= m_master->m_radiusY;
            dy = dy < 0.0f ? 0.0f : dy;
            float distance = dx * dx + dy * dy;
            if (distance < bestDistance) {
                bestDistance = distance;
                *x = walkX[i];
                found = 1;
                *y = walkY[i];
            }
        }
        i ^= 1;
    } while (count[0] > 0);
    return found;
}

// 0x8a9840
// Slot 123: along the line from a tile to another, in half-tile steps
// (slot 121's walk), the first tile on a beach where it could stand.
// 0.938 (the absolute values in float locals, as
// in slot 122): the calls, tests and stores are the executable's in order;
// it keeps `this` and the steps in other frame slots. Layout only.
// The lengths compared `!(absY > absX)`, the executable's sense
// (cmovbe; the same result for these whole-number lengths): 0.945.
// lastY declared before lastX (declup swap: order 0.906).
int RGE_Moving_Object::findBeachTileOnLine(int *from, int *to, int *found, int check)
{
    int dx = to[0] - from[0];
    int dy = to[1] - from[1];
    float deltaX = (float)dx;
    float deltaY = (float)dy;
    if (deltaX == 0.0f && deltaY == 0.0f)
        return 0;
    int longest = dy;
    float absY;
    absY = (float)fabs((double)deltaY);
    float absX;
    absX = (float)fabs((double)deltaX);
    if (!(absY > absX))
        longest = dx;
    int steps = abs((int)(float)longest) * 2;
    int lastY = -999;
    int lastX = -999;
    float stepX = deltaX / (float)steps;
    float stepY = deltaY / (float)steps;
    float x = (float)from[0];
    float y = (float)from[1];
    for (int i = 0; i < steps; i++) {
        x += stepX;
        y += stepY;
        int tileX = (int)x;
        int tileY = (int)y;
        if (tileX != lastX || tileY != lastY) {
            if (getTerrainAt(tileX, tileY)->isBeach() && check == 1 && vfunc_78(x, y) == 1) {
                found[0] = tileX;
                found[1] = tileY;
                return 1;
            }
            lastX = tileX;
            lastY = tileY;
        }
    }
    return 0;
}

// 0x8a99f0
// 0.938 (both absolute values kept in float locals,
// the y one first, compared `absY <= absX` as the executable does): the
// same tests, draws of the line and calls in order; frame slots differ.
// Slot 122: the same on water.
// The lengths compared `!(absY > absX)`, the executable's sense
// (cmovbe; the same result for these whole-number lengths): 0.945.
// lastY declared before lastX (declup swap: order 0.906).
int RGE_Moving_Object::findWaterTileOnLine(int *from, int *to, int *found, int check)
{
    int dx = to[0] - from[0];
    int dy = to[1] - from[1];
    float deltaX = (float)dx;
    float deltaY = (float)dy;
    if (deltaX == 0.0f && deltaY == 0.0f)
        return 0;
    int longest = dy;
    float absY;
    absY = (float)fabs((double)deltaY);
    float absX;
    absX = (float)fabs((double)deltaX);
    if (!(absY > absX))
        longest = dx;
    int steps = abs((int)(float)longest) * 2;
    int lastY = -999;
    int lastX = -999;
    float stepX = deltaX / (float)steps;
    float stepY = deltaY / (float)steps;
    float x = (float)from[0];
    float y = (float)from[1];
    for (int i = 0; i < steps; i++) {
        x += stepX;
        y += stepY;
        int tileX = (int)x;
        int tileY = (int)y;
        if (tileX != lastX || tileY != lastY) {
            if (getTerrainAt(tileX, tileY)->isWater() && check == 1 && vfunc_78(x, y) == 1) {
                found[0] = tileX;
                found[1] = tileY;
                return 1;
            }
            lastX = tileX;
            lastY = tileY;
        }
    }
    return 0;
}

// 0x8a9ba0
Vector3 RGE_Moving_Object::getAcceleration()
{
    if (m_movement != NULL)
        return *reinterpret_cast<Vector3 *>(m_movement->m_acceleration);
    return Vector3();
}

// 0x8a9be0
// Whether a bit of its flags (+0x30) is set (its code lies in move_obj.cpp's).
bool PathData::getFlag(int bit)
{
    return (m_flags[bit / 32] & (1 << (bit & 0x1f))) != 0;
}

// 0x8a9c10
float RGE_Moving_Object::getAccelerationZ()
{
    if (m_movement != NULL)
        return m_movement->m_acceleration[2];
    return 0.0f;
}

// 0x8a9c30
float RGE_Moving_Object::getVelocityZ()
{
    if (m_movement != NULL)
        return m_movement->m_velocity[2];
    return 0.0f;
}

// 0x8a9c50
UnitPath *RGE_Moving_Object::copyPatrolPath(int *waypoint)
{
    *waypoint = 0;
    if (m_pathData == NULL)
        return NULL;
    UnitPath *path = m_pathData->lastPath();
    if (path == NULL) {
        path = g_baseGame->world->findPath(m_pathData->lastPathNumber());
        if (path == NULL)
            return NULL;
    }
    UnitPath *copy = new UnitPath(-1);
    if (copy == NULL)
        return NULL;
    path->copyTo(copy);
    PathData *last = m_pathData;
    while (last->m_next != NULL)
        last = last->m_next;
    *waypoint = last->m_waypoint;
    return copy;
}

// 0x8a9d60
Vector3 RGE_Moving_Object::getVelocity()
{
    if (m_movement != NULL)
        return *reinterpret_cast<Vector3 *>(m_movement->m_velocity);
    return Vector3();
}

// 0x8a9da0
// Slot 136: for the sync log, the points of each path it follows (its path
// and the ones it leads on to) appended to `text` after its last move's
// time, as "N<path>.<point>=x,y,z"; the checksum is that time plus the sum
// of every point's numbers. 0 without a world. The time is formatted as an
// unsigned long (the executable's argument type).
// 0.93: the calls, arguments, tests and stores match in order; the
// difference is registers and frame slots (where `first` lives). Now
// 0.987, `first` and the path in one-element arrays (lever ag/cs).
int RGE_Moving_Object::describePath(String &text)
{
    if (m_owner == NULL || m_owner->m_world == NULL)
        return 0;
    float total = 0.0f;
    bool first[1] = {true};
    int pathIndex = -1;
    for (PathData *node = m_pathData; node != NULL; node = node->m_next) {
        pathIndex++;
        UnitPath *path[1] = {node->m_path};
        if (path[0] != NULL || (path[0] = m_owner->m_world->findPath(node->m_pathId)) != NULL) {
            int count = path[0]->numPoints();
            if (first[0])
                text.Format("LastMoveTime=%d, Nodes={", (unsigned long)m_lastMoveTime);
            for (int i = 0; i < count; i++) {
                text += String("%sN%d.%d=%.10f,%.10f,%.10f", first[0] ? "" : ", ", pathIndex, i, path[0]->getPoint(i)->x,
                               path[0]->getPoint(i)->y, path[0]->getPoint(i)->z);
                total += path[0]->getPoint(i)->x;
                total += path[0]->getPoint(i)->y;
                total += path[0]->getPoint(i)->z;
                first[0] = false;
            }
            first[0] = false;
        }
    }
    if (!first[0])
        text += "}";
    return (int)((float)(unsigned long)m_lastMoveTime + total);
}

// 0x8aa060
// Its last point, s_noLastPoint for fewer than two (its code lies in
// move_obj.cpp's; group.cpp expands the same).
Vector3 *UnitPath::lastPoint()
{
    if (m_pointCount >= 2)
        return &static_cast<Vector3 *>(m_points)[m_pointCount - 1];
    return &s_noLastPoint;
}

// 0x8aa080
// The height set as the static object sets it; on the ground (+0xe0) when it
// took the height asked for, and never while it is off the map.
float RGE_Moving_Object::setZ(float z)
{
    m_onGround = RGE_Animated_Object::setZ(z) == z;
    if (m_tile == NULL)
        m_onGround = 0;
    return m_z;
}

// 0x8aa0d0
// +0xf6 set to 15 for a master of creatable type 1, else 2.
void RGE_Moving_Object::resetPathRetries()
{
    m_pathRetriesLeft = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_creatableType != 1 ? 2 : 15;
}

// 0x8aa0f0
void RGE_Moving_Object::resetMovement()
{
    m_trailDistance = 0;
    m_velocityX = 0;
    m_velocityY = 0;
    m_velocityZ = 0;
    m_facing = 0.0f;
    m_lastTurnTime = 0;
    unk_0xe4 = 0;
    unk_0xe8 = 0;
    unk_0xf0 = -1;
    unk_0xec = -1;
    m_waitingToMove = 0;
    m_waitDelayCount = 0;
    m_pathRetriesLeft = 0;
    freeWaypoints();
    *reinterpret_cast<Vector3 *>(&unk_0x110) = Vector3(1.0f, 0.0f, 0.0f);
    *reinterpret_cast<Vector3 *>(&unk_0x11c) = Vector3(0.0f, 0.0f, -1.0f);
    m_lastX = 0;
    m_lastZ = 0;
    m_lastY = 0;
    if (m_pathData != NULL) {
        delete m_pathData;
        m_pathData = NULL;
    }
    if (m_futurePathData != NULL) {
        delete m_futurePathData;
        m_futurePathData = NULL;
    }
    if (m_movement != NULL) {
        delete m_movement;
        m_movement = NULL;
    }
    m_lastMoveTime = 0;
    m_hasSubstitutePosition = 0;
    m_consecutiveSubstituteCount = 0;
}

// 0x8aa270
void RGE_Moving_Object::clearForLoad(Stream *stream)
{
    resetMovement();
}

// 0x8aa280
int RGE_Moving_Object::updateMovement()
{
    return doIntelligentMovementUpdate();
}

// 0x8aa290
int RGE_Moving_Object::isMoving()
{
    ObjectMovement *motion = m_movement;
    if (motion == NULL)
        return 0;
    return sqrt(motion->m_velocity[0] * motion->m_velocity[0] + motion->m_velocity[1] * motion->m_velocity[1] +
                motion->m_velocity[2] * motion->m_velocity[2]) > 0.0f;
}

// 0x8aa2f0
bool RGE_Moving_Object::hasSpeed()
{
    return m_currentSpeed > 0.0f;
}

// 0x8aa310
float RGE_Moving_Object::getSpeed()
{
    if (m_sprite != NULL) {
        float multiplier = m_sprite->m_speedMultiplier;
        if (multiplier > 0.0)
            return ((RGE_Master_Animated_Object *)m_master)->m_speed * multiplier;
    }
    return ((RGE_Master_Animated_Object *)m_master)->m_speed;
}

// 0x8aa350
// Moved on by a distance along its direction (+0x110) from its place
// (+0x104, both stored x, z, y), unless the distance is below 1e-07 either
// way.
void RGE_Moving_Object::moveForward(float distance)
{
    float magnitude = (float)fabs(distance);
    if (magnitude < 1e-07f)
        return;
    Vector3 place = *reinterpret_cast<Vector3 *>(&m_lastX) + distance * *reinterpret_cast<Vector3 *>(&unk_0x110);
    new_location(place.x, place.z, place.y);
}

// 0x8aa400
void RGE_Moving_Object::setFacing(float facing)
{
    m_facing = facing;
    setFrameFromFacing();
}

// 0x8aa420
// The master's standing sprite for none; the frame then follows the way it
// faces.
void RGE_Moving_Object::new_sprite(RGE_Sprite *sprite)
{
    if (sprite == NULL)
        sprite = m_master->m_standingSprite;
    if (m_sprite != sprite) {
        m_previousSprite = m_sprite;
        RGE_Animated_Object::new_sprite(sprite);
        setFrameFromFacing();
    }
}

// 0x8aa460
// Slot 182: whether its path is a patrol (bit 0 of its path's +0x14).
int RGE_Moving_Object::isPatrolling()
{
    if (m_pathData != NULL && m_pathData->m_path != NULL && (m_pathData->m_path->m_flags & 1) != 0)
        return 1;
    return 0;
}

// 0x8aa480
// Slot 78: whether it could stand at a place: on the map, on ground its
// terrain restriction allows, and nothing in the way there (its radius
// grown by its master's, itself left out).
int RGE_Moving_Object::vfunc_78(float x, float y)
{
    int tileX = (int)x;
    int tileY = (int)y;
    if (tileX < 0 || tileY < 0 || tileX >= g_obstructionManager->m_width || tileY >= g_obstructionManager->m_height)
        return 0;
    unsigned int kinds = g_obstructionManager->getGroundKinds(m_master->m_terrainRestriction, __FILE__, 1309);
    if ((g_obstructionManager->m_tileFlags[tileY][tileX] & (kinds ^ 0xff)) != 0)
        return 0;
    g_obstructionManager->setGrowBounds(1, m_master->m_radiusX);
    g_ignoredObstructionId = m_id;
    g_obstructionManager->setIgnoredObjects(1, &g_ignoredObstructionId, 1);
    g_obstructionManager->findObstructions(x, y, 0.0f, 0.0f, 0x20, &g_foundObstructionCount, g_foundObstructions, 25, -2,
                                   NULL, 0);
    g_obstructionManager->setGrowBounds(0, 0.0f);
    if (g_foundObstructionCount > 0)
        return 0;
    return 1;
}

// 0x8aa5a0
// Slot 77: as slot 78, with the ids given left out of the search (its own
// for none). 0.994: the executable reads the obstruction manager's pointer
// once less (layout only).
int RGE_Moving_Object::canStandAt(float x, float y, int *ignored, int ignoredCount)
{
    int tileX = (int)x;
    int tileY = (int)y;
    if (tileX < 0 || tileY < 0 || tileX >= g_obstructionManager->m_width || tileY >= g_obstructionManager->m_height)
        return 0;
    unsigned int kinds = g_obstructionManager->getGroundKinds(m_master->m_terrainRestriction, __FILE__, 1342);
    if ((g_obstructionManager->m_tileFlags[tileY][tileX] & (kinds ^ 0xff)) != 0)
        return 0;
    g_obstructionManager->setGrowBounds(1, m_master->m_radiusX);
    if (ignored != NULL && ignoredCount > 0) {
        g_obstructionManager->setIgnoredObjects(1, ignored, ignoredCount);
    } else {
        s_standIgnoredId = m_id;
        g_obstructionManager->setIgnoredObjects(1, &s_standIgnoredId, 1);
    }
    g_obstructionManager->findObstructions(x, y, 0.0f, 0.0f, 0x20, &g_foundObstructionCount, g_foundObstructions, 25, -2,
                                   NULL, 0);
    g_obstructionManager->setGrowBounds(0, 0.0f);
    if (g_foundObstructionCount > 0)
        return 0;
    return 1;
}

// 0x8aa6d0
// Slot 172: its current path paused for some seconds (the path search
// waits that long).
void RGE_Moving_Object::pausePath(float seconds)
{
    if (m_pathData != NULL)
        m_pathData->m_pauseTime = seconds;
}

// 0x8aa6f0
// Slot 1: its movement cleared, the animated object's recycling, then a
// random way to face when its sprite turns (as init). 0.966: the sprite's
// angle count read into a register once where the executable reads it
// twice (layout only).
void RGE_Moving_Object::recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    resetMovement();
    RGE_Animated_Object::recycle(master, owner, x, y, z);
    RGE_Sprite *sprite = m_sprite;
    if (sprite != NULL && (sprite->m_sequenceType & 2) && sprite->m_angleCount > 1) {
        int angles = sprite->m_angleCount;
        float facing = (float)(debug_rand(__FILE__, __LINE__) * angles / 0x7fff) * (PI * 2.0f / (float)angles); // :523
        m_facing = facing;
        if (facing < 0.0f) {
            m_facing = facing + PI * 2.0f;
            setFrameFromFacing();
            return;
        }
        if (facing > PI * 2.0f)
            m_facing = facing - PI * 2.0f;
    }
    setFrameFromFacing();
}

// 0x8aa800
void RGE_Moving_Object::freeWaypoints()
{
    if (m_userWaypoints != NULL) {
        delete[] static_cast<Vector3 *>(m_userWaypoints);
        m_userWaypoints = NULL;
    }
    m_userWaypointCount = 0;
    m_userWaypointCapacity = 0;
}

// 0x8aa840
// The ids the path search leaves out emptied.
void clearPathIgnoredIds()
{
    g_pathIgnoredCount = 0;
}

// 0x8aa850
int RGE_Moving_Object::reserveWaypoints(int size)
{
    if (size > 0 && (m_userWaypointCapacity < size || m_userWaypointCapacity < 1)) {
        Vector3 *waypoints = new Vector3[size];
        if (waypoints != NULL) {
            if (m_userWaypoints != NULL) {
                for (int i = 0; i < size; i++) {
                    if (i >= m_userWaypointCount)
                        break;
                    waypoints[i] = static_cast<Vector3 *>(m_userWaypoints)[i];
                }
                delete[] static_cast<Vector3 *>(m_userWaypoints);
            }
            m_userWaypointCapacity = size;
            m_userWaypoints = waypoints;
            return 1;
        }
    }
    return 0;
}

// 0x8aa990
// 0.84: the calls, the arithmetic and the tests are the executable's, in
// its order; its blocks are placed and its frame slots chosen differently
// (layout only). The overlaps tested in the executable's sense (a
// NaN overlap counts as none).
// A place to go to pulled back towards where the object comes from, so as
// to stop short of the still walls, gates and buildings (classes 27, 39,
// 52 and 3) of the obstructions found (g_foundObstructions) its box would
// overlap there: for each the part of the way along x or along y (the
// smaller above 1e-7) by which the boxes overlap is taken off; when that
// leaves no way, the place becomes where it comes from. The count of such
// obstructions met, -1 for none; the place is moved only when it is above
// 0 (or set to where it comes from when that is the same place).
int RGE_Moving_Object::clipToObstructions(const Vector3 *from, Vector3 *to)
{
    Vector3 end = *to;
    int count = -1;
    for (int i = 0; i < g_foundObstructionCount; i++) {
        float left = end.x - m_master->m_radiusX;
        float top = end.z - m_master->m_radiusY;
        float right = m_master->m_radiusX + end.x;
        float bottom = m_master->m_radiusY + end.z;
        RGE_Static_Object *obstacle = g_foundObstructions[i]->m_object;
        if (obstacle == NULL || obstacle->getSpeed() > 0)
            continue;
        RGE_Master_Static_Object *master = obstacle->m_master;
        short objectClass = master->m_objectClass;
        if (objectClass != 27 && objectClass != 39 && objectClass != 52 && objectClass != 3)
            continue;
        float obstacleLeft = obstacle->m_x - master->m_radiusX;
        float obstacleRight = master->m_radiusX + obstacle->m_x;
        float obstacleTop = obstacle->m_y - master->m_radiusY;
        if (count == -1)
            count = 0;
        float obstacleBottom = master->m_radiusY + obstacle->m_y;
        if (i > 0 && (obstacleLeft > right || obstacleTop > bottom || left > obstacleRight || top > obstacleBottom))
            continue;
        Vector3 way = end - *from;
        float length = way.length();
        if (length < 1e-07f) {
            *to = *from;
            return count;
        }
        float overlapX;
        if (obstacle->getPositionVector().x > from->x)
            overlapX = right - obstacleLeft;
        else
            overlapX = obstacleRight - left;
        float overlapY;
        if (obstacle->getPositionVector().z > from->z)
            overlapY = bottom - obstacleTop;
        else
            overlapY = obstacleBottom - top;
        float alongX;
        if (overlapX > 0 && way.x != 0)
            alongX = overlapX * length / fabsf(way.x);
        else
            alongX = 0;
        float alongY;
        if (overlapY > 0 && way.z != 0)
            alongY = overlapY * length / fabsf(way.z);
        else
            alongY = 0;
        float back;
        if (alongX < 1e-07f && alongY < 1e-07f)
            continue;
        if ((alongY > alongX && alongX > 1e-07f) || alongY < 1e-07f)
            back = alongX;
        else if (alongY > 1e-07f)
            back = alongY;
        else
            continue;
        back /= length;
        count++;
        if (back <= 0 || back >= 1) {
            end = *from;
        } else {
            end.x -= back * way.x;
            end.z -= back * way.z;
        }
        if ((*to - end).length() < 1e-07f)
            break;
    }
    if (count > 0)
        *to = end;
    return count;
}

// 0x8aadd0
// The building an annex belongs to, else the object itself (NULL for NULL).
RGE_Static_Object *wholeBuildingOf(RGE_Static_Object *object)
{
    if (object == NULL)
        return NULL;
    if (object->m_type == 'P' && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
        object = static_cast<TRIBE_Building_Object *>(object)->m_headBuilding;
    return object;
}

// 0x8aadf0
// Slot 33: turned by a number of facets of its sprite (at least 8 to a
// turn), the facing kept within a turn (slot 49).
void RGE_Moving_Object::turnByFacets(int steps)
{
    int angles;
    if (m_sprite == NULL || (angles = m_sprite->m_angleCount) < 8)
        angles = 8;
    float facing = (float)steps * (2.0f * PI) / (float)angles + m_facing;
    while (facing < 0.0f)
        facing += 2.0f * PI;
    while (facing >= 2.0f * PI)
        facing -= 2.0f * PI;
    setFacing(facing);
}

// 0x8aae90
// Same 0.992: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
// The animated object's, then its own members: its velocity, facing and
// times, the paths it leads on to (+0x128, their count, then the last
// first), whether it has a path (+0x12c) and the path, whether it has a
// motion (+0x130) and its velocity and acceleration, its vectors, its
// waypoints (+0xfc of them) and the rest.
Result RGE_Moving_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Animated_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_trailDistance, 4));
    RESULT_CHECK(stream->Write(&m_velocityX, 4));
    RESULT_CHECK(stream->Write(&m_velocityY, 4));
    RESULT_CHECK(stream->Write(&m_velocityZ, 4));
    RESULT_CHECK(stream->Write(&m_facing, 4));
    RESULT_CHECK(stream->Write(&m_lastTurnTime, 4));
    RESULT_CHECK(stream->Write(&unk_0xe4, 4));
    RESULT_CHECK(stream->Write(&unk_0xe8, 4));
    RESULT_CHECK(stream->Write(&unk_0xec, 4));
    RESULT_CHECK(stream->Write(&unk_0xf0, 4));
    RESULT_CHECK(stream->Write(&m_waitingToMove, 1));
    RESULT_CHECK(stream->Write(&m_waitDelayCount, 1));
    RESULT_CHECK(stream->Write(&m_onGround, 1));
    int pathCount = 0;
    for (PathData *path = m_pathData; path != NULL; path = path->m_next)
        pathCount++;
    RESULT_CHECK(stream->Write(&pathCount, 4));
    for (int i = 0; i < pathCount; i++) {
        PathData *path = m_pathData;
        for (int j = 0; j < pathCount - i - 1; j++)
            path = path->m_next;
        RESULT_CHECK(path->save(stream));
    }
    int hasPath = m_futurePathData != NULL;
    RESULT_CHECK(stream->Write(&hasPath, 4));
    if (hasPath == 1)
        RESULT_CHECK(m_futurePathData->save(stream));
    int hasMotion = m_movement != NULL;
    RESULT_CHECK(stream->Write(&hasMotion, 4));
    if (hasMotion == 1) {
        Vector3 velocity = m_movement->velocity();
        Vector3 acceleration = m_movement->acceleration();
        RESULT_CHECK(stream->Write(&velocity, 12));
        RESULT_CHECK(stream->Write(&acceleration, 12));
    }
    RESULT_CHECK(stream->Write(&m_lastX, 12));
    RESULT_CHECK(stream->Write(&unk_0x110, 12));
    RESULT_CHECK(stream->Write(&unk_0x11c, 12));
    RESULT_CHECK(stream->Write(&m_lastMoveTime, 4));
    RESULT_CHECK(stream->Write(&m_userWaypointCount, 4));
    for (int i = 0; i < m_userWaypointCount; i++)
        RESULT_CHECK(stream->Write((char *)m_userWaypoints + i * 12, 12));
    RESULT_CHECK(stream->Write(&m_hasSubstitutePosition, 4));
    RESULT_CHECK(stream->Write(m_substitutePosition, 12));
    RESULT_CHECK(stream->Write(&m_consecutiveSubstituteCount, 4));
    RESULT_CHECK(stream->Write(&m_pathRetriesLeft, 1));
    return Result("", 0);
}

// 0x8ab970
void RGE_Moving_Object::setAccelerationVector(const Vector3 &acceleration, const char *file, int line)
{
    if (m_movement == NULL) {
        if (acceleration.length() == 0.0f)
            return;
        m_movement = new ObjectMovement;
        if (m_movement == NULL)
            return;
    }
    m_movement->setAcceleration(acceleration, file, line);
}

// 0x8aba50
int RGE_Moving_Object::setStandingSprite()
{
    if (m_master->m_standingSprite != NULL) {
        new_sprite(m_master->m_standingSprite);
        return 1;
    }
    return 0;
}

// 0x8aba70
// Slot 164: the forward part of its acceleration set (its motion made
// first unless the value is 0), logged with the caller's file and line.
void RGE_Moving_Object::setAccelerationZ(float acceleration, const char *file, int line)
{
    if (m_movement == NULL) {
        if (acceleration == 0.0f)
            return;
        m_movement = new ObjectMovement;
        if (m_movement == NULL)
            return;
    }
    if (g_syncLogger->FUN_0076bc60(0x10))
        g_syncLogger->FUN_008a1140(file, line, 0x10, "setAccelerationZ for objid=%d: %s --> %s", getId(),
                                   String::fromFloat(m_movement->m_acceleration[2]),
                                   String::fromFloat(acceleration));
    m_movement->setAccelerationZ(acceleration, file, line);
}

// 0x8abbb0
// Slot 162: the forward part of its velocity set (m_velocity[2], which the
// motion sets to m_maxVelocityForward; its motion made first unless 0).
void RGE_Moving_Object::setVelocityZ(float speed, const char *file, int line)
{
    if (m_movement == NULL) {
        if (speed == 0.0f)
            return;
        m_movement = new ObjectMovement;
        if (m_movement == NULL)
            return;
    }
    m_movement->setSpeed(speed, file, line);
}

// 0x8abc50
int RGE_Moving_Object::setWalkingSprite()
{
    RGE_Sprite *sprite = static_cast<RGE_Master_Moving_Object *>(m_master)->m_walkingSprite;
    if (sprite != NULL) {
        new_sprite(sprite);
        return 1;
    }
    return 0;
}

// 0x8abc70
void RGE_Moving_Object::faceAlong(Vector3 *forward, Vector3 *up)
{
    RGE_Static_Object::faceAlong(forward, up);
    *reinterpret_cast<Vector3 *>(&unk_0x110) = *forward;
    Vector3 &side = *reinterpret_cast<Vector3 *>(&unk_0x11c);
    side = up->cross(*forward);
    float length = side.length();
    side.x /= length;
    side.y /= length;
    side.z /= length;
}

// 0x8abd50
// Slot 166: moved to a place (x, the height, y), kept as where it last
// moved.
void RGE_Moving_Object::setPositionVector(float *position)
{
    *reinterpret_cast<Vector3 *>(&m_lastX) = *reinterpret_cast<Vector3 *>(position);
    new_location(position[0], position[2], position[1]);
}

// 0x8abda0
int RGE_Moving_Object::setRunningSprite()
{
    RGE_Sprite *sprite = static_cast<RGE_Master_Moving_Object *>(m_master)->m_runningSprite;
    if (sprite != NULL) {
        new_sprite(sprite);
        return 1;
    }
    return 0;
}

// 0x8abdc0
void RGE_Moving_Object::setVelocityVector(const Vector3 &velocity, const char *file, int line)
{
    if (m_movement == NULL) {
        if (velocity.length() == 0.0f)
            return;
        m_movement = new ObjectMovement;
        if (m_movement == NULL)
            return;
    }
    m_movement->setVelocity(velocity, file, line);
}

// 0x8abea0
// Slot 83: the flag at +0xf4 set (the commands set it with an order).
void RGE_Moving_Object::vfunc_83(char flag)
{
    m_waitingToMove = flag;
}

// 0x8abeb0
// Its angle less an eighth of a turn, in the sprite's angles (at least 8),
// rounded; none for a sprite without angles.
void RGE_Moving_Object::setFrameFromFacing()
{
    RGE_Sprite *sprite = m_sprite;
    int angles;
    if (sprite == NULL || (angles = sprite->m_angleCount) < 8)
        angles = 8;
    if (sprite != NULL && sprite->m_angleCount > 0) {
        float frame = (m_facing - 0.7853982f) * (float)angles / (2.0f * PI) + 0.5f;
        if (frame < 0.0f)
            frame += (float)angles;
        setFrame((unsigned char)frame);
        return;
    }
    setFrame(0);
}

// 0x8abf50
// Same 1.000 with the sprite's count read again in the
// branch that takes it.
void RGE_Moving_Object::setFacingFromFrame()
{
    int angles;
    if (m_sprite != NULL && m_sprite->m_angleCount > 8)
        angles = m_sprite->m_angleCount;
    else
        angles = 8;
    if (m_frame >= angles) {
        m_facing = 0.0f;
        return;
    }
    m_facing = (float)(m_frame + 1) * (2.0f * PI / (float)angles);
}

// 0x8abfb0
void RGE_Moving_Object::setVelocity(float x, float y, float z)
{
    m_velocityX = x;
    m_velocityY = y;
    m_velocityZ = z;
}

// 0x8abfe0
Result RGE_Moving_Object::load(Stream *stream, BaseWorld *world)
{
    clearForLoad(stream);
    RESULT_CHECK(RGE_Animated_Object::load(stream, world));
    m_type = 30;
    RESULT_CHECK(stream->Read(&m_trailDistance, 4));
    RESULT_CHECK(stream->Read(&m_velocityX, 4));
    RESULT_CHECK(stream->Read(&m_velocityY, 4));
    RESULT_CHECK(stream->Read(&m_velocityZ, 4));
    RESULT_CHECK(stream->Read(&m_facing, 4));
    RESULT_CHECK(stream->Read(&m_lastTurnTime, 4));
    RESULT_CHECK(stream->Read(&unk_0xe4, 4));
    RESULT_CHECK(stream->Read(&unk_0xe8, 4));
    RESULT_CHECK(stream->Read(&unk_0xec, 4));
    RESULT_CHECK(stream->Read(&unk_0xf0, 4));
    RESULT_CHECK(stream->Read(&m_waitingToMove, 1));
    RESULT_CHECK(stream->Read(&m_waitDelayCount, 1));
    if (g_readVersion >= 9.58f)
        RESULT_CHECK(stream->Read(&m_onGround, 1));
    int pathCount;
    RESULT_CHECK(stream->Read(&pathCount, 4));
    PathData *paths = NULL;
    for (int i = 0; i < pathCount; i++) {
        PathData *path = new PathData;
        RESULT_CHECK(path->load(stream));
        path->m_next = paths;
        paths = path;
    }
    m_pathData = paths;
    if (g_readVersion >= 10.1f) {
        int hasPath;
        RESULT_CHECK(stream->Read(&hasPath, 4));
        if (hasPath == 1) {
            m_futurePathData = new PathData;
            RESULT_CHECK(m_futurePathData->load(stream));
        }
    }
    int hasMotion;
    RESULT_CHECK(stream->Read(&hasMotion, 4));
    Vector3 vector;
    if (hasMotion == 1) {
        m_movement = new ObjectMovement;
        RESULT_CHECK(stream->Read(&vector, 12));
        m_movement->setVelocity(vector, __FILE__, 622);
        RESULT_CHECK(stream->Read(&vector, 12));
        m_movement->setAcceleration(vector, __FILE__, 624);
    }
    RESULT_CHECK(stream->Read(&m_lastX, 12));
    RESULT_CHECK(stream->Read(&unk_0x110, 12));
    RESULT_CHECK(stream->Read(&unk_0x11c, 12));
    RESULT_CHECK(stream->Read(&m_lastMoveTime, 4));
    int waypointCount;
    RESULT_CHECK(stream->Read(&waypointCount, 4));
    if (waypointCount > 0) {
        if (!reserveWaypoints(waypointCount))
            return Result("", 0, "Failed to resize waypoints array");
        for (int i = 0; i < waypointCount; i++) {
            RESULT_CHECK(stream->Read(&vector, 12));
            ((Vector3 *)m_userWaypoints)[i] = vector;
        }
    }
    m_userWaypointCount = waypointCount;
    if (g_readVersion >= 10.05f) {
        RESULT_CHECK(stream->Read(&m_hasSubstitutePosition, 4));
        RESULT_CHECK(stream->Read(m_substitutePosition, 12));
        if (g_readVersion >= 10.06f) {
            RESULT_CHECK(stream->Read(&m_consecutiveSubstituteCount, 4));
        } else {
            m_consecutiveSubstituteCount = 0;
        }
    } else {
        m_hasSubstitutePosition = 0;
        m_consecutiveSubstituteCount = 0;
    }
    if (g_readVersion == 10.64f) {
        int unused;
        RESULT_CHECK(stream->Read(&unused, 4));
    }
    if (g_readVersion >= 12.1f)
        RESULT_CHECK(stream->Read(&m_pathRetriesLeft, 1));
    return Result("", 0);
}

// 0x8acba0
int RGE_Moving_Object::init(RGE_Master_Moving_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    resetMovement();
    RGE_Animated_Object::init(master, owner, x, y, z);
    RGE_Sprite *sprite = m_sprite;
    m_type = 30;
    if (sprite != NULL && (sprite->m_sequenceType & 2) && sprite->m_angleCount > 1) {
        short angles = sprite->m_angleCount;
        float facing = (float)(debug_rand(__FILE__, __LINE__) * angles / 0x7fff) * (PI * 2.0f / (float)angles); // :550
        m_facing = facing;
        if (facing < 0.0f) {
            m_facing = facing + PI * 2.0f;
            setFrameFromFacing();
            return 1;
        }
        if (facing > PI * 2.0f)
            m_facing = facing - PI * 2.0f;
    }
    setFrameFromFacing();
    return 1;
}

// 0x8accc0
// When it heads for the last point of its path: the way there from where it
// last moved checked for obstructions (its radius halved; itself and its
// annexes left out) and, when still walls, gates or buildings stand in the
// way, the last point pulled back short of them (clipToObstructions). When
// nothing of the way is left, whether the point is no nearer any of them
// than where it stands; else 1. The target is not read.
bool RGE_Moving_Object::clipLastWaypoint(RGE_Static_Object *target)
{
    if (passesMoveCheck(1) && m_pathData->m_waypoint == m_pathData->m_path->m_pointCount - 1
        && m_master->m_objectClass != 4 && m_master->m_objectClass != 43) {
        clearPathIgnoredIds();
        addPathIgnoredObject(this);
        findObstructionsBetween(this, reinterpret_cast<Vector3 *>(&m_lastX),
                                m_pathData->m_path->getPoint(m_pathData->m_waypoint), g_pathIgnoredIds,
                                g_pathIgnoredCount, 0, 0.5f);
        if (g_foundObstructionCount > 0) {
            Vector3 goal = *m_pathData->m_path->getPoint(m_pathData->m_waypoint);
            Vector3 from = *reinterpret_cast<Vector3 *>(&m_lastX);
            if (clipToObstructions(&from, &goal) > 0) {
                Vector3 way = goal - from;
                if (way.length() < 1e-07f) {
                    Vector3 point = *m_pathData->m_path->getPoint(m_pathData->m_waypoint);
                    bool clear = true;
                    for (int i = 0; i < g_foundObstructionCount; i++) {
                        if (!clear)
                            break;
                        RGE_Static_Object *obstacle = g_foundObstructions[i]->m_object;
                        if (obstacle != NULL) {
                            float pointDistance = obstacle->distance_squared_to_place(point.x, point.z, 0);
                            if (g_foundObstructions[i]->m_object->distance_squared_to_place(from.x, from.z,
                                                                                            0) > pointDistance)
                                clear = false;
                        }
                    }
                    return clear;
                }
                m_pathData->m_path->truncate(m_pathData->m_waypoint);
                m_pathData->m_path->appendPoint(goal);
                m_pathData->m_path->computeLength();
            }
        }
    }
    return true;
}

// 0x8acf20
// A path's points that can be left out dropped: from each kept point, the
// one after the next is tried; when nothing stands in the way of the line
// to it (moving objects only when listed; the object left out, its radius
// grown by its master's) the point between is taken out, else both move
// on. The tiles of ground the object may not cross are marked meanwhile.
void straightenPath(RGE_Static_Object *object, UnitPath *path)
{
    static int s_ownId;                 // 0xde1da0
    if (object == NULL || path == NULL || path->m_pointCount <= 2)
        return;
    s_ownId = object->m_id;
    g_obstructionManager->setIgnoredObjects(1, &s_ownId, 1);
    g_obstructionManager->setGrowBounds(1, object->m_master->m_radiusX);
    unsigned int groundKinds = g_obstructionManager->getGroundKinds(object->m_master->m_terrainRestriction, __FILE__, 312);
    int from = 0;
    for (int to = 2; to < path->m_pointCount;) {
        g_obstructionManager->markTilesOnLine(path->getPoint(from)->x, path->getPoint(from)->z, path->getPoint(to)->x,
                                      path->getPoint(to)->z, groundKinds);
        if (g_obstructionManager->lineBlocked(path->getPoint(from)->x, path->getPoint(from)->z, path->getPoint(to)->x,
                                      path->getPoint(to)->z, 0x40, -2, NULL, 0) == 1) {
            to++;
            from++;
        } else {
            path->removePoint(from + 1);
        }
    }
    g_obstructionManager->setGrowBounds(0, 0.0f);
    g_obstructionManager->unmarkTiles();
}

// 0x8ad0f0
// The dead object of a moving kind (master type 30 and above) faces the way
// it did.
RGE_Static_Object *RGE_Moving_Object::makeDeadObject()
{
    RGE_Static_Object *dead = RGE_Animated_Object::makeDeadObject();
    if (dead != NULL && dead->m_master->m_masterType >= 30)
        dead->setFacing(m_facing);
    return dead;
}

// 0x8ad130
// Slot 155: stops moving, and its path reset.
void RGE_Moving_Object::stopAndResetPath()
{
    stopMoving(__FILE__, __LINE__); // :2731
    if (m_pathData != NULL)
        m_pathData->reset();
}

// 0x8ad160
// Stops moving: slots 162 and 164 told 0 with the file and line that ask,
// slot 83 told 0, and its numbers cleared.
void RGE_Moving_Object::stopMoving(const char *file, int line)
{
    setVelocityZ(0.0f, file, line);
    setAccelerationZ(0.0f, file, line);
    vfunc_83(0);
    clearNumbers();
}

// 0x8ad1b0
void RGE_Moving_Object::clearCurrentSpeed()
{
    m_currentSpeed = 0.0f;
}

// 0x8ad1c0
// Slot 181: where it gets to in a time step facing a way: its place moved
// along the way by its speed (+0x130's third part, sped up by the
// acceleration over the step and held to the speed on its tile's terrain,
// slot 175, when above it or not above 0); its place without movement.
// Returned by value through the hidden pointer, as the base's slot is; two
// returns of different objects keep the compiler from building the sum in
// place, so it is copied out as the executable does. The velocity is held in
// a one-element array, which puts it under the stack cookie as the
// executable has it. 0.925: what is left is the frame's slots and when ebx
// and the parameters are saved (layout only; two attempts).
Vector3 RGE_Moving_Object::calculateNewPosition(Vector3 *orientation, float seconds)
{
    Vector3 *position = reinterpret_cast<Vector3 *>(&m_lastX);
    if (m_movement == NULL)
        return *position;
    Vector3 velocity[1] = {m_movement->velocity() + seconds * m_movement->acceleration()};
    float speed = getSpeedOnTerrain(m_owner->m_world->m_map->m_tileRows[(int)position->z][(int)position->x].m_terrain);
    if (velocity[0].z > speed || velocity[0].z <= 0.0f)
        velocity[0].z = speed;
    Vector3 newPosition = *position + seconds * velocity[0].z * *orientation;
    return newPosition;
}

// 0x8ad300
// Before it moves, a master with a tracking object leaves one behind it:
// mode 1 one where it stands, mode 2 one every `density` of the way, spread
// along it (what is left over kept for the next move; when none is left,
// the way is added to what was kept, kept included, as the executable has
// it). An object with a speed is kept off the map's edges by its size (the
// height checked against the map's width too, as the executable has it).
// After it moves, its terrain restriction's graphics of passing are left:
// on the ground and on the same terrain its walking one (once a tile of the
// replication), on another terrain the new one's entering one where it is,
// and the old one's where it was (when the old one has a leaving one, its
// entering one: TODO(decomp): the executable tests +0x0 and draws +0x4);
// leaving the ground, the old one's leaving one; and on landing, the
// terrain's entering one. Its last place and the time are kept when it has
// moved.
// What is left of the difference is the frame's slots and registers (the
// executable keeps the restriction's index and the new terrain's entry in
// locals): layout only.
float RGE_Moving_Object::new_location(float x, float y, float z)
{
    RGE_Master_Moving_Object *master = (RGE_Master_Moving_Object *)m_master;
    unsigned char trackingMode = master->m_trackingMode;
    if (trackingMode != 0 && m_tile != NULL && master->m_trackingObjectId != -1) {
        RGE_Master_Static_Object *tracking = m_owner->m_masterObjects[master->m_trackingObjectId];
        if (tracking != NULL) {
            switch (trackingMode) {
            case 1:
                m_owner->m_world->m_particleSystem->addParticle(tracking->m_standingSprite, m_x, m_y, m_z, m_frame, 0, -1,
                                                         -1);
                break;
            case 2: {
                float dx = x - m_x;
                float dy = y - m_y;
                float dz = z - m_z;
                float distance = m_trailDistance + sqrt(dy * dy + dx * dx + dz * dz);
                short count = (short)(distance / ((RGE_Master_Moving_Object *)m_master)->m_trackingDensity);
                if (count > 0) {
                    float stepX = dx / (float)count;
                    float stepY = dy / (float)count;
                    float stepZ = dz / (float)count;
                    float trackX = m_x;
                    float trackY = m_y;
                    float trackZ = m_z;
                    for (short i = 0; i < count; i++) {
                        m_owner->m_world->m_particleSystem->addParticle(tracking->m_standingSprite, trackX, trackY, trackZ,
                                                                 m_frame, 0, -1, -1);
                        trackX += stepX;
                        trackY += stepY;
                        trackZ += stepZ;
                    }
                    m_trailDistance =
                        distance - (float)count * ((RGE_Master_Moving_Object *)m_master)->m_trackingDensity;
                } else {
                    m_trailDistance += distance;
                }
                break;
            }
            }
        }
    }

    RGE_Tile *oldTile = m_tile;
    float oldX = m_x;
    char wasOnGround = m_onGround;
    float oldY = m_y;
    float oldZ = m_z;
    if (getSpeed() > 0.0000001f) {
        float radiusX = m_master->m_radiusX;
        if (x < radiusX + 0.01f) {
            x = radiusX + 0.01f;
        } else {
            int width = m_owner->m_world->m_map->m_width;
            if (x > (float)width - (radiusX + 0.01f))
                x = (float)width - radiusX - 0.01f;
        }
        float radiusY = m_master->m_radiusY;
        if (y < radiusY + 0.01f) {
            y = radiusY + 0.01f;
        } else {
            int width = m_owner->m_world->m_map->m_width;
            if (y > (float)width - (radiusY + 0.01f))
                y = (float)width - radiusY - 0.01f;
        }
    }
    float result = RGE_Animated_Object::new_location(x, y, z);

    short restriction = m_master->m_terrainRestriction;
    if (restriction >= 0) {
        BaseWorld *world = m_owner->m_world;
        if (restriction < (short)world->m_terrainRestrictions.size() && m_tile != NULL) {
            unsigned char terrain = m_tile->m_terrain;
            if (terrain < (short)world->m_terrainCount) {
                std::vector<TerrainPassGraphic> *passGraphics = &world->m_terrainPassGraphics[0];
                unsigned char oldTerrain;
                if (oldTile == NULL || (oldTerrain = oldTile->m_terrain) >= (short)world->m_terrainCount)
                    oldTerrain = 0xff;
                if (wasOnGround && oldTerrain != 0xff && world->m_particleSystem != NULL) {
                    TerrainPassGraphic *graphics = &passGraphics[restriction][0];
                    if (m_onGround) {
                        TerrainPassGraphic *now = &graphics[terrain];
                        if (oldTerrain != terrain) {
                            int enterSprite = now->m_enterSprite;
                            if (enterSprite > 0) {
                                world->m_particleSystem->addParticle(world->m_sprites[enterSprite].pointer, m_x, m_y, m_z,
                                                              m_frame, 8, -1, -1);
                                graphics = &passGraphics[restriction][0];
                            }
                            if (graphics[oldTerrain].m_exitSprite > 0) {
                                BaseWorld *ownerWorld = m_owner->m_world;
                                ownerWorld->m_particleSystem->addParticle(
                                    ownerWorld->m_sprites[graphics[oldTerrain].m_enterSprite].pointer, oldX, oldY,
                                    oldZ, m_frame, 8, -1, -1);
                            }
                        } else {
                            int walkSprite = now->m_walkSprite;
                            if (walkSprite > 0) {
                                float replication = (float)now->m_replicationAmount;
                                if ((int)(m_x * replication) != (int)(replication * oldX) ||
                                    (int)(m_y * replication) != (int)(replication * oldY))
                                    world->m_particleSystem->addParticle(world->m_sprites[walkSprite].pointer, m_x, m_y, m_z,
                                                                  m_frame, 0, -1, 8);
                            }
                        }
                    } else {
                        int exitSprite = graphics[oldTerrain].m_exitSprite;
                        if (exitSprite > 0)
                            world->m_particleSystem->addParticle(world->m_sprites[exitSprite].pointer, oldX, oldY, oldZ,
                                                          m_frame, 8, -1, -1);
                    }
                } else if (m_onGround && oldTile != NULL && world->m_particleSystem != NULL) {
                    int enterSprite = passGraphics[restriction][terrain].m_enterSprite;
                    if (enterSprite > 0)
                        world->m_particleSystem->addParticle(world->m_sprites[enterSprite].pointer, m_x, m_y, m_z, m_frame,
                                                      8, -1, -1);
                }
            }
        }
    }

    if (fabs(m_x - m_lastX) > 0.0000001f || fabs(m_y - m_lastY) > 0.0000001f ||
        fabs(m_z - m_lastZ) > 0.0000001f) {
        m_lastMoveTime = m_owner->m_world->m_worldTime;
        m_lastX = m_x;
        m_lastZ = m_z;
        m_lastY = m_y;
    }
    return result;
}

// 0x8ada00
// A change of master: the static object's, its motion cleared, and its
// sprite's frame set from the way it faces.
void RGE_Moving_Object::changeMaster(RGE_Master_Static_Object *master)
{
    RGE_Animated_Object::changeMaster(master);
    m_velocityX = 0;
    m_velocityY = 0;
    m_velocityZ = 0;
    unk_0xe4 = 0;
    m_lastTurnTime = 0;
    setFrameFromFacing();
}

// 0x8ada50
// Whether the unit may stand on a tile (at its middle, nothing of its own
// in the way, by the master's slot 9) and reach it from where it last was.
char RGE_Moving_Object::isTileFree(int x, int y)
{
    // TODO(decomp): the edge tests can never fail (a number below 0 and at
    // or past the map's size at once); kept as the executable has them.
    if (x < 0 && x >= m_owner->m_world->m_map->m_width)
        return 0;
    if (y < 0 && y >= m_owner->m_world->m_map->m_height)
        return 0;
    if (m_master->checkPlacement(m_owner, (float)x + 0.5f, (float)y + 0.5f, NULL, 0, 0, 0, 0, 0, 1, this, 1))
        return 0;
    return (char)canReachPlace(this, -1, *reinterpret_cast<Vector3 *>(&m_lastX),
                               Vector3((float)x + 0.5f, 0.0f, (float)y + 0.5f), 0.0f, NULL, -1, -1, 1, 0, 0);
}

// 0x8adb60
// The turn's step is a facet of its sprite (at least 8 to a turn); the
// time is the world's, in seconds.
char RGE_Moving_Object::turnToward(RGE_Static_Object *target, float x, float y)
{
    int angles;
    if (m_sprite == NULL || (angles = m_sprite->m_angleCount) < 8)
        angles = 8;
    float facets = facetsToward(target, x, y);
    if (!(facets <= 0.5f) || !(facets >= -0.5f)) {
        float rotationSpeed = static_cast<RGE_Master_Moving_Object *>(m_master)->m_rotationSpeed;
        if (rotationSpeed == 0.0f) {
            float facing = 2.0f * PI / (float)angles * facets + m_facing;
            m_facing = facing;
            if (facing < 0.0f) {
                m_facing = 2.0f * PI + facing;
                setFrameFromFacing();
                return 1;
            }
            if (facing > 2.0f * PI)
                m_facing = facing - 2.0f * PI;
            setFrameFromFacing();
            return 1;
        }
        float now = (float)m_owner->m_world->m_worldTime / 1000.0f;
        if (rotationSpeed > now - m_lastTurnTime)
            return 0;
        float facing;
        if (facets < 0.0f)
            facing = m_facing - 2.0f * PI / (float)angles;
        else
            facing = m_facing + 2.0f * PI / (float)angles;
        m_facing = facing;
        if (facing < 0.0f)
            m_facing = 2.0f * PI + facing;
        else if (facing > 2.0f * PI)
            m_facing = facing - 2.0f * PI;
        setFrameFromFacing();
        m_lastTurnTime = now;
        facets = facetsToward(target, x, y);
        if (!(facets <= 0.5f) || !(facets >= -0.5f))
            return 0;
    }
    return 1;
}

// 0x8add80
// An object with a velocity is moved by it over the world's time step, and
// its speed is the velocity's length (none without one); a position left at
// +0x13c is moved to (and counted at +0x148, cleared otherwise); then the
// animated object's update.
unsigned char RGE_Moving_Object::update()
{
    if (m_movement != NULL) {
        m_movement->move(this, m_owner->m_world->getWorldTimeDeltaSeconds());
        ObjectMovement *motion = m_movement;
        m_currentSpeed = sqrt(motion->m_velocity[0] * motion->m_velocity[0] +
                              motion->m_velocity[1] * motion->m_velocity[1] +
                              motion->m_velocity[2] * motion->m_velocity[2]);
        if (m_hasSubstitutePosition == 1) {
            setPositionVector(m_substitutePosition);
            m_consecutiveSubstituteCount++;
            m_hasSubstitutePosition = 0;
            return RGE_Animated_Object::update();
        }
        m_consecutiveSubstituteCount = 0;
        return RGE_Animated_Object::update();
    }
    m_currentSpeed = 0;
    return RGE_Animated_Object::update();
}

// 0x8ade60
// The obstruction manager told whether it moves (its record's flags 0x10)
// or stands (0).
void RGE_Moving_Object::updateObstructionFlags()
{
    if (isMoving() == 1)
        g_obstructionManager->setRecordFlags(this, 0x10);
    else
        g_obstructionManager->setRecordFlags(this, 0);
}

// 0x8ade90
// Slot 126: one of the waypoints it was given (+0xf8, +0xfc of them), NULL
// out of range.
Vector3 *RGE_Moving_Object::getWaypoint(int index)
{
    if (index >= 0 && index < m_userWaypointCount)
        return &static_cast<Vector3 *>(m_userWaypoints)[index];
    return NULL;
}

// 0x8adec0
// The calls, their arguments and the tests
// are the executable's, in its order; the executable keeps the result
// (always 1 where it is returned) in a frame byte stored at the start and
// read back at each exit, which this build folds to a constant unless the
// byte is volatile (a one-element array: 0.90). 1.000 with
// the first leg's flag set inside its test (`clear = true` under `i == 0`)
// rather than as the test's value (boolscan: the executable has no sete).
// Each leg of a path checked for obstructions (its radius by 0.3; itself
// and its annexes left out): at the first leg where still walls, gates or
// buildings stand in the way, the path is cut there, ending short of them
// (clipToObstructions); when nothing of the leg is left, the path is cut at
// the leg's start, or emptied (0) when that is its first point, unless the
// first leg's start lies no nearer any of them than its own path's point.
// 1 otherwise.
char RGE_Moving_Object::clipPathToObstructions(UnitPath *path)
{
    volatile char result = 1;
    if (!passesMoveCheck(1) || path->m_pointCount < 2 || m_master->m_objectClass == 4)
        return result;
    clearPathIgnoredIds();
    addPathIgnoredObject(this);
    for (int i = 0; i < path->m_pointCount - 1;) {
        int next = i + 1;
        findObstructionsBetween(this, path->getPoint(i), path->getPoint(next), g_pathIgnoredIds, g_pathIgnoredCount,
                                0, 0.3f);
        Vector3 to = *path->getPoint(next);
        Vector3 from = *path->getPoint(i);
        if (g_foundObstructionCount > 0 && clipToObstructions(&from, &to) > 0) {
            Vector3 way = to - from;
            if (way.length() < 1e-07f) {
                bool clear = false;
                if (i == 0) {
                    clear = true;
                    Vector3 point = *m_pathData->m_path->getPoint(m_pathData->m_waypoint);
                    for (int j = 0; j < g_foundObstructionCount; j++) {
                        if (!clear)
                            break;
                        RGE_Static_Object *obstacle = g_foundObstructions[j]->m_object;
                        if (obstacle != NULL) {
                            float pointDistance = obstacle->distance_squared_to_place(point.x, point.z, 0);
                            if (g_foundObstructions[j]->m_object->distance_squared_to_place(from.x, from.z, 0)
                                > pointDistance)
                                clear = false;
                        }
                    }
                }
                if (!clear) {
                    if (next == 1) {
                        path->m_pointCount = 0;
                        path->computeLength();
                        return 0;
                    }
                    path->truncate(next);
                    path->computeLength();
                    return result;
                }
            } else {
                path->truncate(next);
                path->appendPoint(to);
                path->computeLength();
                return result;
            }
        }
        i = next;
    }
    return result;
}

// 0x8ae170
char RGE_Moving_Object::vfunc_84()
{
    int state = getActionState();
    if (state == 6 || state == 7)
        return 0;
    return (char)m_waitingToMove;
}

// 0x8ae1a0
// Slot 167: turned by a yaw about the world's up: the way it faces and its
// side turned (and made of length 1 again), the frame of its sprite
// following (slot 156), its facing from the frame.
void RGE_Moving_Object::turnByYaw(float yaw)
{
    BMatrix rotation;
    rotation.setRotation(yaw, g_worldUp);
    Vector3 &forward = *reinterpret_cast<Vector3 *>(&unk_0x110);
    forward = rotation.transform(forward);
    Vector3 &side = *reinterpret_cast<Vector3 *>(&unk_0x11c);
    side = rotation.transform(side);
    float length = forward.length();
    forward.x /= length;
    forward.y /= length;
    forward.z /= length;
    length = side.length();
    side.x /= length;
    side.y /= length;
    side.z /= length;
    faceAlong(&forward, &g_worldUp);
    setFacingFromFrame();
}
