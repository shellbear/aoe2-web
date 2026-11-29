// motion.h: the motion of a body of units (BMotion, by RTTI): its direction,
// up and side vectors and their starting values, its limits and its path.
// The base of the groups of units (BUnitGroup, group.h).
//
// Original path: motion.cpp, the path its checks pass (0x7f4190, 0x7f4200).
// The class name is from RTTI (its virtual table 0x9e0f50, 40 slots);
// updateMovement is from its log; every other name is ours. Partly
// reconstructed (motion.cpp): the constructor, the destructor, the step
// (slot 32 and updateMovement), slot 6 and the turns (26, 28), 29 and 33,
// the velocity's and acceleration's setters, the save and the load (38,
// 39).
// The other slots are declared with the number of
// bytes their `ret` pops (slots 1, 34 and 35 are the linker's shared copies of
// empty functions).

#pragma once

#include "game/baseworld.h"

// The path of a body (0x38 bytes; class not known, path.cpp's code): numbered
// from a counter (0xafd180) as it is made (0x7fd510); 0x7fd590 deletes its
// parts. It leads on to another (+0x4), the last of which is the one in use:
// its path (+0x10, or the world's of the number at +0x14) and the point it
// has reached on it (+0x18).
class UnitPath;
class PathData {
public:
    PathData();                      // 0x7fd510
    ~PathData();                     // 0x7fd590: reset
    // 0x7fd990: its hold on the world's path (+0x10) let go while a game
    // is on (the world's +0x78 at 0): the path's count of holders (+0x1c)
    // down, and the path deleted (the world's 0x72ca20) and forgotten at 0.
    void releasePath();
    // 0x7fec10: the path let go, the one it leads on to deleted, and every
    // word from +0x8 back to the constructor's.
    void reset();
    // 0x7ff790: a path of the world followed (nothing for NULL): the old
    // one let go, the path held, its number kept, from its point 1, asked
    // for (2), within a range of a target (an object's number, -1 for none).
    void setPath(UnitPath *path, float range, int targetId);
    // 0x7ff730: the one it leads on to (+0x4) and +0x8 set.
    void setNext(PathData *next, int unk);
    // 0x7ff750: a path of the world followed as a high-level path (nothing
    // for NULL): as setPath, its state 3 and the range and target kept.
    void followPath(UnitPath *path);
    // 0x7fdab0: its numbers, its path's and its target's logged for a
    // moving object (the log's category 8).
    void logState(class RGE_Moving_Object *object);
    // 0x7ff820: the name of its state (+0x1c): 0 "Stopped", 1 "Paused", 2
    // "WaitingForPath", 3 "Moving", 4 "ReachedGoal", 5
    // "GaveUpMoveToNextWaypoint", 6 "Failure" (a static buffer).
    const char *stateName();
    // 0x7fdf60: the path number of the last one it leads on to, -1 when it
    // leads on to none.
    int lastPathNumber();
    // 0x7fdff0: the path of the last one it leads on to (its own when none).
    UnitPath *lastPath();
    // 0x7fdf80: the last one it leads on to, NULL when it leads on to none.
    PathData *lastNode();
    // 0x8a9be0 (its code lies in move_obj.cpp's): whether a bit of its
    // flags is set.
    bool getFlag(int bit);
    // 0x7ff650: a bit of its flags set (value 1) or cleared; bit 2 is then
    // set on each one it leads on to.
    void setFlag(int bit, int value);
    // 0x7ff630: reset, then its state (+0x1c) set to 6 (given up).
    void resetFailed();
    // 0x7fd9f0: the count of tries left (+0x2c), as it was before it is
    // counted down when `countDown` is 1.
    int continuesLeft(int countDown);
    // 0x7fdfa0: whether the last one it leads on to (itself for none) has
    // points of its path (+0x10, or the world's of its number) left after
    // the one reached.
    int hasPointsLeft();
    // 0x7ff1b0: what a saved game keeps of it (the moving object's save
    // writes its paths through it).
    Result save(class Stream *stream);
    // 0x7fe590: read back from a saved game what save wrote (its number
    // from 9.44, else -1; up to 10.24 the two first flags as words, the
    // second from 10.2, then the second cleared; its flags' word from
    // 10.25, the repath time from 12.1); the path itself is not read.
    Result load(class Stream *stream);

