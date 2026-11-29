// motion.cpp: see motion.h. Written: the rotation the group's formation
// turns by (BMatrix, in front of BMotion's code), the constructor, the
// destructor, slots 6 (the orientation), 8, 10, 11, 13, 15, 17, 19, 21,
// 23 (the velocity's and acceleration's setters), 26, 28, 29, 30, 31, 32,
// 33, 34, 36, 37, 38 and 39 (the save and the load), the group's step along its paths (updateMovement),
// the moves along its directions, the path it follows
// and whether it reached its end, and the angle it turns by
// (calculateYawAngle); every other slot is not reconstructed yet.

#include "motion.h"

#include <float.h>
#include <math.h>

#include "Decomp/Placeholders.h"
#include "engine/strings/strings.h"
#include "game/game.h"
#include "x87.h"
#include "game/world/worldplayerbase.h"
#include "group.h"
#include "m_s_obj.h"
#include "move_obj.h"
#include "obstructionmanager.h"
#include "stat_obj.h"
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

// 0x7f1780
Vector3 BMatrix::transform(const Vector3 &vector) const
{
    Vector3 result;
    result.x = m[1] * vector.y + m[0] * vector.x + m[2] * vector.z;
    result.y = m[4] * vector.x + m[5] * vector.y + m[6] * vector.z;
    result.z = m[8] * vector.x + m[9] * vector.y + m[10] * vector.z;
    return result;
}

// 0x7f1870
void BMatrix::setIdentity()
{
    m[0] = 1.0f;
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 1.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = 1.0f;
    m[11] = 0.0f;
}

// 0x7f18d0
// The rotation of an angle about an axis (Rodrigues' formula).
// 0.832: the calls, the products and the stores are the executable's; it
// keeps the cosine and 1 less it in the frame and schedules the products
// in another order (layout only).
void BMatrix::setRotation(float angle, const Vector3 &axis)
{
    float c = (float)cos(angle);
    float t = 1.0f - c;
    float s = (float)sin(angle);
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[0] = x * x * t + c;
    m[1] = y * x * t - z * s;
    m[2] = z * x * t + y * s;
    m[4] = z * s + y * x * t;
    m[5] = y * y * t + c;
    m[6] = z * y * t - x * s;
    m[8] = z * x * t - y * s;
    m[9] = z * y * t + x * s;
    m[10] = z * z * t + c;
}

// 0x7f2720
// A new path of its own, then facing along x with y up, as its start.
BMotion::BMotion()
    : m_position(), m_newPosition(), m_velocitySide(0), m_velocityUp(0),
      m_velocityForward(0), m_accelerationSide(0), m_accelerationUp(0), m_accelerationForward(0), m_angularVelocitySide(0), m_angularVelocityUp(0), m_angularVelocityForward(0), m_angularAccelerationSide(0),
      m_angularAccelerationUp(0), m_angularAccelerationForward(0), m_turnRadius(0.0f), m_turnSpeed(FLT_MAX), m_maxYawPerSecondMoving(FLT_MAX), m_turnTime(0),
      m_maxYawPerSecond(FLT_MAX), m_path(NULL), m_flags(0), m_maxVelocityForward(0), m_pathingWaitCount(0), m_leader(NULL)
{
    m_path = new PathData();
    setOrientation(Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), 1);
    m_flags |= 2;
}

// 0x7f2960, 0x7f2990 (deleting)
BMotion::~BMotion() noexcept(false)
{
    delete m_path;
}

// 0x7f29c0
int BMotion::directionTo(Vector3 *from, Vector3 *to, Vector3 *direction)
{
    Vector3 offset = *to - *from;
    *direction = offset;
    direction->y = 0.0f;
    float length = direction->length();
    direction->x /= length;
    direction->y /= length;
    direction->z /= length;
    return 1;
}

// 0x7f2a80
float BMotion::integrate(float value, float rate, float seconds, Vector3 *position)
{
    float result = value + X87(rate) * seconds; // x87: one rounding (flds, fmuls, fadds, fstps)
    return result;
}

// 0x7f2aa0
int BMotion::waypointReached(const Vector3 *waypoint, const Vector3 *position, const Vector3 *newPosition,
                             BUnitGroup *group)
{
    Vector3 toWaypoint = *waypoint - *position;
    Vector3 left = *waypoint - *newPosition;
    Vector3 moved = *newPosition - *position;
    toWaypoint.y = 0.0f;
    left.y = 0.0f;
    float distance = toWaypoint.length();
    float leftDistance = left.length();
    float movedDistance = moved.length();
    if (movedDistance > distance) {
        if (leftDistance > distance || movedDistance < 0.1f)
            return 2;
        return 1;
    }
    return 0;
}

// 0x7f2bf0
Vector3 BMotion::stepFrom(Vector3 *from, Vector3 *direction, float seconds)
{
    float velocity = integrate(m_velocityForward, m_accelerationForward, seconds, from);
    return *from + velocity * seconds * *direction;
}

