// obj_list.cpp: the lists of the world's objects (obj_list.h).

#include "obj_list.h"

#include <stdlib.h>

#include "actn_obj.h"
#include "ani_obj.h"
#include "comb_obj.h"
#include "dopl_obj.h"
#include "game/baseworld.h"
#include "game/world.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "miss_obj.h"
#include "move_obj.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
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

// 0x8af530
ObjectArray::ObjectArray(int size, int step)
{
    m_step = step;
    m_capacity = size;
    m_objects = new RGE_Static_Object *[size];
    m_count = 0;
    m_locked = false;
}

// 0x4ca390 (the code of identical destructors of other files' arrays, folded)
ObjectArray::~ObjectArray()
{
    delete[] m_objects;
}

// 0x8af570
RGE_Object_List::RGE_Object_List() : m_head(NULL), m_count(0), m_cursor(NULL)
{
}

// 0x8af590
RGE_Player_Object_List::RGE_Player_Object_List(int size, int step)
{
    m_step = step;
    m_capacity = size;
    m_list = new RGE_Static_Object *[size];
    m_count = 0;
    m_deleting = false;
}

// 0x8af5e0, 0x8af680 (deleting)
RGE_Object_List::~RGE_Object_List()
{
    ObjectListNode *node = m_head;
    if (node != NULL) {
        do {
            RGE_Static_Object *object = node->m_object;
            node = node->m_next;
            if (object != NULL)
                delete object;
        } while (node != NULL);
        while (m_head != NULL) {
            ObjectListNode *next = m_head->m_next;
            free(m_head);
            m_head = next;
        }
    }
    m_count = 0;
}

// 0x8af660
RGE_Player_Object_List::~RGE_Player_Object_List() noexcept(false)
{
    deleteAll();
    delete[] m_list;
}

// 0x8af6b0
// 0.88: the executable keeps `this` in a second register across grow() and
// stores through a computed address; the same in RGE_Player_Object_List::add.
void ObjectArray::add(RGE_Static_Object *object)
{
    if (m_count == m_capacity)
        grow();
    m_objects[m_count++] = object;
}

// 0x8af6e0
RGE_Static_Object **RGE_Player_Object_List::add(RGE_Static_Object *object)
{
    if (m_count == m_capacity)
        grow();
    RGE_Static_Object **entry = &m_list[m_count];
    *entry = object;
    m_count++;
    return entry;
}

// 0x8af710
// 0.89: the executable keeps the count of found objects in its frame and the
// group in a register; the tests and their order match (the same in
// RGE_Player_Object_List::count).
int ObjectArray::count(int masterId, int group, int state, int x1, int y1, int x2, int y2, int kind,
                       RGE_Static_Object **objects)
{
    int found = 0;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_objects[i];
        if (state >= 0 && object->m_state != state)
            continue;
        if (masterId >= 0) {
            if (object->m_master->m_id != masterId)
                continue;
        } else {
            if (group >= 0 && object->m_master->m_objectClass != group)
                continue;
            if (group < 0 && kind >= 0 && object->m_master->m_combatLevel != kind)
                continue;
        }
        if (x1 < 0 || ((int)object->m_x >= x1 && (int)object->m_y >= y1 && (int)object->m_x <= x2 &&
                       (int)object->m_y <= y2)) {
            if (objects != NULL)
                objects[found] = object;
            found++;
        }
    }
    return found;
}

// 0x8af7d0
// 0.889: the tests and their order follow the executable's; it keeps the list
// in the frame and tests the class's sign twice where this build branches once
// (layout only).
int RGE_Player_Object_List::count(int masterId, int group, int state, int x1, int y1, int x2, int y2, int kind,
                                  RGE_Static_Object **objects)
{
    int found = 0;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        if (state >= 0 && object->m_state != state)
            continue;
        if (masterId >= 0) {
            if (object->m_master->m_id != masterId)
                continue;
        } else {
            if (group >= 0 && object->m_master->m_objectClass != group)
                continue;
            if (group < 0 && kind >= 0 && object->m_master->m_combatLevel != kind)
                continue;
        }
        if (x1 < 0 || ((int)object->m_x >= x1 && (int)object->m_y >= y1 && (int)object->m_x <= x2 &&
                       (int)object->m_y <= y2)) {
            if (objects != NULL)
                objects[found] = object;
            found++;
        }
    }
    return found;
}

