// mastermovingobject.cpp: the template of the objects that move (RGE_Master_Moving_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load), the destructor and the turn's slots; its other
// slots are declared in the header and not reconstructed yet.
//
// Original path: not known; mastermovingobject.cpp is provisional, after the class.

#include "masterobject.h"
#include "game/world/worldplayerbase.h"

#include <float.h>

#include "engine/render/sprite.h"
#include "move_obj.h"
#include "game/baseworld.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }


// 0x894ff0
RGE_Master_Moving_Object::RGE_Master_Moving_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                   short id, int load)
    : RGE_Master_Animated_Object(infile, sprites, sounds, id, 0)
{
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x8950a0
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
RGE_Master_Moving_Object::RGE_Master_Moving_Object(RGE_Master_Moving_Object *other, int copyMembers) : RGE_Master_Animated_Object(other, 0)
{
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    if (copyMembers)
        copyFrom(other);
}

// 0x895140
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Moving_Object::RGE_Master_Moving_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
    : RGE_Master_Animated_Object(result, stream, sprites, sounds, 0)
{
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x88db70
float RGE_Master_Moving_Object::getMaxYawPerSecondMoving()
{
    return m_maxYawPerSecondMoving;
}

// 0x88dbd0
float RGE_Master_Moving_Object::getTurnRadius()
{
    return m_turnRadius;
}

// 0x88dbe0
float RGE_Master_Moving_Object::getTurnRadiusSpeed()
{
    return m_turnRadiusSpeed;
}

// 0x8952c0
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Moving_Object::RGE_Master_Moving_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Animated_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x895440, 0x895490 (deleting)
RGE_Master_Moving_Object::~RGE_Master_Moving_Object()
{
}

// 0x8954c0
float RGE_Master_Moving_Object::getAcceleration(int terrain)
{
    return FLT_MAX;
}

// 0x8954d0
// The animated object's upgrade, then the moving object's members up to
// +0x100 (not the turn's, +0x104 on).
void RGE_Master_Moving_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Animated_Object::upgradeTo(newMaster);
    RGE_Master_Moving_Object *other = (RGE_Master_Moving_Object *)newMaster;
    m_walkingSprite = other->m_walkingSprite;
    m_runningSprite = other->m_runningSprite;
    m_rotationSpeed = other->m_rotationSpeed;
    m_sizeClass = other->m_sizeClass;
    m_trackingObjectId = other->m_trackingObjectId;
    m_trackingMode = other->m_trackingMode;
    m_trackingDensity = other->m_trackingDensity;
    m_moveAlgorithm = other->m_moveAlgorithm;
}

// 0x895550
float RGE_Master_Moving_Object::getDeceleration(int terrain)
{
    return -FLT_MAX;
}

// 0x895560
RGE_Master_Static_Object *RGE_Master_Moving_Object::copy()
{
    return new RGE_Master_Moving_Object(this, 1);
}

// 0x8955f0
RGE_Static_Object *RGE_Master_Moving_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Moving_Object(this, owner, x, y, z, 1);
}

// 0x895700
float RGE_Master_Moving_Object::getSpeed(int unk)
{
    return m_speed;
}

// 0x895710
// Attribute 6, the rotation speed; the others the animated object's.
void RGE_Master_Moving_Object::setAttribute(float amount, unsigned char attribute)
{
    if (attribute != 6)
        RGE_Master_Animated_Object::setAttribute(amount, attribute);
    else
        m_rotationSpeed = amount;
}

// 0x895740
void RGE_Master_Moving_Object::addAttribute(float amount, unsigned char attribute)
{
    if (attribute != 6)
        RGE_Master_Animated_Object::addAttribute(amount, attribute);
    else
        m_rotationSpeed += amount;
}

// 0x895780
void RGE_Master_Moving_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    if (attribute != 6)
        RGE_Master_Animated_Object::multiplyAttribute(amount, attribute);
    else
        m_rotationSpeed *= amount;
}

