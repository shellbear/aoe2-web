// ani_obj.cpp: the animated objects (ani_obj.h).

#include "ani_obj.h"

#include <float.h>

#include "aspritelist.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "engine/serialize/stream.h"
#include "keptoutofline.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4b0460
float RGE_Animated_Object::getCurrentSpeed()
{
    return m_currentSpeed;
}

// 0x88b070
RGE_Animated_Object::RGE_Animated_Object(RGE_Master_Animated_Object *master, WorldPlayerBase *owner, float x,
                                         float y, float z, int setUp)
    : RGE_Static_Object(master, owner, x, y, z, 0)
{
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x88b130
// The static object's result is copied and assigned back before the test,
// as the executable does.
RGE_Animated_Object::RGE_Animated_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : RGE_Static_Object(result, stream, world, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = RGE_Animated_Object::load(stream, world);
}

// 0x88b270 (deleting)
// The compiler's (inline in the header): the deleting destructor only calls
// the base's.
KEPT_OUT_OF_LINE_CALLED(RGE_Animated_Object::~RGE_Animated_Object);

// 0x88b2d0
// The static object's slot 42: no action for any target; its range 0.
int RGE_Static_Object::getActionTypeFor(RGE_Static_Object *target, float x, float y, float z, float *range)
{
    *range = 0.0f;
    return -1;
}

// 0x88b2f0
// The static object's slot 178: -1 (it never reaches a waypoint).
int RGE_Static_Object::checkWaypointReached(Vector3 *waypoint, Vector3 *position, Vector3 *newPosition)
{
    return -1;
}

// 0x88b300
// The static object's slot 177: no yaw.
float RGE_Static_Object::calculateYawAngle(Vector3 *orientation, Vector3 *newOrientation, float seconds,
                                   int *limitedYawAngle, const char *file, int line)
{
    return 0.0f;
}

// 0x88b320
// The static object's slots 132 and 133: the largest float (no patrol path
// to be near; the body at 0x88b330 for slot 133 is scored with
// m_s_obj.cpp's).
float RGE_Static_Object::distanceToPatrolPath(Vector3 position)
{
    return FLT_MAX;
}

float RGE_Static_Object::vfunc_133()
{
    return FLT_MAX;
}

// 0x88b340
// The static object's slots 157, 159 and 183: no velocity, acceleration or
// heading (a zero vector).
Vector3 RGE_Static_Object::getVelocity()
{
    return Vector3();
}

Vector3 RGE_Static_Object::getAcceleration()
{
    return Vector3();
}

Vector3 RGE_Static_Object::getHeading()
{
    return Vector3();
}

// 0x88b360
// The static object's slot 51: its own master, whatever the order. Its code
// lies among the animated object's, with the other small slots of the
// static object the compiler put there (0x88b2d0 to 0x88b370): written here
// for that.
RGE_Master_Static_Object *RGE_Static_Object::getMasterForOrder(RGE_Static_Object *target, float x, float y, float z)
{
    return m_master;
}

// 0x88b370
// The static object's slot 173: the largest priority (it never gives way).
int RGE_Static_Object::getMovePriority()
{
    return 0x7fffffff;
}

// 0x88b380
// Slot 1: the static object's, then its sprites' speed 0 and no hit points
// (as init).
void RGE_Animated_Object::recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y,
                                  float z)
{
    RGE_Static_Object::recycle(master, owner, x, y, z);
    m_currentSpeed = 0.0f;
    setAlive(0);
}

// 0x88b3d0
// Slot 53: its count of holders (+0x54) down by one, not below 0.
void RGE_Animated_Object::removeTargetingObject(RGE_Static_Object *object)
{
    if (m_workerCount > 0)
        m_workerCount--;
}

// 0x88b3e0
// The static object's, then the speed its sprites play at.
Result RGE_Animated_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Static_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_currentSpeed, 4));
    return Result();
}

// 0x88b5a0
void RGE_Animated_Object::addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk)
{
    RGE_Static_Object::addTargetingObject(object, actionType, unk);
}

// 0x88b5b0
Result RGE_Animated_Object::load(Stream *stream, BaseWorld *world)
{
    RESULT_CHECK(RGE_Static_Object::load(stream, world));
    m_type = 20;
    RESULT_CHECK(stream->Read(&m_currentSpeed, 4));
    return Result();
}

// 0x88b770
int RGE_Animated_Object::init(RGE_Master_Animated_Object *master, WorldPlayerBase *owner, float x, float y, float z)
{
    RGE_Static_Object::init(master, owner, x, y, z);
    m_type = 20;
    m_currentSpeed = 0.0f;
    setAlive(0);
    if (m_spriteList == NULL) {
        m_spriteList = makeSpriteList();
        m_sprite = NULL;
        new_sprite(m_master->m_standingSprite);
    }
    return 1;
}

// 0x88b7f0
// The static object's slot 181: it does not move (its new place a zero
// vector, returned by value through the hidden pointer).
Vector3 RGE_Static_Object::calculateNewPosition(Vector3 *orientation, float seconds)
{
    Vector3 newPosition;
    newPosition.x = 0.0f;
    newPosition.y = 0.0f;
    newPosition.z = 0.0f;
    return newPosition;
}

// 0x88b810
void RGE_Animated_Object::changeMaster(RGE_Master_Static_Object *master)
{
    RGE_Static_Object::changeMaster(master);
}

// 0x88b820
unsigned char RGE_Animated_Object::update()
{
    unsigned char gone = RGE_Static_Object::update();
    switch (m_state) {
    case 3:
        if (m_master->m_dyingSprite == NULL)
            set_object_state(5);
        else
            set_object_state(4);
        break;
    case 4:
        if (!m_spriteList->isPlaying(m_sprite)) {
            m_state = 5;
            m_currentSpeed = 0.0f;
        }
        break;
    }
    m_spriteList->animate(m_owner->m_world->m_worldTimeDeltaSeconds, m_currentSpeed);
    RGE_Sprite *other = m_master->m_standingSprite2;
    if (other != NULL) {
        if (m_sprite == m_master->m_standingSprite) {
            if (m_spriteList->hasLooped(m_sprite) && debug_rand(__FILE__, __LINE__) > 0x3fff) // :132
                new_sprite(m_master->m_standingSprite2);
        } else if (m_sprite == other) {
            if (m_spriteList->hasLooped(m_sprite) && debug_rand(__FILE__, __LINE__) > 0x3fff) // :137
                new_sprite(m_master->m_standingSprite);
        }
    }
    return gone;
}