// 0x8af890
// The objects are copied byte by byte.
void ObjectArray::grow()
{
    int capacity = m_capacity + m_step;
    RGE_Static_Object **objects = new RGE_Static_Object *[capacity];
    char *to = reinterpret_cast<char *>(objects);
    const char *from = reinterpret_cast<const char *>(m_objects);
    unsigned int size = m_count * 4;
    for (unsigned int i = 0; i < size; i++)
        to[i] = from[i];
    delete[] m_objects;
    m_objects = objects;
    m_capacity = capacity;
}

// 0x8af900
void RGE_Player_Object_List::grow()
{
    int capacity = m_capacity + m_step;
    RGE_Static_Object **list = new RGE_Static_Object *[capacity];
    for (int i = 0; i < capacity; i++) {
        if (i >= m_count)
            break;
        RGE_Static_Object *object = m_list[i];
        list[i] = object;
        if (object->m_listEntry == &m_list[i])
            object->m_listEntry = &list[i];
    }
    delete[] m_list;
    m_list = list;
    m_capacity = capacity;
}

// 0x8af990
// 0.935 (two attempts): the same tests in the same order; the executable
// returns NULL twice, before the loop for an empty list and after it, where
// this build shares one way out (layout only).
RGE_Static_Object *RGE_Player_Object_List::findNth(int masterId, int nth)
{
    nth--;
    for (int i = 0; i < m_count; i++) {
        if (m_list[i]->m_master->m_id == masterId) {
            if (nth <= 0)
                return m_list[i];
            nth--;
        }
    }
    return NULL;
}

// 0x8af9e0
Result RGE_Player_Object_List::load(unsigned char type, Stream *stream, World *world)
{
    Result result;
    switch (type) {
    case 10:
        new RGE_Static_Object(&result, stream, world, 1);
        break;
    case 20:
        new RGE_Animated_Object(&result, stream, world, 1);
        break;
    case 25:
        new RGE_Doppleganger_Object(&result, stream, world, 1);
        break;
    case 30:
        new RGE_Moving_Object(&result, stream, world, 1);
        break;
    case 40:
        new RGE_Action_Object(&result, stream, world, 1);
        break;
    case 50:
        new RGE_Combat_Object(&result, stream, world, 1);
        break;
    case 60:
        new RGE_Missile_Object(&result, stream, world, 1);
        break;
    }
    RESULT_CHECK(result);
    return Result();
}

// The world's lists' slot 0: the same code (see the header).
Result RGE_Object_List::load(unsigned char type, Stream *stream, World *world)
{
    Result result;
    switch (type) {
    case 10:
        new RGE_Static_Object(&result, stream, world, 1);
        break;
    case 20:
        new RGE_Animated_Object(&result, stream, world, 1);
        break;
    case 25:
        new RGE_Doppleganger_Object(&result, stream, world, 1);
        break;
    case 30:
        new RGE_Moving_Object(&result, stream, world, 1);
        break;
    case 40:
        new RGE_Action_Object(&result, stream, world, 1);
        break;
    case 50:
        new RGE_Combat_Object(&result, stream, world, 1);
        break;
    case 60:
        new RGE_Missile_Object(&result, stream, world, 1);
        break;
    }
    RESULT_CHECK(result);
    return Result();
}

// 0x8afe20
void RGE_Player_Object_List::deleteAll()
{
    m_deleting = true;
    for (int i = 0; i < m_count; i++) {
        if (m_list[i] != NULL)
            delete m_list[i];
    }
    m_count = 0;
    m_deleting = false;
}