// 0x7f2c60
// The angle between the two ways, cut to the turn of a time step when
// asked, its sign from the cross product's y (log category 16, as from the
// caller's file and line).
// 0.911: this build copies the file's pointer into a frame slot and pushes
// it from there; the calls, tests and stores match (layout only).
float BMotion::calculateYawAngle(const Vector3 &forward, const Vector3 &direction, float timeStep, int limit,
                                 const char *file, int line)
{
    float yawAngle = direction.angleTo(forward);
    float maxYaw = m_maxYawPerSecondMoving * timeStep;
    if (m_maxYawPerSecondMoving > 1.0f && timeStep == FLT_MAX && g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_007f2550(file, line, 16,
                                   "FLOAT OVERFLOW WARNING: BMotion::calculateYawAngle - mMaximumYawPerSecondMoving "
                                   "is %s, maxYaw becomes %s",
                                   String::fromFloat(m_maxYawPerSecondMoving), String::fromFloat(maxYaw));
    if (limit == 1 && maxYaw <= yawAngle)
        yawAngle = maxYaw;
    Vector3 cross = direction.cross(forward);
    if (cross.y > 0.0f)
        yawAngle = -yawAngle;
    if (g_syncLogger->FUN_0076bc60(16))
        g_syncLogger->FUN_007666e0(file, line, 16, "  -- returning yawAngle of %s", String::fromFloat(yawAngle));
    return yawAngle;
}

// 0x7f2e20
UnitPath *BMotion::getCurrentPath()
{
    if (m_path != NULL) {
        PathData *last = m_path->lastNode();
        if (last != NULL) {
            if (last->m_path != NULL)
                return last->m_path;
            if (last->m_pathId != -1)
                return g_game->world->findPath(last->m_pathId);
        }
    }
    return NULL;
}

// 0x7f2e60
int BMotion::isMoving()
{
    return (float)sqrt(m_velocitySide * m_velocitySide + m_velocityUp * m_velocityUp +
                       m_velocityForward * m_velocityForward) > 0.0f;
}

// 0x7f2ec0
int BMotion::isPathPending()
{
    if (m_path == NULL)
        return 0;
    if (m_path->m_state == 1 || m_path->m_state == 2)
        return 1;
    return 0;
}

// 0x7f2ee0
// Slot 39: what slot 38 wrote, in its order. Its paths are made anew, each
// read one put in front of the ones before it (the save wrote the last
// first), and +0xa8 set to the first without the old ones let go; +0xb4 is
// 0 before 10.6.
// TODO(decomp): a path whose read fails is not deleted, as in the
// executable.
Result BMotion::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_position, 0x30));
    RESULT_CHECK(stream->Read(&m_newPosition, 0x30));
    RESULT_CHECK(stream->Read(&m_velocitySide, 12));
    RESULT_CHECK(stream->Read(&m_accelerationSide, 12));
    RESULT_CHECK(stream->Read(&m_angularVelocitySide, 12));
    RESULT_CHECK(stream->Read(&m_angularAccelerationSide, 12));
    RESULT_CHECK(stream->Read(&m_turnRadius, 4));
    RESULT_CHECK(stream->Read(&m_turnSpeed, 4));
    RESULT_CHECK(stream->Read(&m_maxYawPerSecondMoving, 4));
    RESULT_CHECK(stream->Read(&m_turnTime, 4));
    RESULT_CHECK(stream->Read(&m_maxYawPerSecond, 4));
    PathData *first = NULL;
    int pathCount;
    RESULT_CHECK(stream->Read(&pathCount, 4));
    for (int i = 0; i < pathCount; i++) {
        PathData *path = new PathData;
        RESULT_CHECK(path->load(stream));
        path->m_next = first;
        first = path;
    }
    m_path = first;
    RESULT_CHECK(stream->Read(&m_flags, 4));
    RESULT_CHECK(stream->Read(&m_maxVelocityForward, 4));
    if (g_readVersion >= 10.6f) {
        RESULT_CHECK(stream->Read(&m_pathingWaitCount, 4));
    } else {
        m_pathingWaitCount = 0;
    }
    return Result("", 0);
}

// 0x7f34d0, 0x7f3560, 0x7f35f0: 0.952 each; the executable adds the new
// place's part to the move's, this build the move's to the place's (the
// same sums; two attempts, layout only).

// 0x7f34d0
void BMotion::moveForward(float distance)
{
    float size = (float)fabs(distance);
    if (size > 1e-7f) {
        m_newPosition += distance * m_direction;
        setFlag(0, 1);
    }
}

// 0x7f3560
void BMotion::moveSideways(float distance)
{
    float size = (float)fabs(distance);
    if (size > 1e-7f) {
        m_newPosition += distance * m_side;
        setFlag(0, 1);
    }
}

// 0x7f35f0
void BMotion::moveUp(float distance)
{
    float size = (float)fabs(distance);
    if (size > 1e-7f) {
        m_newPosition += distance * m_up;
        setFlag(0, 1);
    }
}

// 0x7f3680
int BMotion::isAtPathEnd()
{
    if (m_path != NULL) {
        PathData *last = m_path->lastNode();
        if (last != NULL) {
            UnitPath *path = last->m_path;
            if (path == NULL) {
                path = g_game->world->findPath(last->m_pathId);
                if (path == NULL)
                    return 0;
            }
            if (last->m_waypoint >= path->m_pointCount - 1)
                return 1;
        }
    }
    return 0;
}

// 0x7f36d0
// 0.951: the executable tests the next node again at the loop's foot
// (layout only).
void BMotion::FUN_007f36d0()
{
    PathData *node = m_path;
    if (node != NULL && node->m_next != NULL) {
        PathData *next;
        while (node->m_waypointLevel != 2 && (next = node->m_next) != NULL) {
            node->m_next = NULL;
            delete node;
            node = next;
        }
        m_path = node;
        if (node != NULL) {
            if (node->m_waypointLevel != 2) {
                node->reset();
                return;
            }
            node->m_waypoint = 1;
            m_path->m_state = 2;
            m_path->m_continueCounter = 10;
        }
    }
}

// 0x7f3750
// Same 0.986: the executable calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it; the writes, their order and
// sizes match.
Result BMotion::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_position, 0x30));
    RESULT_CHECK(stream->Write(&m_newPosition, 0x30));
    RESULT_CHECK(stream->Write(&m_velocitySide, 12));
    RESULT_CHECK(stream->Write(&m_accelerationSide, 12));
    RESULT_CHECK(stream->Write(&m_angularVelocitySide, 12));
    RESULT_CHECK(stream->Write(&m_angularAccelerationSide, 12));
    RESULT_CHECK(stream->Write(&m_turnRadius, 4));
    RESULT_CHECK(stream->Write(&m_turnSpeed, 4));
    RESULT_CHECK(stream->Write(&m_maxYawPerSecondMoving, 4));
    RESULT_CHECK(stream->Write(&m_turnTime, 4));
    RESULT_CHECK(stream->Write(&m_maxYawPerSecond, 4));
    int pathCount = 0;
    for (PathData *path = m_path; path != NULL; path = path->m_next)
        pathCount++;
    RESULT_CHECK(stream->Write(&pathCount, 4));
    for (int i = 0; i < pathCount; i++) {
        PathData *path = m_path;
        for (int j = 0; j < pathCount - i - 1; j++)
            path = path->m_next;
        RESULT_CHECK(path->save(stream));
    }
    RESULT_CHECK(stream->Write(&m_flags, 4));
    RESULT_CHECK(stream->Write(&m_maxVelocityForward, 4));
    RESULT_CHECK(stream->Write(&m_pathingWaitCount, 4));
    return Result("", 0);
}

// 0x7f3d00
// The three parts copied as one (the executable copies 8 bytes, then 4).
void BMotion::setAcceleration(const Vector3 &acceleration, const char *file, int line)
{
    reinterpret_cast<Vector3 &>(m_accelerationSide) = acceleration;
}

