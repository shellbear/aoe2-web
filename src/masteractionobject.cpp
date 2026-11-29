// masteractionobject.cpp: the template of the objects that act (RGE_Master_Action_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; masteractionobject.cpp is provisional, after the class.

#include "masterobject.h"
#include "game/world/worldplayerbase.h"

#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"
#include "actn_obj.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "rgesound.h"
#include "task.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x88d600
RGE_Master_Action_Object::RGE_Master_Action_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                   short id, int load)
    : RGE_Master_Moving_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x88d680
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
RGE_Master_Action_Object::RGE_Master_Action_Object(RGE_Master_Action_Object *other, int copyMembers) : RGE_Master_Moving_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x88d6f0
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Action_Object::RGE_Master_Action_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
    : RGE_Master_Moving_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x88d840
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Action_Object::RGE_Master_Action_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Moving_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x88d990, 0x88d9e0 (deleting)
RGE_Master_Action_Object::~RGE_Master_Action_Object()
{
}

// 0x88da10
// The first work value of the first of its tasks of action 150 (the list
// is looked at up to a missing task).
void RGE_Master_Action_Object::setTaskWorkValue(float value)
{
    RGE_Task_List *tasks = m_tasks;
    if (tasks != NULL && tasks->m_tasks != NULL) {
        for (int i = 0; i < tasks->m_count && tasks->m_tasks[i] != NULL; i++) {
            if (tasks->m_tasks[i]->m_actionType == 150) {
                tasks->m_tasks[i]->m_workValue1 = value;
                return;
            }
        }
    }
}

// 0x88da60
// The moving object's upgrade, then the action object's members (not the
// run pattern), the list of tasks last.
void RGE_Master_Action_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Moving_Object::upgradeTo(newMaster);
    RGE_Master_Action_Object *other = (RGE_Master_Action_Object *)newMaster;
    m_defaultTaskId = other->m_defaultTaskId;
    m_searchRadius = other->m_searchRadius;
    m_workRate = other->m_workRate;
    m_dropSite[0] = other->m_dropSite[0];
    m_dropSite[1] = other->m_dropSite[1];
    m_taskSwapGroup = other->m_taskSwapGroup;
    m_attackSound = other->m_attackSound;
    m_moveSound = other->m_moveSound;
    m_tasks = other->m_tasks;
}

// 0x88daf0
RGE_Task_List *RGE_Master_Action_Object::createTaskList()
{
    return new RGE_Task_List();
}

// 0x88db80
RGE_Task *RGE_Master_Action_Object::getTaskByAction(int action)
{
    if (action != -1) {
        for (int i = 0; i < m_tasks->m_count; i++) {
            if (action == m_tasks->m_tasks[i]->m_actionType)
                return m_tasks->m_tasks[i];
        }
    }
    return NULL;
}

// 0x88dbf0
RGE_Task *RGE_Master_Action_Object::getTask(short id)
{
    if (id > -1 && id < m_tasks->m_count)
        return m_tasks->m_tasks[id];
    return NULL;
}

// 0x88dc20
RGE_Master_Static_Object *RGE_Master_Action_Object::copy()
{
    return new RGE_Master_Action_Object(this, 1);
}

// 0x88dcb0
RGE_Static_Object *RGE_Master_Action_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Action_Object(this, owner, x, y, z, 1);
}

// 0x88ddc0
// Attribute 13, the work rate; 23, the search radius; 109, the work value
// of its task of action 150; the others the moving object's.
void RGE_Master_Action_Object::setAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 13:
        m_workRate = amount;
        break;
    case 23:
        m_searchRadius = amount;
        break;
    case 109:
        setTaskWorkValue(amount);
        break;
    default:
        RGE_Master_Moving_Object::setAttribute(amount, attribute);
        break;
    }
}

// 0x88de10
// Attribute 109 sets the task's work value from the master's work rate
// raised by the amount (not the task's own), as the executable does.
void RGE_Master_Action_Object::addAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 13:
        m_workRate += amount;
        break;
    case 23:
        m_searchRadius += amount;
        break;
    case 109:
        setTaskWorkValue(m_workRate + amount);
        break;
    default:
        RGE_Master_Moving_Object::addAttribute(amount, attribute);
        break;
    }
}