// 0x8afe60
void ObjectArray::remove(RGE_Static_Object *object)
{
    if (m_locked)
        return;
    for (int i = 0; i < m_count; i++) {
        if (m_objects[i] == object) {
            m_count--;
            if (i < m_count)
                m_objects[i] = m_objects[m_count];
            return;
        }
    }
}

// 0x8afeb0
void RGE_Player_Object_List::remove(RGE_Static_Object *object, RGE_Static_Object **entry)
{
    if (m_deleting)
        return;
    if (entry == NULL) {
        for (int i = 0; i < m_count; i++) {
            if (m_list[i] == object) {
                m_count--;
                if (i < m_count) {
                    m_list[i] = m_list[m_count];
                    m_list[i]->m_listEntry = &m_list[i];
                }
                return;
            }
        }
    } else {
        m_count--;
        int i = entry - m_list;
        if (i < m_count) {
            m_list[i] = m_list[m_count];
            m_list[i]->m_listEntry = &m_list[i];
        }
    }
}

// 0x8aff30
void RGE_Player_Object_List::updateObjects()
{
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        if (object->update()) {
            object->destroy();
            i--;
        }
    }
}

// 0x8aff70
ObjectListNode *RGE_Object_List::addNode(RGE_Static_Object *object)
{
    ObjectListNode *node = static_cast<ObjectListNode *>(calloc(1, sizeof(ObjectListNode)));
    if (node == NULL)
        return NULL;
    node->m_next = m_head;
    node->m_previous = NULL;
    if (m_head != NULL)
        m_head->m_previous = node;
    node->m_object = object;
    m_count++;
    m_head = node;
    return node;
}

// 0x8affc0
void RGE_Object_List::freeNodes()
{
    ObjectListNode *node = m_head;
    while (node != NULL) {
        ObjectListNode *next = node->m_next;
        free(node);
        node = next;
    }
    m_head = NULL;
    m_count = 0;
    m_cursor = NULL;
}

// 0x8b0000
// 0.944: the zone is compared as an unsigned short, as the executable does;
// the executable keeps the nearest distance in a register across the zone's
// call where this build reloads it (layout only).
RGE_Static_Object *RGE_Player_Object_List::findByGroup(int group, float x, float y, char checkState, unsigned char state,
                                                       RGE_Static_Object *zone)
{
    int area;
    if (x > -1.0f && y > -1.0f && zone != NULL)
        area = (unsigned short)zone->getZone((int)x, (int)y);
    else
        area = -1;
    float nearest = -1.0f;
    RGE_Static_Object *found = NULL;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        if (object != NULL && object->m_master->m_objectClass == group &&
            (checkState == 0 || object->m_state == state)) {
            if (x == -1.0f)
                return object;
            if (y == -1.0f)
                return object;
            if (area <= -1 || (unsigned short)zone->getZone((int)object->m_x, (int)object->m_y) == area) {
                float dy = y - object->m_y;
                float dx = x - object->m_x;
                float distance = dy * dy + dx * dx;
                if (nearest == -1.0f || distance < nearest) {
                    nearest = distance;
                    found = object;
                }
            }
        }
    }
    return found;
}

// 0x8b0160
RGE_Static_Object *RGE_Object_List::findById(int id)
{
    for (ObjectListNode *node = m_head; node != NULL; node = node->m_next) {
        RGE_Static_Object *object = node->m_object;
        if (object != NULL && object->m_id == id)
            return object;
    }
    return NULL;
}

// 0x8b0190
RGE_Static_Object *RGE_Player_Object_List::findById(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_list[i]->m_id == id)
            return m_list[i];
    }
    return NULL;
}