// 0x8957c0
// The animated object's whole master, then the walking and running
// sprites by their numbers (-1 for none), the rotation speed, the
// tracking and the turning's numbers.
Result RGE_Master_Moving_Object::save(Stream *stream)
{
    int walkingSprite = m_walkingSprite == NULL ? -1 : (unsigned short)m_walkingSprite->m_id;
    int runningSprite = m_runningSprite == NULL ? -1 : (unsigned short)m_runningSprite->m_id;
    RESULT_CHECK(RGE_Master_Animated_Object::save(stream));
    RESULT_CHECK(stream->Write(&walkingSprite, 2));
    RESULT_CHECK(stream->Write(&runningSprite, 2));
    RESULT_CHECK(stream->Write(&m_rotationSpeed, 4));
    RESULT_CHECK(stream->Write(&m_sizeClass, 1));
    RESULT_CHECK(stream->Write(&m_trackingObjectId, 2));
    RESULT_CHECK(stream->Write(&m_trackingMode, 1));
    RESULT_CHECK(stream->Write(&m_trackingDensity, 4));
    RESULT_CHECK(stream->Write(&m_moveAlgorithm, 1));
    RESULT_CHECK(stream->Write(&m_turnRadius, 4));
    RESULT_CHECK(stream->Write(&m_turnRadiusSpeed, 4));
    RESULT_CHECK(stream->Write(&m_maxYawPerSecondMoving, 4));
    RESULT_CHECK(stream->Write(&m_stationaryYawRevolutionTime, 4));
    RESULT_CHECK(stream->Write(&m_maxYawPerSecondStationary, 4));
    return Result("", 0);
}

// 0x895cc0
// The turning speed, and the time of a whole turn (2 pi over it; none when
// it does not turn).
void RGE_Master_Moving_Object::setStationaryYawRevolutionTime(float turnSpeed)
{
    m_stationaryYawRevolutionTime = turnSpeed;
    if (turnSpeed == 0.0f)
        m_maxYawPerSecondStationary = FLT_MAX;
    else
        m_maxYawPerSecondStationary = 3.1415927f * 2.0f / turnSpeed;
}

// 0x895d20
// Slot 21: the turn's two values (+0x104, +0x108; neither 0) set, and the
// yaw's limit from them (2 pi over a whole turn's time); whether set.
// 0.947: the executable multiplies pi by 2 twice (2 * pi and pi * 2, the
// same value), where this build multiplies once and copies it; the tests,
// stores and divisions are the same.
int RGE_Master_Moving_Object::setTurnRadius(float turn, float turnTime)
{
    if (turn != 0.0f && turnTime != 0.0f) {
        m_turnRadius = turn;
        m_turnRadiusSpeed = turnTime;
        m_maxYawPerSecondMoving = 3.1415927f * 2.0f / (2.0f * 3.1415927f * turn / turnTime);
        return 1;
    }
    return 0;
}

// 0x895da0
// No rotation speed: the defaults, 0. Else, with a walking sprite and for
// any kind but 758, the turning speed is the rotation speed times the
// sprite's angles, and the limit at +0x10c that of a whole turn; 1.
int RGE_Master_Moving_Object::setTurningFromRotationSpeed()
{
    if (m_rotationSpeed == 0.0f) {
        m_turnRadius = 0.0f;
        m_turnRadiusSpeed = FLT_MAX;
        m_maxYawPerSecondMoving = FLT_MAX;
        m_stationaryYawRevolutionTime = 0.0f;
        m_maxYawPerSecondStationary = FLT_MAX;
        return 0;
    }
    if (m_walkingSprite == NULL || m_id == 758)
        return 0;
    setStationaryYawRevolutionTime(m_rotationSpeed * (float)m_walkingSprite->m_angleCount);
    m_maxYawPerSecondMoving = m_maxYawPerSecondStationary;
    return 1;
}

