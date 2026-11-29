// obj_list.h: the lists of the world's objects. RGE_Object_List (the
// world's seven lists, a tile's) is a list of nodes linked both ways;
// RGE_Player_Object_List (a player's three, through TRIBE_Object_List) is an
// array that grows, each object keeping the address of its place in it;
// ObjectArray (a group's, the objects an object carries) is the same array
// with no virtual function and no link back.
//
// Original path: not known; obj_list.cpp is provisional (the code lies at
// 0x8af530 to 0x8b0b80, in front of stat_obj.cpp's; the Definitive Edition
// has Game/objects/Types/ObjectList.cpp). The class names
// RGE_Object_List, RGE_Player_Object_List and TRIBE_Object_List are from
// RTTI; ObjectArray and every other name is ours. Not reconstructed yet:
// ObjectArray's destructor (0x4ca390).

#pragma once

#include <stddef.h>

#include "engine/result.h"

class RGE_Static_Object;
class Stream;
class World;


// An array of objects that grows by a step. 0x14 bytes, no virtual
// function: a group's members (an object's +0x24) and what an object carries
// (+0x28).
class ObjectArray {
public:
    ObjectArray(int size, int step);                            // 0x8af530
    ~ObjectArray();                                             // 0x4ca390

    void add(RGE_Static_Object *object);                        // 0x8af6b0
    // The objects of a master's number (or else of a group, or else of the
    // master's +0x94), in a state (any for one below 0), standing in a
    // rectangle of tiles (anywhere when x1 is below 0): their number, and
    // the objects themselves into `objects` when it is not NULL.
    int count(int masterId, int group, int state, int x1, int y1, int x2, int y2, int kind,
              RGE_Static_Object **objects);                     // 0x8af710
    void grow();                                                // 0x8af890
    // Takes an object out (the last takes its place), unless the array is
    // locked.
    void remove(RGE_Static_Object *object);                     // 0x8afe60

    RGE_Static_Object **m_objects;      // +0x0
    int m_count;                        // +0x4
    int m_capacity;                     // +0x8
    int m_step;                         // +0xc
    bool m_locked;                      // +0x10
};

// A node of RGE_Object_List: 0x10 bytes, made zeroed (calloc).
struct ObjectListNode {
    RGE_Static_Object *m_object;        // +0x0
    ObjectListNode *m_next;             // +0x4
    ObjectListNode *m_previous;         // +0x8
    int unk_0xc;                        // +0xc
};

// 0x10 bytes. The world has seven (BaseWorld +0x128), a tile one.
class RGE_Object_List {
public:
    RGE_Object_List();                                          // 0x8af570
    // Slot 0: an object of a saved game made by its class, which adds
    // itself to its owner's lists (the player's list's code: the linker
    // folded the two).
    virtual Result load(unsigned char type, Stream *stream, World *world); // slot 0, 0x8af9e0
    // Deletes its objects, then frees its nodes.
    virtual ~RGE_Object_List();                                 // slot 1, 0x8af5e0 (0x8af680 deleting)

    // A node for an object at the head of the list (NULL when there is no
    // memory).
    ObjectListNode *addNode(RGE_Static_Object *object);         // 0x8aff70
    // Frees the nodes, not the objects.
    void freeNodes();                                           // 0x8affc0
    RGE_Static_Object *findById(int id);                        // 0x8b0160
    // Moves an object's node to an index of the list.
    void moveTo(RGE_Static_Object *object, int index);          // 0x8b0670
    // Deletes the objects (each lets go of its node itself).
    void deleteAll();                                           // 0x8b0b80
    // Takes an object's node out and frees it (found from the head when
    // `node` is NULL; nothing when the object is not there).
    void removeNode(RGE_Static_Object *object, ObjectListNode *node); // 0x8b0bc0

    ObjectListNode *m_head;             // +0x4
    short m_count;                      // +0x8
    ObjectListNode *m_cursor;           // +0xc, a node a walk is at
};