// 0x8b01d0
// 0.943: as findByGroup (0x8b0000): the nearest distance's register (layout
// only).
RGE_Static_Object *RGE_Player_Object_List::findObject(int masterId, float x, float y, char checkState, unsigned char state,
                                                      RGE_Static_Object *zone)
{
    int area;
    if (x > -1.0f && y > -1.0f && zone != NULL)
        area = (unsigned short)zone->getZone((int)x, (int)y);
    else
        area = -1;
    float nearest = -1.0f;
    RGE_Static_Object *found = NULL;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        if (object->m_master->m_id == masterId && (checkState == 0 || object->m_state == state)) {
            if (x == -1.0f)
                return object;
            if (y == -1.0f)
                return object;
            if (area <= -1 || (unsigned short)zone->getZone((int)object->m_x, (int)object->m_y) == area) {
                float dy = y - object->m_y;
                float dx = x - object->m_x;
                float distance = dy * dy + dx * dx;
                if (nearest == -1.0f || distance < nearest) {
                    nearest = distance;
                    found = object;
                }
            }
        }
    }
    return found;
}

// 0x8b0330
// The zone object (when given) must also reach the object: a way from its
// place to within the two radii of the object's, by the region map of its
// terrain restriction (none: any), found or only the nearest region (1, 0)
// reached.
RGE_Static_Object *RGE_Player_Object_List::findObject(int masterId, int masterId2, float x, float y, char checkState,
                                                      unsigned char state, RGE_Static_Object *zone)
{
    int area;
    if (zone != NULL && x > -1.0f && y > -1.0f)
        area = (unsigned short)zone->getZone((int)x, (int)y);
    else
        area = -1;
    RGE_Static_Object *found = NULL;
    float nearest = -1.0f;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        int id = object->m_master->m_id;
        if ((id != masterId && id != masterId2) || (checkState != 0 && object->m_state != state))
            continue;
        if (x == -1.0f && y == -1.0f)
            return object;
        if (area > -1 && (unsigned short)zone->getZone((int)object->m_x, (int)object->m_y) != area)
            continue;
        if (zone != NULL) {
            TerrainRegionMap *regions = zone->m_owner->m_world->m_regionMaps->findFor(zone->m_master);
            if (regions != NULL) {
                UnitPath way;
                unsigned char reached = regions->findPath(&way, zone->m_x, zone->m_y, object->m_x, object->m_y,
                                                          object->m_master->m_radiusX + zone->m_master->m_radiusX,
                                                          0.0f, 0, 0, NULL);
                if (reached != 0 && reached != 1)
                    continue;
            }
        }
        float dx = x - object->m_x;
        float dy = y - object->m_y;
        float distance = dy * dy + dx * dx;
        if (nearest == -1.0f || distance < nearest) {
            nearest = distance;
            found = object;
        }
    }
    return found;
}

// 0x8b05a0
// The hit points' test in the executable's sense (a value that is
// not a number passes it, as there): exact.
RGE_Static_Object *RGE_Player_Object_List::findBuilt(int masterId, float x, float y)
{
    RGE_Static_Object *found = NULL;
    float nearest = -1.0f;
    for (int i = 0; i < m_count; i++) {
        RGE_Static_Object *object = m_list[i];
        if (object->m_master->m_id == masterId && object->m_state == 2 &&
            !((float)object->m_master->m_hitPoints * 0.2f > object->m_hitPoints)) {
            if (x == -1.0f)
                return object;
            if (y == -1.0f)
                return object;
            float dy = y - object->m_y;
            float dx = x - object->m_x;
            float distance = dy * dy + dx * dx;
            if (nearest == -1.0f || distance < nearest) {
                found = object;
                nearest = distance;
            }
        }
    }
    return found;
}