// 0x895e40
// The animated object's part, then the walking and running sprites (by
// number), the rotation, the tracking, and from version 10.28 the turning
// (before it, the defaults and slot 20).
// Exact: the version test in the executable's sense
// (lever bk: a NaN version takes the default).
Result RGE_Master_Moving_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    short walkingSprite;
    short runningSprite;

    RESULT_CHECK(RGE_Master_Animated_Object::load(stream, sprites, sounds));
    m_masterType = 30;
    RESULT_CHECK(stream->Read(&walkingSprite, 2));
    RESULT_CHECK(stream->Read(&runningSprite, 2));
    RESULT_CHECK(stream->Read(&m_rotationSpeed, 4));
    RESULT_CHECK(stream->Read(&m_sizeClass, 1));
    RESULT_CHECK(stream->Read(&m_trackingObjectId, 2));
    RESULT_CHECK(stream->Read(&m_trackingMode, 1));
    RESULT_CHECK(stream->Read(&m_trackingDensity, 4));
    RESULT_CHECK(stream->Read(&m_moveAlgorithm, 1));
    m_walkingSprite = (walkingSprite >= 0 ? (*sprites)[walkingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_runningSprite = (runningSprite >= 0 ? (*sprites)[runningSprite] : ref_ptr<RGE_Sprite>()).pointer;
    if (g_readVersion >= 10.28f) {
        RESULT_CHECK(stream->Read(&m_turnRadius, 4));
        RESULT_CHECK(stream->Read(&m_turnRadiusSpeed, 4));
        RESULT_CHECK(stream->Read(&m_maxYawPerSecondMoving, 4));
        RESULT_CHECK(stream->Read(&m_stationaryYawRevolutionTime, 4));
        RESULT_CHECK(stream->Read(&m_maxYawPerSecondStationary, 4));
    } else {
        m_turnRadius = 0.0f;
        m_turnRadiusSpeed = FLT_MAX;
        m_maxYawPerSecondMoving = FLT_MAX;
        m_stationaryYawRevolutionTime = 0.0f;
        m_maxYawPerSecondStationary = FLT_MAX;
        setTurningFromRotationSpeed();
    }
    return Result("", 0);
}

// 0x8964f0
// Reads what small_save (0x896a50) writes: the animated object's part,
// then the master type, 30, the members it does not write copied from
// the world's master of its copy's number, the turning's defaults set and
// the turning set from the rotation speed (slot 20), before the rotation
// speed is read.
Result RGE_Master_Moving_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                            MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Animated_Object::small_load(stream, worldMasters, sprites, sounds));
    RGE_Master_Moving_Object *other = static_cast<RGE_Master_Moving_Object *>(worldMasters[m_copyId]);
    m_masterType = 30;
    if (other != NULL) {
        m_walkingSprite = other->m_walkingSprite;
        m_runningSprite = other->m_runningSprite;
        m_rotationSpeed = other->m_rotationSpeed;
        m_sizeClass = other->m_sizeClass;
        m_trackingObjectId = other->m_trackingObjectId;
        m_trackingMode = other->m_trackingMode;
        m_trackingDensity = other->m_trackingDensity;
        m_moveAlgorithm = other->m_moveAlgorithm;
    }
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    setTurningFromRotationSpeed();
    RESULT_CHECK(stream->Read(&m_rotationSpeed, 4));
    return Result();
}

// 0x896770
// The animated object's line, then the walking and running sprites, the
// rotation speed and the tracking; the turn's values their defaults, then
// the turning set from the rotation speed (slot 20); 1.
int RGE_Master_Moving_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short walkingSprite;
    short runningSprite;
    short unk0xf4;
    short trackingMode;
    short unk0x100;

    RGE_Master_Animated_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 30;
    fscanf(infile, "%hd %hd %f %hd %hd %hd %f %hd", &walkingSprite, &runningSprite, &m_rotationSpeed, &unk0xf4,
           &m_trackingObjectId, &trackingMode, &m_trackingDensity, &unk0x100);
    m_sizeClass = static_cast<unsigned char>(unk0xf4);
    m_moveAlgorithm = static_cast<unsigned char>(unk0x100);
    m_trackingMode = static_cast<unsigned char>(trackingMode);
    m_walkingSprite = (walkingSprite >= 0 ? (*sprites)[walkingSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_runningSprite = (runningSprite >= 0 ? (*sprites)[runningSprite] : ref_ptr<RGE_Sprite>()).pointer;
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    setTurningFromRotationSpeed();
    return 1;
}

// 0x896990
int RGE_Master_Moving_Object::copyFrom(RGE_Master_Moving_Object *other)
{
    RGE_Master_Animated_Object::copyFrom(other);
    m_masterType = 30;
    m_walkingSprite = other->m_walkingSprite;
    m_runningSprite = other->m_runningSprite;
    m_rotationSpeed = other->m_rotationSpeed;
    m_sizeClass = other->m_sizeClass;
    m_trackingObjectId = other->m_trackingObjectId;
    m_trackingMode = other->m_trackingMode;
    m_trackingDensity = other->m_trackingDensity;
    m_moveAlgorithm = other->m_moveAlgorithm;
    m_turnRadius = 0.0f;
    m_turnRadiusSpeed = FLT_MAX;
    m_maxYawPerSecondMoving = FLT_MAX;
    m_stationaryYawRevolutionTime = 0.0f;
    m_maxYawPerSecondStationary = FLT_MAX;
    setTurningFromRotationSpeed();
    return 1;
}

// 0x896a50
// The animated object's part of a player's copy, then the rotation speed.
Result RGE_Master_Moving_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Animated_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_rotationSpeed, 4));
    return Result();
}