    int m_number;                       // +0x0
    PathData *m_next;                // +0x4, the one it leads on to ("LinkedPathID")
    int m_linkType;                     // +0x8, the kind of the link ("Type")
    int m_waypointLevel;                // +0xc ("WaypointLevel")
    UnitPath *m_path;                // +0x10, its path
    int m_pathId;                       // +0x14, -1; the number of the world's path ("Path")
    int m_waypoint;                     // +0x18, the point reached ("Waypoint")
    int m_state;                        // +0x1c, 2 when a path is set (stateName)
    float m_range;                      // +0x20, the range setPath keeps
    int m_targetId;                     // +0x24, -1
    // +0x28: the seconds it waits before the path search goes on with it
    // (doIntelligentMovementUpdate).
    float m_pauseTime;                  // +0x28
    int m_continueCounter;              // +0x2c, 10 ("ContinueCounter"; continuesLeft)
    // +0x30: its flags, a bit each (getFlag, setFlag; the constructor and
    // reset clear the first word only).
    unsigned int m_flags[1];            // +0x30
    // +0x34: when a path much longer than the way to its waypoint is asked
    // for again (seconds; set by the path search, not read there).
    float m_repathTime;                 // +0x34
};

// A rotation of three rows of four floats (0x30 bytes; the class is not
// known; motion.cpp's code, in front of BMotion's): the group's formation
// turns its places' offsets by one.
struct BMatrix {
    // 0x7f1780: a vector turned by the rows (the fourth column left out).
    Vector3 transform(const Vector3 &vector) const;
    // 0x7f18d0: a turn by an angle (radians) about an axis (of length 1),
    // the fourth column 0.
    void setRotation(float angle, const Vector3 &axis);
    // 0x7f1870 (group.cpp's 0x7d5620 calls it): the identity, the fourth
    // column 0.
    void setIdentity();

    float m[12];                        // +0x0
};