// 0x8b0670
void RGE_Object_List::moveTo(RGE_Static_Object *object, int index)
{
    ObjectListNode *node = m_head;
    ObjectListNode *moved = NULL;
    ObjectListNode *at = NULL;
    int i = 0;
    if (node == NULL)
        return;
    do {
        if (moved != NULL && at != NULL)
            break;
        if (node->m_object == object)
            moved = node;
        if (i == index)
            at = node;
        node = node->m_next;
        i++;
    } while (node != NULL);
    if (moved == NULL || at == NULL || moved == at)
        return;
    // Out of the list...
    ObjectListNode *next = NULL;
    if (moved->m_next != NULL) {
        moved->m_next->m_previous = moved->m_previous;
        next = moved->m_next;
    }
    if (moved->m_previous == NULL)
        m_head = next;
    else
        moved->m_previous->m_next = next;
    // ... and in after `at`.
    next = NULL;
    if (at->m_next != NULL) {
        at->m_next->m_previous = moved;
        next = at->m_next;
    }
    moved->m_next = next;
    moved->m_previous = at;
    at->m_next = moved;
}

// 0x8b0710
// What save wrote, read back: from 10.98 the capacity and step, the list
// made anew at that capacity; then each object by its type (slot 0) until
// a type of 0.
// 0.857: the reads, the version test, the stores and the calls match in
// order; the executable shares the failed reads' return at the end of the
// function (layout; two forms tried).
Result RGE_Player_Object_List::read(Stream *stream, World *world)
{
    if (g_readVersion >= 10.98f) {
        RESULT_CHECK(stream->Read(&m_capacity, 4));
        RESULT_CHECK(stream->Read(&m_step, 4));
        if (m_list != NULL)
            delete[] m_list;
        m_list = new RGE_Static_Object *[m_capacity];
        m_deleting = false;
    }
    m_count = 0;
    unsigned char type;
    for (;;) {
        RESULT_CHECK(stream->Read(&type, 1));
        if (type == 0)
            return Result();
        RESULT_CHECK(load(type, stream, world));
    }
}

// 0x8b0a10
// Each object's rehook once every object of the game is read.
Result RGE_Player_Object_List::rehook()
{
    for (int i = 0; i < m_count; i++)
        RESULT_CHECK(m_list[i]->rehook());
    return Result();
}

// 0x8b0b80
void RGE_Object_List::deleteAll()
{
    ObjectListNode *node = m_head;
    while (node != NULL) {
        RGE_Static_Object *object = node->m_object;
        node = node->m_next;
        if (object != NULL)
            delete object;
    }
    m_head = NULL;
    m_count = 0;
    m_cursor = NULL;
}

// 0x8b0bc0
void RGE_Object_List::removeNode(RGE_Static_Object *object, ObjectListNode *node)
{
    if (m_head == NULL)
        return;
    if (node == NULL) {
        node = m_head;
        while (node->m_object != object) {
            node = node->m_next;
            if (node == NULL)
                return;
        }
    }
    if (node == m_cursor)
        m_cursor = node->m_next;
    if (node->m_previous != NULL)
        node->m_previous->m_next = node->m_next;
    else
        m_head = node->m_next;
    if (node->m_next != NULL)
        node->m_next->m_previous = node->m_previous;
    free(node);
    m_count--;
}

// 0x8b0c30
Result RGE_Player_Object_List::save(Stream *stream)
{
    unsigned char end = 0;
    RESULT_CHECK(stream->Write(&m_capacity, 4));
    RESULT_CHECK(stream->Write(&m_step, 4));
    for (int i = 0; i < m_count; i++)
        RESULT_CHECK(m_list[i]->save(stream));
    RESULT_CHECK(stream->Write(&end, 1));
    return Result();
}

// 0x8d2180
TRIBE_Object_List::TRIBE_Object_List(int size, int step) : RGE_Player_Object_List(size, step)
{
}

// 0x8d21e0
Result TRIBE_Object_List::load(unsigned char type, Stream *stream, World *world)
{
    Result result;
    if (type == 70)
        new TRIBE_Combat_Object(&result, stream, world, 1);
    else if (type == 80)
        new TRIBE_Building_Object(&result, stream, world, 1);
    else
        result = RGE_Player_Object_List::load(type, stream, world);
    RESULT_CHECK(result);
    return Result();
}
