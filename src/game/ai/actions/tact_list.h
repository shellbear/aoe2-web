// tact_list.h: TRIBE_Action_List (by RTTI; the virtual table 0x9b4bc0; 0xc
// bytes, nothing added): an RGE_Action_List (act_list.h) whose factories
// (slots 1 and 2) also know the game's own actions.
//
// Original path: not known; the class's code (0x4bd070-0x4be2ef) lies
// between tact_hous.cpp's and tact_mob.cpp's, where a tact_list.cpp sorts:
// the name is provisional. Partly reconstructed: the constructor and slots 1
// and 2.

#pragma once

#include "game/ai/actions/act_list.h"

class TRIBE_Action_List : public RGE_Action_List {
public:
    // 0x4bd070
    TRIBE_Action_List(RGE_Static_Object *object);
    // The destructor is the compiler's (0x4bd0d0; claimed in tact_list.cpp).
    RGE_Action *loadAction(Result *result, Stream *stream, short type) override; // slot 1, 0x4bd130
    RGE_Action *createAction(RGE_Task *task, RGE_Static_Object *target, float x, float y, float z) override; // slot 2, 0x4bd940
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Action_List) == 0xc, "");
#endif