// 0x7f3d20
// Slot 19: the acceleration's third part (+0x78), with the source file and
// line that set it (not read).
void BMotion::setAccelerationZ(float value, const char *file, int line)
{
    m_accelerationForward = value;
}

// 0x7f3d40
void BMotion::setAccelerationX(float value, const char *file, int line)
{
    m_accelerationSide = value;
}

// 0x7f3d60
void BMotion::setAccelerationY(float value, const char *file, int line)
{
    m_accelerationUp = value;
}

// 0x7f3d80
void BMotion::setMaxVelocity(float velocity, const char *file, int line)
{
    m_maxVelocityForward = velocity;
}

// 0x7f3da0
// 0.875: the arithmetic, the calls and the stores follow the executable's;
// the copies of the two vectors lie in each other's frame slots and the
// compiler normalises them in another order (declaring them the other way
// round changes nothing). Slot 37 called in each branch, as the
// executable does (it ends each branch with its own call and epilogue;
// this build still merges the epilogues, a return in the first branch
// too): 0.887.
void BMotion::setOrientation(Vector3 direction, Vector3 up, int reset)
{
    float dot = up.x * direction.x + up.y * direction.y + up.z * direction.z;
    if (dot < -0.05f || dot > 0.05f)
        return;
    Vector3 forward = direction;
    Vector3 upward = up;
    Vector3 side = upward.cross(forward);
    float length = (float)sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    forward.x /= length;
    forward.y /= length;
    forward.z /= length;
    length = (float)sqrt(upward.x * upward.x + upward.y * upward.y + upward.z * upward.z);
    upward.x /= length;
    upward.y /= length;
    upward.z /= length;
    length = (float)sqrt(side.x * side.x + side.y * side.y + side.z * side.z);
    side.x /= length;
    side.y /= length;
    side.z /= length;
    m_direction = forward;
    if (reset == 1) {
        m_startDirection = m_direction;
        m_up = upward;
        m_startUp = m_up;
        m_side = side;
        m_startSide = m_side;
        setFlag(0, 1);
    }
    else {
        m_up = upward;
        m_side = side;
        setFlag(0, 1);
    }
}

// 0x7f4030
void BMotion::setTurnTime(float seconds)
{
    m_turnTime = seconds;
    if (seconds == 0.0f) {
        m_maxYawPerSecond = FLT_MAX;
        return;
    }
    m_maxYawPerSecond = 3.1415927f * 2.0f / seconds;
}

// 0x7f4090
// 0.947: the same tests and stores; the executable multiplies pi by 2 twice,
// for the turn and for the circle, where this build computes the product once
// (the same values; layout only).
int BMotion::setTurnRadius(float radius, float speed)
{
    if (radius != 0.0f && speed != 0.0f) {
        m_turnRadius = radius;
        m_turnSpeed = speed;
        m_maxYawPerSecondMoving = 3.1415927f * 2.0f / (2.0f * 3.1415927f * radius / speed);
        return 1;
    }
    return 0;
}

// 0x7f4110
// The three parts copied as one (as slot 17's).
void BMotion::setVelocity(const Vector3 &velocity, const char *file, int line)
{
    reinterpret_cast<Vector3 &>(m_velocitySide) = velocity;
}

// 0x7f4130
// Slot 10: the velocity's third part (+0x6c), with the source file and
// line that set it (not read).
void BMotion::setVelocityZ(float value, const char *file, int line)
{
    m_velocityForward = value;
}

// 0x7f4150
void BMotion::setVelocityX(float value, const char *file, int line)
{
    m_velocitySide = value;
}

// 0x7f4170
void BMotion::setVelocityY(float value, const char *file, int line)
{
    m_velocityUp = value;
}

// 0x7f4190
// Slot 31: stops (slot 30) and lets its path go.
void BMotion::stopAndClearPath()
{
    stop(__FILE__, 245);
    if (m_path != NULL)
        m_path->reset();
}

// 0x7f41c0
// Slot 30: the velocity's and the acceleration's third parts back to 0
// (slots 10 and 19), with the source file and line that ask.
void BMotion::stop(const char *file, int line)
{
    setVelocityZ(0.0f, file, line);
    setAccelerationZ(0.0f, file, line);
}

// The place and the three directions as one block (+0x4 to +0x30, and the
// new ones at +0x34 to +0x60): slot 32 copies the new ones whole, as a
// structure of the original would be.
struct MotionFrame {
    Vector3 position;
    Vector3 direction;
    Vector3 up;
    Vector3 side;
};

// 0x7f4200
int BMotion::stepMotion(int unk, BUnitGroup *group)
{
    updateMovement(unk, group);
    float velocity = integrate(m_velocityForward, m_accelerationForward, g_game->world->getWorldTimeDeltaSeconds(), &m_position);
    setVelocityZ(velocity, __FILE__, 351);
    moveForward(g_game->world->getWorldTimeDeltaSeconds() * m_velocityForward);
    moveSideways(g_game->world->getWorldTimeDeltaSeconds() * m_velocitySide);
    moveUp(g_game->world->getWorldTimeDeltaSeconds() * m_velocityUp);
    *reinterpret_cast<MotionFrame *>(&m_position) = *reinterpret_cast<MotionFrame *>(&m_newPosition);
    return 1;
}

// 0x7f42f0
void BMotion::finishStep()
{
    setFlag(0, 0);
    if (getFlag(1) == true)
        setFlag(1, 0);
}