class BMotion {
public:
    BMotion();                                                          // 0x7f2720
    virtual ~BMotion() noexcept(false);                                 // slot 0, 0x7f2960 (0x7f2990)
    // Slot 1: its place (+0x4: x first, y third); the linker's one copy
    // of identical getters (0x428c70).
    virtual float *getPosition() { return &m_position.x; }              // slot 1, 0x428c70
    // Slot 2 (0x7e9120, in group.cpp's code): its place, and +0x34.
    virtual void setPosition(Vector3 position);
    // Slots 3 to 5: the way it faces, its up and its side as they were
    // last set with `reset` (+0x10, +0x1c, +0x28; the group's formation
    // turns about them); the linker's one copies of identical getters.
    virtual Vector3 *getForward() { return &m_startDirection; }        // slot 3, 0x4a1a00
    virtual Vector3 *getUp() { return &m_startUp; }                     // slot 4, 0x5900f0
    virtual Vector3 *getSide() { return &m_startSide; }                 // slot 5, 0x561fe0
    // The direction and the up of the body (both normalised) and their side
    // (up x direction), when the two are at right angles within 0.05; the
    // starting values too when `reset` is 1. Then slot 37 (0, 1).
    virtual void setOrientation(Vector3 direction, Vector3 up, int reset); // slot 6, 0x7f3da0
    // Slot 7: its velocity (+0x64 to +0x6c); slots 9, 12 and 14 its parts
    // (forward, up and side); slot 16 its acceleration (+0x70 to +0x78) and
    // 18, 20 and 22 its parts; 24, 25 and 27 the turn's radius, speed and
    // turn a second while it moves (the getters folded with others').
    virtual float *getVelocity();                                      // slot 7, 0x6d43f0
    // Slots 8, 15, 13 and 10: its velocity (+0x64 to +0x6c; side, up and
    // forward) or one part of it; slots 17, 23, 21 and 19 the same for its
    // acceleration (+0x70 to +0x78); each with the source file and line
    // that set it (not read).
    virtual void setVelocity(const Vector3 &velocity, const char *file, int line); // slot 8, 0x7f4110
    virtual float getVelocityZ();                                      // slot 9, 0x7ddb70
    // Slots 10 and 19: the velocity's and the acceleration's third parts
    // (+0x6c, +0x78), with the source file and line that set them (not
    // read).
    virtual void setVelocityZ(float value, const char *file, int line); // slot 10, 0x7f4130
    // Slot 11 (0x7f3d80): its top speed (+0xb0), with the source file and
    // line that set it (not read).
    virtual void setMaxVelocity(float velocity, const char *file, int line);
    virtual float getVelocityY();                                      // slot 12, 0x7ddb80
    virtual void setVelocityY(float value, const char *file, int line); // slot 13, 0x7f4170
    virtual float getVelocityX();                                      // slot 14, 0x4c8ba0
    virtual void setVelocityX(float value, const char *file, int line); // slot 15, 0x7f4150
    virtual float *getAcceleration();                                  // slot 16, 0x7dd830
    virtual void setAcceleration(const Vector3 &acceleration, const char *file, int line); // slot 17, 0x7f3d00
    virtual float getAccelerationZ();                                  // slot 18, 0x7dd840
    virtual void setAccelerationZ(float value, const char *file, int line); // slot 19, 0x7f3d20
    virtual float getAccelerationY();                                  // slot 20, 0x7dd860
    virtual void setAccelerationY(float value, const char *file, int line); // slot 21, 0x7f3d60
    virtual float getAccelerationX();                                  // slot 22, 0x7dd850
    virtual void setAccelerationX(float value, const char *file, int line); // slot 23, 0x7f3d40
    virtual float getTurnRadius();                                     // slot 24, 0x7dda00
    virtual float getTurnSpeed();                                      // slot 25, 0x7dda10
    // Slot 26 (0x7f4090): the radius it turns on at a speed (+0x94,
    // +0x98), and from them the turn a second while it moves (+0x9c: the
    // speed over the radius); 0, and nothing kept, when either is 0.
    virtual int setTurnRadius(float radius, float speed);
    virtual float getMaxYawPerSecondMoving();                          // slot 27, 0x7dd930
    // Slot 28 (0x7f4030): the seconds a whole turn takes standing (+0xa0),
    // and from them the turn a second (+0xa4; FLT_MAX for 0).
    virtual void setTurnTime(float seconds);
    // Slot 29 (0x7f2e60): whether it moves (its velocity's length, +0x64
    // to +0x6c, above 0).
    virtual int isMoving();
    // Slot 30: both back to 0 (slots 10 and 19); slot 31: that, and its
    // path let go (PathData::reset).
    virtual void stop(const char *file, int line);                      // slot 30, 0x7f41c0
    virtual void stopAndClearPath();                                    // slot 31, 0x7f4190
    // Slot 32 (0x7f4200): one step of the motion for a group: the step's
    // work (0x7f4330), the forward velocity carried on by its acceleration
    // over the world's time step (slot 10, line 351), the new place moved
    // along its direction, side and up by the velocities over the step,
    // then the new place and directions made the current ones. 1.
    virtual int stepMotion(int unk, class BUnitGroup *group);
    // Slot 33 (0x7f42f0): the flag 0 cleared, and the flag 1 when it is
    // set.
    virtual void finishStep();
    // Slot 34: nothing here (the linker's one empty body of one argument,
    // 0x43a3d0); the motion's update passes the last point of a path it is
    // done with.
    virtual void onPathDone(Vector3 *point);
    virtual void vfunc_35(int unk1, int unk2) {}                        // slot 35, 0x43c7b0
    // Slot 36 (0x7dd870): whether a bit of the flags at +0xac is set.
    virtual bool getFlag(int flag);
    // A bit of the flags at +0xac (128 of them, four words) set when `set` is
    // 1, cleared otherwise.
    virtual void setFlag(int flag, int set);                            // slot 37, 0x7e8d60
    // Slot 38 (0x7f3750): what a saved game keeps of it: its vectors, its
    // speeds and turns, its paths (+0xa8, their count, then the last first),
    // its flags' first word, its top speed and +0xb4.
    virtual Result save(class Stream *stream);
    virtual Result load(class Stream *stream);                          // slot 39, 0x7f2ee0