// 0x88de90
// Attribute 109: the master's work rate multiplied, as in slot 3.
void RGE_Master_Action_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 13:
        m_workRate *= amount;
        break;
    case 23:
        m_searchRadius *= amount;
        break;
    case 109:
        setTaskWorkValue(m_workRate * amount);
        break;
    default:
        RGE_Master_Moving_Object::multiplyAttribute(amount, attribute);
        break;
    }
}

// 0x88df10
void RGE_Master_Action_Object::playCommandSound(WorldPlayerBase *player)
{
    if (m_attackSound == NULL)
        return;
    if (player != NULL)
        m_attackSound->play(1, 0, 0, (short)player->m_civilization.pointer->m_id, player->m_culture);
    else
        m_attackSound->play(1, 0, 0, -1, -1);
}

// 0x88df60
void RGE_Master_Action_Object::playMoveSound(WorldPlayerBase *player)
{
    if (m_moveSound == NULL)
        return;
    if (player != NULL)
        m_moveSound->play(1, 0, 0, (short)player->m_civilization.pointer->m_id, player->m_culture);
    else
        m_moveSound->play(1, 0, 0, -1, -1);
}

// 0x88dfb0
// The moving object's whole master, then the default task, the search
// radius, the work rate, the drop sites, the task swap group, the attack
// and move sounds by their numbers (-1 for none) and the run pattern.
Result RGE_Master_Action_Object::save(Stream *stream)
{
    int attackSound = -1;
    int moveSound = -1;
    RESULT_CHECK(RGE_Master_Moving_Object::save(stream));
    if (m_attackSound != NULL)
        attackSound = (unsigned short)m_attackSound->m_id;
    if (m_moveSound != NULL)
        moveSound = (unsigned short)m_moveSound->m_id;
    RESULT_CHECK(stream->Write(&m_defaultTaskId, 2));
    RESULT_CHECK(stream->Write(&m_searchRadius, 4));
    RESULT_CHECK(stream->Write(&m_workRate, 4));
    RESULT_CHECK(stream->Write(&m_dropSite[0], 2));
    RESULT_CHECK(stream->Write(&m_dropSite[1], 2));
    RESULT_CHECK(stream->Write(&m_taskSwapGroup, 1));
    RESULT_CHECK(stream->Write(&attackSound, 2));
    RESULT_CHECK(stream->Write(&moveSound, 2));
    RESULT_CHECK(stream->Write(&m_runPattern, 1));
    return Result("", 0);
}

// 0x88e3b0
// The moving object's part, then the default task, the search radius, the
// work rate, the drop sites, the swap group, the attack and move sounds (the
// move sound is the attack's before version 6.92) and the run pattern. A
// data file before version 11.24 has the kind's tasks here: they are read
// into a list of the class's and thrown away. The tasks are the world's list
// of the kind's number.
// The version tests in the executable's sense (lever bk: a NaN
// version takes the default, as its jb does). The task list's
// test is `v < 11.24` (the executable's comiss 11.24, v; jbe skips the
// body on a NaN), not `!(v >= 11.24)`, which read the old list on a NaN.
Result RGE_Master_Action_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    short attackSound;
    short moveSound;

    RESULT_CHECK(RGE_Master_Moving_Object::load(stream, sprites, sounds));
    m_masterType = 40;
    RESULT_CHECK(stream->Read(&m_defaultTaskId, 2));
    RESULT_CHECK(stream->Read(&m_searchRadius, 4));
    RESULT_CHECK(stream->Read(&m_workRate, 4));
    RESULT_CHECK(stream->Read(&m_dropSite[0], 2));
    RESULT_CHECK(stream->Read(&m_dropSite[1], 2));
    RESULT_CHECK(stream->Read(&m_taskSwapGroup, 1));
    RESULT_CHECK(stream->Read(&attackSound, 2));
    if (g_readVersion >= 6.92f) {
        RESULT_CHECK(stream->Read(&moveSound, 2));
    } else {
        moveSound = attackSound;
    }
    RESULT_CHECK(stream->Read(&m_runPattern, 1));
    m_attackSound = static_cast<RGE_Sound *>((attackSound >= 0 ? (*sounds)[attackSound] : ref_ptr<RefCounted>()).pointer);
    m_moveSound = static_cast<RGE_Sound *>((moveSound >= 0 ? (*sounds)[moveSound] : ref_ptr<RefCounted>()).pointer);
    if (g_readVersion < 11.24f) {
        m_tasks = createTaskList();
        m_tasks->load(stream, sprites, sounds);
        if (m_tasks != NULL)
            delete m_tasks;
    }
    m_tasks = g_game->world.get()->m_taskLists[m_id];
    return Result("", 0);
}