// 0x7f4330
// tools/greedy/ehstates.py --summary: 2 states each, none diverge; 14 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// The patrol's distance through a lengthOfOffset helper read
// straight from the temporary (lever du) drops it to 0.925: not kept.
// 0.940 with two null tests in the other sense (ifflip).
// The non-past collisions' count
// passed to the log's const int& as a temporary (+x, lever cc).
// The logged values passed as temporaries (`+terrainCount`, `+found`, `+loggedPosDistance`, `+pathNumber`): a
// named local's address given to the log made this build add a frame cookie
// or slot the executable does not have. More notes below.
// The group's step along its stack of paths ("BMotion::updateMovement" in
// its log; m_path, the current one first, each leading on to the one it was
// made for), as the moving objects' doIntelligentMovementUpdate has it for
// one unit, for the group's leader (+0xb8) as the unit that looks: 0 while
// it waits (a pause, the player's pathing attempts used up, a retry next
// update) or gives up, 1 when it has stopped or has stepped. After the pause
// the current path may hold, at most 20 rounds: the waypoint reached last
// time counted (flag 0; flag 1 put it on it), then by the state: done (4) or
// given up (5) pops the current path (by its link: 1 the parent, 2 the
// parent-incomplete subpath, 3 a follow link), waiting for a path (2) looks
// for one to the waypoint (mid-level by the maps of regions, low-level by
// the short pather, a straight line, tile-based by the grid) and puts it on
// top, and the rest steps toward the waypoint: what stands at the new place
// is looked at (the units of the leader's group let through), whether the
// target or the goal is in range, then the turn toward the waypoint and the
// top speed (almost none for a group far from its units on a path of flag
// 5). `checkAttempts` 1 counts the player's pathing attempts.
// 0.908: the calls, their arguments, the tests, the stores and the log
// lines follow the executable's in order. The executable's frame is 0xd4
// bytes against this build's 0x10c (it shares more slots between the
// rounds' locals), it tests the path flags' bits as bit fields (a shift,
// then bit 0), evaluates the two choices of the leader's group's ids and
// count under one test, and compares some counts the other way round
// (layout only; three attempts).
// `found` declared at the top of the
// waiting-for-a-path block (declup2; constant-initialised, no earlier use).
int BMotion::updateMovement(int checkAttempts, BUnitGroup *group)
{
    if (m_path == NULL)
        return 0;
    if (g_syncLogger->FUN_0076bc60(10))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, "GroupID=%d BMotion::updateMovement", // :384
                                   +group->m_number);
    if (m_path->m_pauseTime > 0.0f) {
        if (g_syncLogger->FUN_0076bc60(10))
            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 10, "  Pause time is %f, taking off %f.", // :391
                                       m_path->m_pauseTime, g_game->world->getWorldTimeDeltaSeconds());
        m_path->m_pauseTime -= g_game->world->getWorldTimeDeltaSeconds();
        if (m_path->m_pauseTime > 0.0f) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :397
                                           "    Pause time is still > 0, returning MoveResultNone.");
            stop(__FILE__, __LINE__); // :399
            return 0;
        }
        m_path->m_pauseTime = 0.0f;
    }
    Vector3 direction;
    for (int round = 1; round <= 20; round++) {
        UnitPath *path = m_path->m_path;
        if (path == NULL) {
            path = g_game->world->findPath(m_path->m_pathId);
            if (path == NULL) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, "    PathID=%d is invalid.", // :513
                                               m_path->m_pathId);
                return 0;
            }
            m_path->m_path = path;
        }
        if (g_syncLogger->FUN_0076bc60(10))
            g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 10, "Top of IMU state loop: Pos=(%f, %f, %f).", // :524
                                       m_position.x, m_position.y, m_position.z);
        int pathNumber = 0;
        for (PathData *node = m_path; node != NULL; node = node->m_next) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, "  PATH #%d:", +pathNumber); // :529
            pathNumber++;
        }

        // The target and the square of the distance to its edges.
        float targetDistance = FLT_MAX;
        RGE_Static_Object *target = NULL;
        if (m_path->m_targetId > -1 && (target = g_game->world->getObject(m_path->m_targetId)) != NULL)
            targetDistance = target->distance_squared_to_place(m_position.x, m_position.z, m_position.y);

        // The waypoint reached last time.
        unsigned int flags = m_path->m_flags[0];
        int hitTarget = (flags >> 2) & 1;
        if (flags & 1) {
            bool teleport = (flags >> 1) & 1;
            if (teleport) {
                if (m_path->m_waypoint < path->m_pointCount) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :560
                                                   "  Setting position to exact waypoint.");
                    setPosition(*path->getPoint(m_path->m_waypoint));
                }
                m_path->setFlag(1, 0);
            }
            m_path->setFlag(0, 0);
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, "  Incrementing waypoint for path ID=%d:", // :569
                                           m_path->m_pathId);
            m_path->m_waypoint++;
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 10, "    Now at wp#%d of %d.", // :573
                                           m_path->m_waypoint, path->numPoints());
            bool unkBit5 = ((unsigned int)path->m_flags >> 5) & 1;
            if ((path->m_flags & 1) && !unkBit5) {
                m_path->m_waypoint = path->nextWaypoint(m_path->m_waypoint - 1, 1);
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :666
                                               "    We're patrolling, setting waypoint to %d.", m_path->m_waypoint);
                m_path->m_state = 2;
            } else {
                Vector3 offset = m_position - *path->getPoint(m_path->m_waypoint - 1);
                float posDistance = offset.length();
                float loggedPosDistance = posDistance;
                float rangeDistance;
                float loggedRangeDistance;
                if (target != NULL) {
                    rangeDistance = X87(target->distance_to_place(m_position.x, m_position.z, m_position.y))
                                    - m_path->m_range - 0.1f; // x87: one rounding
                    loggedRangeDistance = rangeDistance;
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 10, // :589
                                                   "    We have a valid target, rangeDistance=%f.",
                                                   loggedRangeDistance);
                    bool hit = (m_path->m_flags[0] >> 2) & 1;
                    if (hit) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :594
                                "      We hit our target, though, setting rangeDistance to 0.0f.");
                        loggedRangeDistance = 0.0f;
                        m_path->setFlag(2, 0);
                        rangeDistance = 0.0f;
                    }
                } else {
                    rangeDistance = posDistance - m_path->m_range - 0.1f;
                    loggedRangeDistance = rangeDistance;
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 10, // :604
                                                   "    We don't have a valid target, rangeDistance=%f.",
                                                   loggedRangeDistance);
                }
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 10, "    posDistance=%f, rangeDistance=%f.", // :608
                                               +loggedPosDistance, loggedRangeDistance);
                if (m_path->m_waypoint >= path->m_pointCount) {
                    if (rangeDistance < 1e-07f) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :617
                                "    We're not patrolling and we're in range, setting state to ReachedGoal.");
                        m_path->m_state = 4;
                    } else if (target == NULL && rangeDistance < 1.0f && m_path->m_waypointLevel != 0) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :624
                                "    We're not patrolling, we don't have a target, and we're within a tile of "
                                "our last mid or high-level waypoint, setting state to ReachedGoal.");
                        m_path->m_state = 4;
                    } else if (posDistance < 1e-07f) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :634
                                "    We're not patrolling and we aren't in range, but we're at the last "
                                "waypoint anyhow, setting state to ReachedGoal.");
                        m_path->m_state = 4;
                    } else {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :641
                                "    We're not patrolling but we aren't in range, going back to previous "
                                "waypoint and setting state to WaitingForPath.");
                        m_path->m_waypoint--;
                        m_path->m_state = 2;
                    }
                } else if (m_path->m_waypointLevel > 0) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :655
                            "    Our current path is a non-low level path, setting state to WaitingForPath.");
                    m_path->m_state = 2;
                }
            }
        }

        // Done or given up: on to the path it leads on to.
        if (m_path->m_state == 4 || m_path->m_state == 5) {
            if (m_path->m_state == 4) {
                // The original's log macro took the else: state 5 logs nothing.
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, "  We've reached the goal of Path ID=%d.", // :678
                                               m_path->m_pathId);
                else if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :680
                        "  We've given up on Path ID=%d and need to move to the next waypoint in the parent path.",
                        m_path->m_pathId);
            }
            onPathDone(path->getPoint(path->m_pointCount - 1));
            PathData *next = m_path->m_next;
            if (next == NULL) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    We have no link, so we must be done."); // :742
                m_path->reset();
                stop(__FILE__, __LINE__); // :746
                return 1;
            }
            int linkType = m_path->m_linkType;
            if (linkType == 1 || hitTarget == 1) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :696
                        "    We have a parent link or we've hit our target (%d), popping it.", hitTarget);
                m_path->m_next = NULL;
                delete m_path;
                m_path = next;
                m_path->setFlag(0, 1);
                continue;
            }
            if (linkType == 2) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :708
                        "    We have a parent-incomplete subpath link, popping it and going into waiting for a path.");
                m_path->m_next = NULL;
                delete m_path;
                m_path = next;
                next->m_state = 2;
                if (m_path->m_path != NULL && (m_path->m_path->m_flags & 1)) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :718
                            "      Wait, we have a patrol path (ID=%d), we need to move along to the next waypoint.",
                            m_path->m_path->number());
                    m_path->m_waypoint = m_path->m_path->nextWaypoint(m_path->m_waypoint, 1);
                }
                continue;
            }
            if (linkType == 3) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    We have a follow link, popping it."); // :729
                m_path->m_next = NULL;
                delete m_path;
                m_path = next;
                next->m_state = 2;
                continue;
            }
        }

        // Waiting for a path: one looked for to the waypoint.
        if (m_path->m_state == 2) {
            int found = 0;
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "  Waiting for path:"); // :755
            WorldPlayerBase *owner = m_leader->m_owner;
            if (g_syncLogger->FUN_0076bc60(10)) {
                g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 10, // :760
                                           "    Going to check pathing attempts for Player #%d: %d attempts:",
                                           +owner->m_index, owner->getPathingAttempts());
            }
            if (checkAttempts == 1 && !owner->canAttemptPathing(m_pathingWaitCount)) {
                if (g_syncLogger->FUN_0076bc60(10)) {
                    g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 10, // :765
                        "    Out of pathing attempts for Player #%d (%d attempts), returning MoveResultNone.",
                        +owner->m_index, owner->getPathingAttempts());
                }
                stop(__FILE__, __LINE__); // :767
                m_pathingWaitCount++;
                return 0;
            }
            if (g_syncLogger->FUN_0076bc60(10)) {
                g_syncLogger->FUN_005ac7f0(__FILE__, __LINE__, 10, // :772
                    "    Incrementing pathing attempts for Player #%d, GroupID=%d, newNumPathingAttempts=%d.",
                    +owner->m_index, +group->m_number, owner->getPathingAttempts() + 1);
            }
            owner->addPathingAttempt();
            m_pathingWaitCount = 0;
            UnitPath *highest = m_path->lastPath();
            if (!((highest != NULL || (highest = g_game->world->findPath(m_path->lastPathNumber())) != NULL)
                  && (highest->m_flags & 1))
                && m_path->continuesLeft(1) <= 0) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :785
                                               "    Not on a patrol and out of continues, returning Stop.");
                m_path->resetFailed();
                m_path->reset();
                stop(__FILE__, __LINE__); // :789
                return 0;
            }
            PathData *newData = new PathData();
            if (newData == NULL) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    Couldn't create a new path data."); // :798
                m_path->resetFailed();
                m_path->reset();
                stop(__FILE__, __LINE__); // :802
                return 0;
            }
            UnitPath *newPath = g_game->world->newPath();
            if (newPath == NULL) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    Couldn't create a new path."); // :811
                delete newData;
                m_path->resetFailed();
                m_path->reset();
                stop(__FILE__, __LINE__); // :816
                return 0;
            }
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    Finding path."); // :827
            int midLevelFound = 0;
            Vector3 diff = *path->getPoint(m_path->m_waypoint) - m_position;
            diff.y = 0.0f;
            float waypointDiffLength = diff.length();

            // A mid-level path, by the maps of regions.
            if (m_path->m_waypointLevel == 2 && g_useMidLevelPaths == 1 && waypointDiffLength > g_midLevelPathDistance) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      Looking for a MID-LEVEL path:"); // :851
                TerrainRegionMap *regions = g_game->world->m_regionMaps->findFor(m_leader->m_master);
                if (regions != NULL) {
                    float targetRadius = 0.0f;
                    RGE_Static_Object *goal;
                    if (m_path->m_targetId != -1 && (goal = g_game->world->getObject(m_path->m_targetId)) != NULL)
                        targetRadius = goal->m_master->m_radiusX;
                    // The player is passed where the search takes a word it
                    // does not read.
                    WorldPlayerBase *player = m_leader->m_owner;
                    float range = m_path->m_range;
                    float radius = m_leader->m_master->m_radiusX;
                    int result =
                        regions->findPath(newPath, m_position.x, m_position.z, path->getPoint(m_path->m_waypoint)->x,
                                          path->getPoint(m_path->m_waypoint)->z, targetRadius + radius, range,
                                          (int)player, 0, NULL);
                    if (result == 3 || result == 4 || result == 0) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :900
                                                       "        Could not find a valid mid-level path.");
                    } else {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :873
                                                       "        Found a valid mid-level path.");
                        midLevelFound = 1;
                        found = 1;
                        straightenPath(m_leader, newPath);
                        Vector3 lastDiff = *path->getPoint(m_path->m_waypoint) - *newPath->getPoint(newPath->m_pointCount - 1);
                        lastDiff.y = 0.0f;
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :883
                                "          After smoothing, path has %d waypoints.", newPath->numPoints());
                        for (int i = 0; i < newPath->m_pointCount; i++)
                            if (g_syncLogger->FUN_0076bc60(10))
                                g_syncLogger->FUN_007f1a80(__FILE__, __LINE__, 10, "            WP[%d]=(%f, %f, %f).", // :885
                                                           i, newPath->getPoint(i)->x, newPath->getPoint(i)->y,
                                                           newPath->getPoint(i)->z);
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 10, // :886
                                "            DistanceFromLastWPToGoal=%f.", lastDiff.length());
                        if (lastDiff.length() > waypointDiffLength) {
                            if (g_syncLogger->FUN_0076bc60(10))
                                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :892
                                    "            That path takes us farther away, though, chucking it.");
                            newPath->m_pointCount = 0;
                            found = 0;
                        }
                    }
                } else {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "        Found the default path."); // :906
                    newPath->prependPoint(m_position);
                    newPath->appendPoint(*path->getPoint(m_path->m_waypoint));
                    midLevelFound = 1;
                    found = 1;
                }
                newPath->computeLength();
                newPath->m_creationTime = g_game->world->m_worldTime;
            }

            // A low-level path, by the short pather, the units of the
            // leader's group (or the leader) let through.
            if ((!found || newPath->m_pointCount <= 2) && g_useLowLevelPaths == 1 && waypointDiffLength <= 10.0f) {
                if (found == 1) {
                    // The original's log macro took the else.
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :924
                            "      Looking for a LOW LEVEL path (because we found a mid-level path with only two "
                            "waypoints):");
                    else if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :926
                                                   "      Looking for a LOW LEVEL path (mid-level path failed):");
                }
                newPath->m_pointCount = 0;
                midLevelFound = 0;
                int leaderId = m_leader->m_id;
                BUnitGroup *leaderGroup = g_game->world->getUnitGroup(m_leader->m_unitGroupId);
                int result = findShortPath(&m_position, path->getPoint(m_path->m_waypoint), m_leader->m_master->m_radiusX,
                                           m_path->m_range, m_path->m_targetId,
                                           leaderGroup != NULL ? leaderGroup->m_units : &leaderId,
                                           leaderGroup != NULL ? leaderGroup->m_unitCount : 1, NULL, 0, newPath,
                                           (unsigned short)m_leader->m_master->m_terrainRestriction, 0,
                                           owner->m_index);
                newPath->computeLength();
                newPath->m_creationTime = owner->m_world->m_worldTime;
                if (result == 3 || result == 4 || !(newPath->m_length > 1e-07f)) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :977
                                                   "        Could not find a valid low level path.");
                } else {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :971
                                                   "        Found a valid low level path.");
                    found = 1;
                }
            }

            // A straight line, near the waypoint or the target.
            if (!found && (waypointDiffLength < 1.0f || targetDistance < 1.0f)) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      Looking for a STRAIGHT LINE path:"); // :985
                int leaderId = m_leader->m_id;
                BUnitGroup *leaderGroup = g_game->world->getUnitGroup(m_leader->m_unitGroupId);
                findObstructionsBetween(m_leader, &m_position, path->getPoint(m_path->m_waypoint),
                                        leaderGroup != NULL ? leaderGroup->m_units : &leaderId,
                                        leaderGroup != NULL ? leaderGroup->m_unitCount : 1, 1, 1.0f);
                if (g_foundObstructionCount == 0) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1001
                            "        There are no non-target collisions there, so we can do the straight line path.");
                    newPath->m_pointCount = 0;
                    newPath->prependPoint(m_position);
                    newPath->appendPoint(*path->getPoint(m_path->m_waypoint));
                    newPath->m_creationTime = g_game->world->m_worldTime;
                    newPath->computeLength();
                    found = 1;
                } else {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :1012
                            "        There are %d non-target collisions there, though, so we can't do the straight "
                            "line path.",
                            g_foundObstructionCount);
                }
            }

            // A tile-based path, by the grid.
            if ((!found || newPath->m_pointCount < 2 || newPath->m_length < 0.01f) && g_useTilePaths == 1) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      Looking for a TILE-BASED path:"); // :1020
                newPath->m_pointCount = 0;
                float range = m_path->m_range;
                found = (unsigned char)g_pathingSystem.findPath(
                    (int)m_position.x, (int)m_position.z, (int)path->getPoint(m_path->m_waypoint)->x,
                    (int)path->getPoint(m_path->m_waypoint)->z, static_cast<RGE_Moving_Object *>(m_leader), range,
                    m_path->m_targetId, NULL, -1, -1, newPath, 0);
                newPath->m_creationTime = owner->m_world->m_worldTime;
                newPath->computeLength();
                if (newPath->m_length < 1e-07f) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :1039
                                                   "        The path has %d waypoints, but no length.",
                                                   newPath->numPoints());
                    found = 0;
                } else {
                    Vector3 lastDiff = *path->getPoint(m_path->m_waypoint) - *newPath->getPoint(newPath->m_pointCount - 1);
                    lastDiff.y = 0.0f;
                    if (lastDiff.length() > diff.length()) {
                        newPath->m_pointCount = 0;
                        newPath->m_length = 0.0f;
                    }
                    if (found == 1) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1066
                                                       "        Found a valid path using tile pathing.");
                        else if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1068
                                                       "        Could not find a valid path with the tile pathing.");
                    }
                }
            }

            if (newPath->m_pointCount <= 1) {
                // None found.
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 10, // :1076
                                               "      Couldn't find any path at all, result=%d.", +found);
                delete newData;
                g_game->world->deletePath(newPath);
                if (found == 1) {
                    if (!(path->m_flags & 1)) {
                        if (g_syncLogger->FUN_0076bc60(10))
                            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1102
                                "        But, we're already in range and we're not patrolling, so I'm stopping.");
                        stop(__FILE__, __LINE__); // :1104
                        m_path->reset();
                        return 1;
                    }
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1094
                            "        But, we're already in range and we're patrolling, going to next waypoint.");
                    m_path->setFlag(0, 1);
                    continue;
                }
                if (m_path->m_waypoint < path->m_pointCount - 1) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1114
                                                   "        We'll try going to the next waypoint, then.");
                    m_path->setFlag(0, 1);
                    continue;
                }
                if (m_path->continuesLeft(0) > 0) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1123
                            "        We still have continues left, though, so we'll try again next update.");
                    stop(__FILE__, __LINE__); // :1125
                    return 0;
                }
                if (path->m_flags & 1) {
                    m_path->m_pauseTime = 0.5f;
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1135
                                                   "        We're patrolling, so I'm just going to pause for a bit.");
                    return 0;
                }
                if (m_path->m_waypointLevel < 2 && m_path->hasPointsLeft() == 1) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1146
                            "        We have a non-high level path, we're out of other waypoints to go to, but our "
                            "parent isn't, so we'll give up on this one.");
                    m_path->m_state = 5;
                    continue;
                }
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1154
                        "        We have a high level path and we're out of other waypoints to go to, so we have "
                        "to stop.");
                m_path->resetFailed();
                m_path->reset();
                stop(__FILE__, __LINE__); // :1158
                return 0;
            }
            m_path->m_state = 0;
            m_path->m_continueCounter = 10;
            if (m_path->m_waypointLevel == 2 && midLevelFound == 1) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_007f2150(__FILE__, __LINE__, 10, // :1174
                        "        We have a high level path and this new path is a mid level path (length=%f), so we "
                        "setting it that way.",
                        +newPath->m_length);
                newData->setPath(newPath, m_path->m_range, m_path->m_targetId);
                if (found == 1)
                    newData->setNext(m_path, 1);
                else
                    newData->setNext(m_path, 2);
                newData->m_waypointLevel = 1;
                path = newPath;
                newData->m_range = m_path->m_range;
                newData->m_targetId = m_path->m_targetId;
                m_path = newData;
                if (g_useLowLevelPaths == 1 || g_useTilePaths == 1)
                    continue;
            } else {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "        We have a new low level path."); // :1198
                newData->followPath(newPath);
                if (found == 1)
                    newData->setNext(m_path, 1);
                else
                    newData->setNext(m_path, 2);
                newData->m_waypointLevel = 0;
                path = newPath;
                newData->m_range = m_path->m_range;
                newData->m_targetId = m_path->m_targetId;
                m_path = newData;
            }
        }

        // The step toward the waypoint.
        Vector3 toWaypoint = m_position - *path->getPoint(m_path->m_waypoint);
        toWaypoint.y = 0.0f;
        if (toWaypoint.length() < 1e-07f) {
            m_path->setFlag(1, 1);
            m_path->setFlag(0, 1);
            continue;
        }
        directionTo(&m_position, path->getPoint(m_path->m_waypoint), &direction);
        Vector3 newPosition = stepFrom(&m_position, &direction, g_game->world->getWorldTimeDeltaSeconds());
        int reach = waypointReached(path->getPoint(m_path->m_waypoint), &m_position, &newPosition, group);
        if (reach == 2) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1238
                                           "  We've reached our current sub waypoint, setting incSubWPNU.");
            m_path->setFlag(1, 1);
            m_path->setFlag(0, 1);
            continue;
        }
        if (reach == 1) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1250
                                           "  We will reach our current waypoint next time, setting incWPNU.");
            m_path->setFlag(1, 1);
            m_path->setFlag(0, 1);
        }

        // What stands at the new place, the leader and its group's units
        // let through.
        clearPathIgnoredIds();
        addPathIgnoredObject(m_leader);
        BUnitGroup *leaderGroup = g_game->world->getUnitGroup(m_leader->m_unitGroupId);
        if (leaderGroup != NULL) {
            int *units = leaderGroup->m_units;
            for (int i = 0; i < leaderGroup->m_unitCount; i++)
                addPathIgnoredObject(g_game->world->getObject(units[i]));
        }
        findObstructionsBetween(m_leader, &m_position, &newPosition, g_pathIgnoredIds, g_pathIgnoredCount, 0, 1.0f);
        if (g_foundObstructionCount > 0) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_007f1cc0(__FILE__, __LINE__, 10, // :1272
                    "  We have %d ObSystem collisions at our new position, pathCreationTime=%d:",
                    g_foundObstructionCount, path->creationTime());
            int targetCollision = 0;
            int nonPastCount = 0;
            int terrainCount = 0;
            for (int i = 0; i < g_foundObstructionCount; i++) {
                if (g_foundObstructions[i]->m_object == NULL) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "    Collision with terrain."); // :1284
                    terrainCount++;
                    continue;
                }
                RGE_Static_Object *other = g_game->world->getObject(g_foundObstructions[i]->m_object->m_id);
                if (other == NULL) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_005acf60(__FILE__, __LINE__, 10, "    Collision with Invalid Unit #%d.", // :1293
                                                   g_foundObstructions[i]->m_object->m_id);
                    continue;
                }
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_007f1e90(__FILE__, __LINE__, 10, // :1298
                        "    Unit #%d: %s Pos=(%f, %f, %f), Radius=(%5.2f, %5.2f), lastMoveTime=%d.", other->m_id,
                        other->m_master->m_name.cString(), other->m_x, other->m_z, other->m_y,
                        other->m_master->m_radiusX, other->m_master->m_radiusY, other->getLastMoveTime());
                if (path->hasWord(other->m_id) == 1) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      That's a path ignore unit."); // :1304
                    continue;
                }
                UnitPath *highest = m_path->lastPath();
                if (highest != NULL && highest->hasWord(other->m_id) == 1) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1313
                                                   "      That's a highest linked path ignore unit.");
                    continue;
                }
                if (m_path->m_targetId >= 0 && other->m_id == m_path->m_targetId) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      That's a target collision."); // :1321
                    targetCollision = 1;
                } else {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      That's a non-target collision."); // :1327
                }
                if ((unsigned int)path->m_creationTime < other->getLastMoveTime()) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      That's a non past collision."); // :1334
                    nonPastCount++;
                } else {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      That's a past collision."); // :1340
                }
            }
            if (g_foundObstructionCount == 1 && targetCollision == 1) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1355
                                               "    That collision is with our target, so we're done.");
                m_path->setFlag(0, 1);
                m_path->setFlag(2, 1);
                continue;
            }
            if (nonPastCount > 0) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 10, // :1368
                        "    We have %d non-past collisions and %d terrain collisions, repathing.", +nonPastCount,
                        +terrainCount);
                PathData *parent = m_path->m_next;
                if (parent == NULL) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1375
                                                   "    We don't have a parent path, so we're stopping.");
                    m_path->reset();
                    stop(__FILE__, __LINE__); // :1379
                    return 1;
                }
                parent->m_state = 2;
                m_path->m_next = NULL;
                delete m_path;
                m_path = parent;
                continue;
            }
        } else {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 10, "  No collisions at new position of (%f, %f, %f).", // :1391
                                           newPosition.x, newPosition.y, newPosition.z);
        }

        // In range of the target, or of the goal.
        if (target != NULL) {
            RGE_Static_Object *goal = g_game->world->getObject(m_path->m_targetId);
            float range = goal->distance_to_place(m_position.x, m_position.z, m_position.y) - m_path->m_range;
            if ((float)fabs(range) < 1e-07f) {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1402
                                               "    We're in range of our target, so we'll increment our waypoint.");
                m_path->setFlag(0, 1);
                continue;
            }
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 10, // :1408
                                           "    We're not in range (%f) of our target (dis=%f).", m_path->m_range,
                                           goal->distance_to_place(m_position.x, m_position.z, m_position.y));
        } else if (!(path->m_flags & 1) && m_path->m_range > 0.1f) {
            if (g_syncLogger->FUN_0076bc60(10))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1415
                    "    We're not on a patrol and we have more than a 0.0f range, so we're checking distance to "
                    "goal point.");
            UnitPath *highest = m_path->lastPath();
            if (highest != NULL) {
                Vector3 toGoal = m_position - *highest->getPoint(highest->m_pointCount - 1);
                if (toGoal.length() - m_path->m_range < 1e-07f) {
                    if (g_syncLogger->FUN_0076bc60(10))
                        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, // :1425
                            "      We're in range of our goal position, so we'll just return done.");
                    m_path->reset();
                    stop(__FILE__, __LINE__); // :1429
                    return 1;
                }
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 10, // :1433
                                               "    We're not in range (%f) of our goal position (dis=%f).",
                                               m_path->m_range, toGoal.length());
            } else {
                if (g_syncLogger->FUN_0076bc60(10))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 10, "      Highest path is NULL, skipping check."); // :1438
            }
        }

        // The turn toward the waypoint and the speed.
        if (g_syncLogger->FUN_0076bc60(10))
            g_syncLogger->FUN_007f2310(__FILE__, __LINE__, 10, // :1456
                                       "  DOING MOVEMENT, forwardVelocity=%f, currentOF=(%f, %f, %f).",
                                       m_velocityForward, m_startDirection.x, m_startDirection.y, m_startDirection.z);
        Vector3 forward = m_startDirection;
        forward.y = 0.0f;
        forward.normalize();
        rotateAboutUp(calculateYawAngle(forward, direction, g_game->world->getWorldTimeDeltaSeconds(), 1, __FILE__, __LINE__)); // :1465
        Vector3 place = m_position;
        Vector3 centroid = group->m_centroid;
        place.y = 0.0f;
        centroid.y = 0.0f;
        if (group->isOnFlag5Path() && centroid.distanceSquared(place) > 35.0f)
            setVelocityZ(1e-07f + 1e-07f, __FILE__, __LINE__); // :1502
        else
            setVelocityZ(m_maxVelocityForward, __FILE__, __LINE__); // :1506
        return 1;
    }
    return 0;
}