    // 0x7f2c60: the angle (radians) to turn from `direction` to `forward`
    // about up (negative when their cross product's y is above 0), within
    // the turn of a time step (+0x9c times it) when `limit` is 1; logged to
    // the sync log (category 16) as from the caller's file and line.
    float calculateYawAngle(const Vector3 &forward, const Vector3 &direction, float timeStep, int limit,
                            const char *file, int line);
    // 0x7f6c60: turned about its up by an angle (radians): the way it
    // faces and its side turned and made of length 1 again, then slot 37
    // (0, 1); nothing within 1e-7 of 0.
    void rotateAboutUp(float angle);
    // 0x7f3680: whether it has reached the last point of the path it
    // follows (its path's last one's point at or past the path's last but
    // one).
    int isAtPathEnd();
    // 0x7f2aa0: whether a move from a place to a new place reaches a
    // waypoint: 0 when it moved no further than the way to it (flat); else
    // 2 when the new place is further from it than the place was (flat) or
    // the move was below 0.1, else 1. Neither the body nor the group (the
    // motion's update passes its own) is read.
    int waypointReached(const Vector3 *waypoint, const Vector3 *position, const Vector3 *newPosition,
                        class BUnitGroup *group);
    // 0x7f2e20: the path it follows (its path's last one's, or the world's
    // path of that one's number), NULL for none.
    UnitPath *getCurrentPath();
    // 0x7f2ec0: whether its path is asked for and not found yet (its +0x1c
    // at 1 or 2).
    int isPathPending();
    // 0x7f36d0 (the group's update calls it after a turn of its
    // formation): the paths it leads through dropped (deleted) up to the
    // first of waypoint level 2 or the last; that one kept, from its point
    // 1, asked for (2) with 10 tries, or reset when not of level 2.
    void FUN_007f36d0();
    // 0x7f2a80: a value carried on by its rate over some seconds (value +
    // rate x seconds); the place given is not read.
    float integrate(float value, float rate, float seconds, Vector3 *position);
    // 0x7f34d0, 0x7f3560, 0x7f35f0: the new place (+0x34) moved by a
    // distance along its direction, its side or its up (nothing within
    // 1e-7 of 0), then slot 37 (0, 1).
    void moveForward(float distance);
    void moveSideways(float distance);
    void moveUp(float distance);
    // 0x7f4330 ("BMotion::updateMovement" in its log): the group's step
    // along its paths for its leader, before slot 32 moves it: 0 while it
    // waits or gives up, 1 when it has stopped or stepped (motion.cpp).
    int updateMovement(int checkAttempts, class BUnitGroup *group);
    // 0x7f29c0: the flat way from a place to another (y 0, of length 1)
    // into `direction`; 1.
    int directionTo(Vector3 *from, Vector3 *to, Vector3 *direction);
    // 0x7f2bf0: a place moved along a direction by the forward velocity
    // carried on by its acceleration over some seconds.
    Vector3 stepFrom(Vector3 *from, Vector3 *direction, float seconds);
    // 0x7ddcd0 (in group.cpp's code): whether the path it follows has bit
    // 5 of its +0x14 set.
    int isOnFlag5Path();

    Vector3 m_position;                 // +0x4, x, the height, y (slot 1)
    Vector3 m_startDirection;           // +0x10
    Vector3 m_startUp;                  // +0x1c
    Vector3 m_startSide;                // +0x28
    Vector3 m_newPosition;              // +0x34, set with the place (slot 2)
    Vector3 m_direction;                // +0x40
    Vector3 m_up;                       // +0x4c
    Vector3 m_side;                     // +0x58
    float m_velocitySide;               // +0x64 (slot 32 moves the place along the side by it)
    float m_velocityUp;                 // +0x68
    float m_velocityForward;            // +0x6c (slot 10)
    float m_accelerationSide;           // +0x70 (slot 23)
    float m_accelerationUp;             // +0x74 (slot 21)
    float m_accelerationForward;        // +0x78 (slot 19)
    int m_angularVelocitySide;                       // +0x7c
    int m_angularVelocityUp;                       // +0x80
    int m_angularVelocityForward;                       // +0x84
    int m_angularAccelerationSide;                       // +0x88
    int m_angularAccelerationUp;                       // +0x8c
    int m_angularAccelerationForward;                       // +0x90
    float m_turnRadius;                 // +0x94 (slot 26)
    float m_turnSpeed;                  // +0x98, FLT_MAX
    float m_maxYawPerSecondMoving;      // +0x9c, FLT_MAX (calculateYawAngle)
    float m_turnTime;                   // +0xa0 (slot 28)
    float m_maxYawPerSecond;            // +0xa4, FLT_MAX
    PathData *m_path;                // +0xa8
    unsigned int m_flags;               // +0xac, the first word of the flags (setFlag); 2 once set up
    float m_maxVelocityForward;         // +0xb0 (the moving objects' slot 170 reads it)
    // +0xb4: the updates in a row the motion's update waited for its
    // player's pathing attempts (the Definitive Edition's
    // mNumberWaitDelays).
    unsigned int m_pathingWaitCount;
    // +0xb8: a group's unit nearest its mean place (BUnitGroup 0x7dd350),
    // NULL for none.
    class RGE_Static_Object *m_leader;
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PathData) == 0x38, "");
static_assert(sizeof(BMatrix) == 0x30, "");
static_assert(offsetof(BMotion, m_direction) == 0x40, "");
static_assert(offsetof(BMotion, m_path) == 0xa8, "");
static_assert(sizeof(BMotion) == 0xbc, "");
#endif