// 0x88e960
// Reads what small_save (0x88ef40) writes: the moving object's part, then
// the master type, 40, the members it does not write copied from the
// world's master of its copy's number, the tasks the world's list of that
// number, the search radius and the work rate (each read as an int).
// Same 0.912: the reads, the copies and the stores match in order; the
// executable keeps the work rate's address in a frame slot and puts the
// base's failure path out of line: layout only (two attempts).
Result RGE_Master_Action_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                            MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Moving_Object::small_load(stream, worldMasters, sprites, sounds));
    RGE_Master_Action_Object *other = static_cast<RGE_Master_Action_Object *>(worldMasters[m_copyId]);
    m_masterType = 40;
    if (other != NULL) {
        m_defaultTaskId = other->m_defaultTaskId;
        m_searchRadius = other->m_searchRadius;
        m_workRate = other->m_workRate;
        m_dropSite[0] = other->m_dropSite[0];
        m_dropSite[1] = other->m_dropSite[1];
        m_taskSwapGroup = other->m_taskSwapGroup;
        m_attackSound = other->m_attackSound;
        m_moveSound = other->m_moveSound;
        m_runPattern = other->m_runPattern;
    }
    m_tasks = g_game->world.get()->m_taskLists[m_copyId];
    RESULT_CHECK(SRead("", 0, "&search_radius", stream, (int *)&m_searchRadius));
    RESULT_CHECK(SRead("", 0, "&work_rate", stream, (int *)&m_workRate));
    return Result("", 0);
}

// 0x88ec60
// The moving object's line, then the search radius, the work rate, the
// drop sites, the task swap group, the attack and move sounds and the run
// pattern; the tasks are the world's list of its copy's number, the
// default task the first of them marked so (-1 for none); 1.
int RGE_Master_Action_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short taskSwapGroup;
    short attackSound;
    short moveSound;
    short runPattern;

    RGE_Master_Moving_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 40;
    fscanf(infile, "%f %f %hd %hd %hd %hd %hd %hd", &m_searchRadius, &m_workRate, &m_dropSite[0], &m_dropSite[1],
           &taskSwapGroup, &attackSound, &moveSound, &runPattern);
    m_taskSwapGroup = static_cast<unsigned char>(taskSwapGroup);
    m_runPattern = static_cast<unsigned char>(runPattern);
    m_attackSound =
        static_cast<RGE_Sound *>((attackSound >= 0 ? (*sounds)[attackSound] : ref_ptr<RefCounted>()).pointer);
    m_moveSound = static_cast<RGE_Sound *>((moveSound >= 0 ? (*sounds)[moveSound] : ref_ptr<RefCounted>()).pointer);
    m_tasks = g_game->world.get()->m_taskLists[m_copyId];
    m_defaultTaskId = -1;
    for (int i = 0; i < m_tasks->m_count; i++) {
        if (m_tasks->m_tasks[i]->m_isDefault) {
            m_defaultTaskId = i;
            break;
        }
    }
    return 1;
}

// 0x88eea0
int RGE_Master_Action_Object::copyFrom(RGE_Master_Action_Object *other)
{
    RGE_Master_Moving_Object::copyFrom(other);
    m_masterType = 40;
    m_defaultTaskId = other->m_defaultTaskId;
    m_searchRadius = other->m_searchRadius;
    m_workRate = other->m_workRate;
    m_dropSite[0] = other->m_dropSite[0];
    m_dropSite[1] = other->m_dropSite[1];
    m_taskSwapGroup = other->m_taskSwapGroup;
    m_attackSound = other->m_attackSound;
    m_moveSound = other->m_moveSound;
    m_runPattern = other->m_runPattern;
    m_tasks = other->m_tasks;
    return 1;
}

// 0x88ef40
// The moving object's part of a player's copy, then the search radius and
// the work rate.
Result RGE_Master_Action_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Moving_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_searchRadius, 4));
    RESULT_CHECK(outfile->Write(&m_workRate, 4));
    return Result("", 0);
}