// 0x6d43f0 (the linker's one getter of a member at +0x64, folded)
float *BMotion::getVelocity()
{
    return &m_velocitySide;
}

// 0x7ddb70 (in group.cpp's code)
float BMotion::getVelocityZ()
{
    return m_velocityForward;
}

// 0x7ddb80 (in group.cpp's code)
float BMotion::getVelocityY()
{
    return m_velocityUp;
}

// Shared body: 0x4c8ba0, scored in game/ai/aibaseitem.cpp.
float BMotion::getVelocityX()
{
    return m_velocitySide;
}

// 0x7dd830 (in group.cpp's code)
float *BMotion::getAcceleration()
{
    return &m_accelerationSide;
}

// 0x7dd840 (in group.cpp's code)
float BMotion::getAccelerationZ()
{
    return m_accelerationForward;
}

// 0x7dd860 (in group.cpp's code)
float BMotion::getAccelerationY()
{
    return m_accelerationUp;
}

// 0x7dd850 (in group.cpp's code)
float BMotion::getAccelerationX()
{
    return m_accelerationSide;
}

// 0x7dda00 (in group.cpp's code)
float BMotion::getTurnRadius()
{
    return m_turnRadius;
}

// 0x7dda10 (in group.cpp's code)
float BMotion::getTurnSpeed()
{
    return m_turnSpeed;
}

