// ani_obj.h: RGE_Animated_Object (by RTTI; 0xc8 bytes, derived from
// RGE_Static_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9e7328); its members are not laid out yet.
//
// Original path: ani_obj.cpp, which the code passes
// (analysis/source_anchors.tsv). Partly reconstructed: the constructor from a
// master (0x88b070), which the master's make_new_obj calls, its set-up and
// its turn (slot 9), the save and the load (slots 12, 143) and the
// constructor from a stream (0x88b130).

#pragma once

#include <stddef.h>

#include "stat_obj.h"

class RGE_Master_Animated_Object;

class RGE_Animated_Object : public RGE_Static_Object {
public:
    // 0x88b070: the static object's part not set up, then the whole set up
    // when asked to.
    RGE_Animated_Object(RGE_Master_Animated_Object *master, WorldPlayerBase *owner, float x, float y, float z,
                        int setUp);
    // 0x88b130: the static object's part made empty (its constructor from
    // a stream without the load), then the whole read (slot 143) when
    // asked to.
    RGE_Animated_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    // Slot 0 (0x88b270 deleting): the compiler's, not declared:
    // the deleting one expands it and the subclasses' call the static
    // object's destructor (0x8b1450) directly, without the class's vtable
    // store, as the executable's do. The class's key function is recycle.
    void recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z) override;// slot 1, 0x88b380
    // Slot 9 (0x88b820): the static object's turn, then its dying sprite
    // played out (state 4, or 5 without one, then 5 when it has played),
    // its sprites stepped, and between its two standing sprites a change
    // at random each time the shown one comes round.
    unsigned char update() override;
    Result save(Stream *stream) override;                               // slot 12, 0x88b3e0
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x88b810
    void addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk) override; // slot 52, 0x88b5a0
    void removeTargetingObject(RGE_Static_Object *object) override;                  // slot 53, 0x88b3d0
    // Slot 69 (0x4b0460): its current speed (+0xc0; its sprites play at it).
    float getCurrentSpeed() override;
    // Slot 143 (0x88b5b0): the static object's load, then its type (20)
    // and its sprites' speed, as slot 12 wrote it.
    Result load(Stream *stream, class BaseWorld *world) override;
    // Sets a new object up from its master (the static object's init with
    // the animated master: a slot of its own).
    virtual int init(RGE_Master_Animated_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 195, 0x88b770; 1
    float m_currentSpeed;               // +0xc0, the speed its sprites play at (the Definitive Edition's mCurrentSpeed)
    int unk_0xc4;                       // +0xc4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Animated_Object) == 0xc8, "");
#endif