// 0x18 bytes. A player's objects (WorldPlayerBase +0x18 to +0x20).
class RGE_Player_Object_List {
public:
    RGE_Player_Object_List(int size, int step);                 // 0x8af590
    // Not virtual: the player deletes its lists through this type.
    ~RGE_Player_Object_List() noexcept(false);                  // 0x8af660
    // Slot 0 (0x8af9e0): an object of a saved game made by its class (10
    // static, 20 animated, 25 doppleganger, 30 moving, 40 action, 50
    // combat, 60 missile; nothing for another), read whole; its failure is
    // the result.
    virtual Result load(unsigned char type, Stream *stream, World *world);

    // Adds an object at the end; returns its place (the object keeps it).
    RGE_Static_Object **add(RGE_Static_Object *object);          // 0x8af6e0
    // As ObjectArray::count.
    int count(int masterId, int group, int state, int x1, int y1, int x2, int y2, int kind,
              RGE_Static_Object **objects);                     // 0x8af7d0
    // Grows by the step, moving each object's link to its place.
    void grow();                                                // 0x8af900
    // The nth (from 1) of a master's number.
    RGE_Static_Object *findNth(int masterId, int nth);          // 0x8af990
    // Deletes the objects; the list is locked meanwhile.
    void deleteAll();                                           // 0x8afe20
    // Takes an object out, by its place when it is known (the last takes
    // its place and is told so).
    void remove(RGE_Static_Object *object, RGE_Static_Object **entry); // 0x8afeb0
    // Lets each object whose slot 9 says so go (slot 2).
    void updateObjects();                                        // 0x8aff30
    // The nearest to a place of a group (or the first, without a place), in
    // a state when asked, in the zone of the place when `zone` is given.
    RGE_Static_Object *findByGroup(int group, float x, float y, char checkState, unsigned char state,
                                   RGE_Static_Object *zone);    // 0x8b0000
    RGE_Static_Object *findById(int id);                        // 0x8b0190
    // As findByGroup, by a master's number.
    RGE_Static_Object *findObject(int masterId, float x, float y, char checkState, unsigned char state,
                                  RGE_Static_Object *zone);     // 0x8b01d0
    // As findObject, of either of two masters.
    RGE_Static_Object *findObject(int masterId, int masterId2, float x, float y, char checkState, unsigned char state,
                                  RGE_Static_Object *zone);     // 0x8b0330
    // The nearest built one of a master's number (state 2, at least a fifth
    // of its hit points).
    RGE_Static_Object *findBuilt(int masterId, float x, float y); // 0x8b05a0
    // 0x8b0c30: what a saved game keeps of the list (the player's save,
    // 0x751cd8 and the two after, calls it for its three): its capacity and
    // step, each object's save (slot 12, which starts with its type), then
    // a 0 byte to end it.
    Result save(Stream *stream);
    // 0x8b0a10: each object's rehook once every object of a saved game is
    // read (the player's afterLoad).
    Result rehook();
    // 0x8b0710 (the Definitive Edition's read): the list read back from a
    // saved game, what save wrote (the players' slot 23).
    Result read(Stream *stream, World *world);

    RGE_Static_Object **m_list;         // +0x4
    int m_count;                        // +0x8
    int m_capacity;                     // +0xc
    int m_step;                         // +0x10
    bool m_deleting;                    // +0x14
};

// A player's list of its objects (nothing of its own): 0x18 bytes.
class TRIBE_Object_List : public RGE_Player_Object_List {
public:
    TRIBE_Object_List(int size, int step);                      // 0x8d2180
    // Slot 0 (0x8d21e0): the TRIBE objects' classes (70 combat, 80
    // building), the base's for the others.
    Result load(unsigned char type, Stream *stream, World *world) override;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ObjectArray, m_locked) == 0x10, "");
static_assert(sizeof(ObjectArray) == 0x14, "");
static_assert(sizeof(ObjectListNode) == 0x10, "");
static_assert(offsetof(RGE_Object_List, m_head) == 0x4, "");
static_assert(offsetof(RGE_Object_List, m_count) == 0x8, "");
static_assert(sizeof(RGE_Object_List) == 0x10, "");
static_assert(offsetof(RGE_Player_Object_List, m_list) == 0x4, "");
static_assert(offsetof(RGE_Player_Object_List, m_deleting) == 0x14, "");
static_assert(sizeof(RGE_Player_Object_List) == 0x18, "");
static_assert(sizeof(TRIBE_Object_List) == 0x18, "");
#endif