// 0x7dd930 (in group.cpp's code)
float BMotion::getMaxYawPerSecondMoving()
{
    return m_maxYawPerSecondMoving;
}

// 0x7ddcd0 (in group.cpp's code)
int BMotion::isOnFlag5Path()
{
    UnitPath *path = getCurrentPath();
    if (path != NULL) {
        bool bit5 = ((unsigned int)path->m_flags >> 5) & 1;
        if (bit5)
            return 1;
    }
    return 0;
}

// Shared body: 0x43a3d0, the linker's one empty body of one argument.
void BMotion::onPathDone(Vector3 *point)
{
}

// 0x7dd870 (in group.cpp's code)
bool BMotion::getFlag(int flag)
{
    return ((&m_flags)[flag / 32] & (1 << (flag & 0x1f))) != 0;
}

// 0x7e9120 (in group.cpp's code)
void BMotion::setPosition(Vector3 position)
{
    m_newPosition = position;
    m_position = position;
}

// 0x7e8d60 (in group.cpp's code)
// 0.745: the executable keeps the flags' address (+0xac) in a register and
// indexes it, as an inline method of a small class of four words would; this
// build folds the offset into each access. The tests and the bit operations
// match. An inline member of a four-word struct, or the word
// taken first, still folds it (0.745); a named index and bit 0.593.
void BMotion::setFlag(int flag, int set)
{
    unsigned int *words = &m_flags;
    if (set == 1)
        words[flag / 32] |= 1 << (flag & 0x1f);
    else
        words[flag / 32] &= ~(1 << (flag & 0x1f));
}


// 0x7f6c60
// Turned about its up by an angle (radians; nothing within 1e-7 of 0): the
// way it faces and its side turned and made of length 1 again, then slot
// 37 (0, 1).
// 0.856: the calls, their arguments, the arithmetic and the stores are the
// executable's in its order (two attempts); the executable gives the
// function a stack cookie and puts the rotation right under it, the turned
// vector's copy below; this build has no cookie and the two the other way
// round. Layout only. The rotation as a one-element array
// (lever ag) changes nothing (0.856).
void BMotion::rotateAboutUp(float angle)
{
    if ((float)fabs(angle) > 1e-7f) {
        BMatrix rotation;
        rotation.setRotation(angle, m_up);
        Vector3 &direction = m_direction;
        direction = rotation.transform(direction);
        Vector3 &side = m_side;
        side = rotation.transform(side);
        float length = direction.length();
        direction.x /= length;
        direction.y /= length;
        direction.z /= length;
        length = side.length();
        side.x /= length;
        side.y /= length;
        side.z /= length;
        setFlag(0, 1);
    }
}
