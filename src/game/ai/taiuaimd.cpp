// taiuaimd.cpp: the game's unit AIs (taiuaimd.h). Partly reconstructed:
// the constructors, each class's idle (slot 56), the slot 57 overrides, the
// soldier's slot 53, every class's notifications (slot 55), the monk's
// searches (slots 59 and 60), the villager's slot 59 and the slots 41 of
// the villager and the siege weapon; the fishing ship's slot 16, the slot
// 48, 10, 19, 20 and 22 overrides, the monk's slot 49 and the siege
// weapon's 50.
//
// Not written here (the compiler's and the library's):
//   0x537d60               two of the unit AI modules' deleting
//   0x537dc0               destructors, one per size (folded)

#include "game/ai/taiuaimd.h"

#include <math.h>
#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "x87.h"
#include "actn_obj.h"
#include "comb_obj.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "game/ai/taiscript.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "obj_list.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "tmasterobject.h"

// 0x539460, below: whether an object is a ship.
static int isShip(RGE_Static_Object *object);

// 0x5361d0
TribeArtifactUnitAIModule::TribeArtifactUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 33;
    m_targetClasses = new int[33];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 4;
        m_targetClasses[2] = 0x1a;
        m_targetClasses[3] = 0x18;
        m_targetClasses[4] = 6;
        m_targetClasses[5] = 0x23;
        m_targetClasses[6] = 0x19;
        m_targetClasses[7] = 0x11;
        m_targetClasses[8] = 0xc;
        m_targetClasses[9] = 0x17;
        m_targetClasses[10] = 0x24;
        m_targetClasses[11] = 0x1c;
        m_targetClasses[12] = 0x12;
        m_targetClasses[13] = 0xd;
        m_targetClasses[14] = 0x16;
        m_targetClasses[15] = 0x14;
        m_targetClasses[16] = 2;
        m_targetClasses[17] = 0x15;
        m_targetClasses[18] = 0x2c;
        m_targetClasses[19] = 0x2e;
        m_targetClasses[20] = 0x2b;
        m_targetClasses[21] = 0x2d;
        m_targetClasses[22] = 0x2f;
        m_targetClasses[23] = 0x32;
        m_targetClasses[24] = 0x33;
        m_targetClasses[25] = 0x35;
        m_targetClasses[26] = 0x36;
        m_targetClasses[27] = 0x37;
        m_targetClasses[28] = 0x38;
        m_targetClasses[29] = 0x39;
        m_targetClasses[30] = 0x13;
        m_targetClasses[31] = 0x3b;
        m_targetClasses[32] = 0x3d;
    }
    m_state = 0;
    m_idleTimeout = 5000;
    setAdjustedIdleTimeout();
}

// 0x536420
TribeBuildingUnitAIModule::TribeBuildingUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 39;
    m_targetClasses = new int[39];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 3;
        m_targetClasses[2] = 4;
        m_targetClasses[3] = 0x1a;
        m_targetClasses[4] = 0x18;
        m_targetClasses[5] = 6;
        m_targetClasses[6] = 0x23;
        m_targetClasses[7] = 0x19;
        m_targetClasses[8] = 0x11;
        m_targetClasses[9] = 0xc;
        m_targetClasses[10] = 0x17;
        m_targetClasses[11] = 0x24;
        m_targetClasses[12] = 0x1c;
        m_targetClasses[13] = 0x12;
        m_targetClasses[14] = 0xd;
        m_targetClasses[15] = 0x1b;
        m_targetClasses[16] = 0x16;
        m_targetClasses[17] = 0x14;
        m_targetClasses[18] = 2;
        m_targetClasses[19] = 0x15;
        m_targetClasses[20] = 0x2c;
        m_targetClasses[21] = 0x2e;
        m_targetClasses[22] = 0x2b;
        m_targetClasses[23] = 0x2d;
        m_targetClasses[24] = 0x2f;
        m_targetClasses[25] = 0x32;
        m_targetClasses[26] = 0x33;
        m_targetClasses[27] = 0x35;
        m_targetClasses[28] = 0x36;
        m_targetClasses[29] = 0x37;
        m_targetClasses[30] = 0x38;
        m_targetClasses[31] = 0x39;
        m_targetClasses[32] = 0x13;
        m_targetClasses[33] = 0x3b;
        m_targetClasses[34] = 0x34;
        m_targetClasses[35] = 0x31;
        m_targetClasses[36] = 0x27;
        m_targetClasses[37] = 0x2a;
        m_targetClasses[38] = 0x3d;
    }
    m_state = 0;
}

// 0x5366c0
TribeCivilianUnitAIModule::TribeCivilianUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room), m_attackTimeout(4500)
{
    m_targetClassCount = 38;
    m_targetClasses = new int[38];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 3;
        m_targetClasses[1] = 7;
        m_targetClasses[2] = 8;
        m_targetClasses[3] = 9;
        m_targetClasses[4] = 0xa;
        m_targetClasses[5] = 0xf;
        m_targetClasses[6] = 0x11;
        m_targetClasses[7] = 0x12;
        m_targetClasses[8] = 0x20;
        m_targetClasses[9] = 0x21;
        m_targetClasses[10] = 0x1b;
        m_targetClasses[11] = 0x31;
        m_targetClasses[12] = 0x27;
        m_targetClasses[13] = 0x34;
        m_targetClasses[14] = 0x3a;
        m_targetClasses[15] = 0;
        m_targetClasses[16] = 4;
        m_targetClasses[17] = 0x1a;
        m_targetClasses[18] = 0x18;
        m_targetClasses[19] = 6;
        m_targetClasses[20] = 0x23;
        m_targetClasses[21] = 0x19;
        m_targetClasses[22] = 0xc;
        m_targetClasses[23] = 0x17;
        m_targetClasses[24] = 0x24;
        m_targetClasses[25] = 0x1c;
        m_targetClasses[26] = 0x16;
        m_targetClasses[27] = 0x2c;
        m_targetClasses[28] = 0x2e;
        m_targetClasses[29] = 0x2d;
        m_targetClasses[30] = 0x2f;
        m_targetClasses[31] = 0x32;
        m_targetClasses[32] = 0x34;
        m_targetClasses[33] = 0x37;
        m_targetClasses[34] = 0x38;
        m_targetClasses[35] = 0x39;
        m_targetClasses[36] = 0x13;
        m_targetClasses[37] = 0x3d;
    }
    m_state = 0;
}

// 0x536950
TribeElephantUnitAIModule::TribeElephantUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_state = 0;
    m_originX = object->m_x;
    m_originY = object->m_y;
    m_originZ = object->m_z;
}

// 0x5369e0
TribeFishingShipUnitAIModule::TribeFishingShipUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 13;
    m_targetClasses = new int[13];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 3;
        m_targetClasses[1] = 0x16;
        m_targetClasses[2] = 0x14;
        m_targetClasses[3] = 2;
        m_targetClasses[4] = 0x15;
        m_targetClasses[5] = 5;
        m_targetClasses[6] = 0x1f;
        m_targetClasses[7] = 0x21;
        m_targetClasses[8] = 0x35;
        m_targetClasses[9] = 0x34;
        m_targetClasses[10] = 0x1b;
        m_targetClasses[11] = 0x27;
        m_targetClasses[12] = 0x31;
    }
    m_state = 0;
}

// 0x536b10
TribeHuntedAnimalUnitAIModule::TribeHuntedAnimalUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 28;
    m_targetClasses = new int[28];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 4;
        m_targetClasses[2] = 0x1a;
        m_targetClasses[3] = 0x18;
        m_targetClasses[4] = 6;
        m_targetClasses[5] = 0x19;
        m_targetClasses[6] = 0x11;
        m_targetClasses[7] = 0xa;
        m_targetClasses[8] = 0xc;
        m_targetClasses[9] = 0x23;
        m_targetClasses[10] = 0x17;
        m_targetClasses[11] = 0x24;
        m_targetClasses[12] = 0x1c;
        m_targetClasses[13] = 0x12;
        m_targetClasses[14] = 0xd;
        m_targetClasses[15] = 0x2c;
        m_targetClasses[16] = 0x2e;
        m_targetClasses[17] = 0x2b;
        m_targetClasses[18] = 0x2d;
        m_targetClasses[19] = 0x2f;
        m_targetClasses[20] = 0x32;
        m_targetClasses[21] = 0x33;
        m_targetClasses[22] = 0x36;
        m_targetClasses[23] = 0x37;
        m_targetClasses[24] = 0x38;
        m_targetClasses[25] = 0x39;
        m_targetClasses[26] = 0x13;
        m_targetClasses[27] = 0x3b;
    }
    m_idleTimeout = 4000;
    setAdjustedIdleTimeout();
    m_originX = object->m_x;
    m_originY = object->m_y;
    m_originZ = object->m_z;
    if (object->m_master->m_objectClass == 0x3b)
        m_state = 0;
}

// 0x536d40
TribeLionUnitAIModule::TribeLionUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 18;
    m_targetClasses = new int[18];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 4;
        m_targetClasses[1] = 0;
        m_targetClasses[2] = 0x1a;
        m_targetClasses[3] = 0x18;
        m_targetClasses[4] = 6;
        m_targetClasses[5] = 0x19;
        m_targetClasses[6] = 0xc;
        m_targetClasses[7] = 0x23;
        m_targetClasses[8] = 0x17;
        m_targetClasses[9] = 0x24;
        m_targetClasses[10] = 0x1c;
        m_targetClasses[11] = 0x2c;
        m_targetClasses[12] = 0x2e;
        m_targetClasses[13] = 0x2d;
        m_targetClasses[14] = 0x32;
        m_targetClasses[15] = 0x38;
        m_targetClasses[16] = 0x39;
        m_targetClasses[17] = 9;
    }
    m_state = 0;
    m_idleTimeout = 6000;
    setAdjustedIdleTimeout();
    unk_0x1a8 = 0;
}

// 0x536ed0
TribePriestUnitAIModule::TribePriestUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 30;
    m_targetClasses = new int[30];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 3;
        m_targetClasses[1] = 0;
        m_targetClasses[2] = 4;
        m_targetClasses[3] = 0x1a;
        m_targetClasses[4] = 0x18;
        m_targetClasses[5] = 6;
        m_targetClasses[6] = 0x19;
        m_targetClasses[7] = 0x11;
        m_targetClasses[8] = 0xa;
        m_targetClasses[9] = 0xc;
        m_targetClasses[10] = 0x23;
        m_targetClasses[11] = 0x17;
        m_targetClasses[12] = 0x24;
        m_targetClasses[13] = 0x1c;
        m_targetClasses[14] = 0x12;
        m_targetClasses[15] = 0xd;
        m_targetClasses[16] = 0x2c;
        m_targetClasses[17] = 0x2e;
        m_targetClasses[18] = 0x2b;
        m_targetClasses[19] = 0x2d;
        m_targetClasses[20] = 0x2f;
        m_targetClasses[21] = 0x32;
        m_targetClasses[22] = 0x33;
        m_targetClasses[23] = 0x36;
        m_targetClasses[24] = 0x37;
        m_targetClasses[25] = 0x38;
        m_targetClasses[26] = 0x39;
        m_targetClasses[27] = 0x13;
        m_targetClasses[28] = 0x34;
        m_targetClasses[29] = 0x2a;
    }
    m_state = 1;
    m_idleTimeout = 500;
}

// 0x5370e0
TribeSiegeTowerUnitAIModule::TribeSiegeTowerUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 2;
    m_targetClasses = new int[2];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0x1b;
        m_targetClasses[1] = 0x27;
    }
    m_state = 0;
}

// 0x537180
TribeSiegeUnitAIModule::TribeSiegeUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 40;
    m_targetClasses = new int[40];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 3;
        m_targetClasses[2] = 4;
        m_targetClasses[3] = 0x1a;
        m_targetClasses[4] = 0x18;
        m_targetClasses[5] = 6;
        m_targetClasses[6] = 0x23;
        m_targetClasses[7] = 0x19;
        m_targetClasses[8] = 0x11;
        m_targetClasses[9] = 0xc;
        m_targetClasses[10] = 0x17;
        m_targetClasses[11] = 0x24;
        m_targetClasses[12] = 0x1c;
        m_targetClasses[13] = 0x12;
        m_targetClasses[14] = 0xd;
        m_targetClasses[15] = 0x1b;
        m_targetClasses[16] = 0x16;
        m_targetClasses[17] = 0x14;
        m_targetClasses[18] = 2;
        m_targetClasses[19] = 0x15;
        m_targetClasses[20] = 0x2c;
        m_targetClasses[21] = 0x2e;
        m_targetClasses[22] = 0x2b;
        m_targetClasses[23] = 0x2d;
        m_targetClasses[24] = 0x2f;
        m_targetClasses[25] = 0x32;
        m_targetClasses[26] = 0x33;
        m_targetClasses[27] = 0x34;
        m_targetClasses[28] = 0x35;
        m_targetClasses[29] = 0x36;
        m_targetClasses[30] = 0x37;
        m_targetClasses[31] = 0x27;
        m_targetClasses[32] = 0x38;
        m_targetClasses[33] = 0x39;
        m_targetClasses[34] = 0x13;
        m_targetClasses[35] = 0x3b;
        m_targetClasses[36] = 0x27;
        m_targetClasses[37] = 0x31;
        m_targetClasses[38] = 0x2a;
        m_targetClasses[39] = 0x3d;
    }
    if (object->m_owner->isComputer() == 0 && object->m_master->m_objectClass != 0x36
        && object->m_master->m_objectClass != 0x33 && object->m_master->m_id != 0x117 && object->m_master->m_id != 0x21e)
        m_state = 1;
    else
        m_state = 0;
    m_idleTimeout = 1000;
    setAdjustedIdleTimeout();
}

// 0x537480
// The state it goes back to: for a player the computer does not play, 2
// for class 0x2f in its own master and master 0x2ef (while its attribute 6
// is 0), 1 for masters 0x20f, 0x210 and 0x450, 3 for 0x1b8; otherwise 1 for
// a hero, 3 for class 0x3d and 0 for the rest.
TribeSoldierUnitAIModule::TribeSoldierUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    if (object->m_owner->isComputer() == 1)
        m_targetClassCount = 0x28;
    else
        m_targetClassCount = 0x27;
    m_targetClasses = new int[m_targetClassCount];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 3;
        m_targetClasses[2] = 4;
        m_targetClasses[3] = 0x1a;
        m_targetClasses[4] = 0x18;
        m_targetClasses[5] = 6;
        m_targetClasses[6] = 0x23;
        m_targetClasses[7] = 0x19;
        m_targetClasses[8] = 0x11;
        m_targetClasses[9] = 0xc;
        m_targetClasses[10] = 0x17;
        m_targetClasses[11] = 0x24;
        m_targetClasses[12] = 0x1c;
        m_targetClasses[13] = 0x12;
        m_targetClasses[14] = 0xd;
        m_targetClasses[15] = 0x1b;
        m_targetClasses[16] = 0x16;
        m_targetClasses[17] = 0x14;
        m_targetClasses[18] = 2;
        m_targetClasses[19] = 0x15;
        m_targetClasses[20] = 0x2c;
        m_targetClasses[21] = 0x2e;
        m_targetClasses[22] = 0x2b;
        m_targetClasses[23] = 0x2d;
        m_targetClasses[24] = 0x2f;
        m_targetClasses[25] = 0x32;
        m_targetClasses[26] = 0x33;
        m_targetClasses[27] = 0x34;
        m_targetClasses[28] = 0x35;
        m_targetClasses[29] = 0x36;
        m_targetClasses[30] = 0x37;
        m_targetClasses[31] = 0x27;
        m_targetClasses[32] = 0x38;
        m_targetClasses[33] = 0x39;
        m_targetClasses[34] = 0x13;
        m_targetClasses[35] = 0x3b;
        m_targetClasses[36] = 0x31;
        m_targetClasses[37] = 0x2a;
        m_targetClasses[38] = 0x3d;
        if (m_targetClassCount == 0x28)
            m_targetClasses[39] = 10;
    }
    m_idleTimeout = 1500;
    setAdjustedIdleTimeout();
    if (object->m_owner->isComputer() == 0 && object->m_master->m_objectClass == 0x2f
        && object->m_master->m_copyId == object->m_master->m_id && object->m_owner->m_attributes[6] == 0.0f)
        m_state = 2;
    else if (object->m_owner->isComputer() == 0 && object->m_master->m_id == 0x2ef
             && object->m_master->m_copyId == 0x2ef && object->m_owner->m_attributes[6] == 0.0f)
        m_state = 2;
    else if (object->m_owner->isComputer() == 0
             && (object->m_master->m_id == 0x20f || object->m_master->m_id == 0x210
                 || object->m_master->m_id == 0x450))
        m_state = 1;
    else if (object->m_owner->isComputer() == 0 && object->m_master->m_id == 0x1b8)
        m_state = 3;
    else if (static_cast<TRIBE_Master_Combat_Object *>(object->m_master)->m_heroMode == 0)
        m_state = object->m_master->m_objectClass == 0x3d ? 3 : 0;
    else
        m_state = 1;
}

// 0x537860
TribeTowerUnitAIModule::TribeTowerUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 40;
    m_targetClasses = new int[40];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 0;
        m_targetClasses[1] = 3;
        m_targetClasses[2] = 4;
        m_targetClasses[3] = 0x1a;
        m_targetClasses[4] = 0x18;
        m_targetClasses[5] = 6;
        m_targetClasses[6] = 0x23;
        m_targetClasses[7] = 0x19;
        m_targetClasses[8] = 0x11;
        m_targetClasses[9] = 0xc;
        m_targetClasses[10] = 0x17;
        m_targetClasses[11] = 0x24;
        m_targetClasses[12] = 0x1c;
        m_targetClasses[13] = 0x12;
        m_targetClasses[14] = 0xd;
        m_targetClasses[15] = 0x1b;
        m_targetClasses[16] = 0x16;
        m_targetClasses[17] = 0x14;
        m_targetClasses[18] = 2;
        m_targetClasses[19] = 0x15;
        m_targetClasses[20] = 0x2c;
        m_targetClasses[21] = 0x2e;
        m_targetClasses[22] = 0x2b;
        m_targetClasses[23] = 0x2d;
        m_targetClasses[24] = 0x2f;
        m_targetClasses[25] = 0x32;
        m_targetClasses[26] = 0x33;
        m_targetClasses[27] = 0x34;
        m_targetClasses[28] = 0x35;
        m_targetClasses[29] = 0x36;
        m_targetClasses[30] = 0x37;
        m_targetClasses[31] = 0x27;
        m_targetClasses[32] = 0x38;
        m_targetClasses[33] = 0x39;
        m_targetClasses[34] = 0x13;
        m_targetClasses[35] = 0x3b;
        m_targetClasses[36] = 0x31;
        m_targetClasses[37] = 0xa;
        m_targetClasses[38] = 0x2a;
        m_targetClasses[39] = 0x3d;
    }
    m_state = 0;
    m_idleTimeout = 1000;
    setAdjustedIdleTimeout();
}

// 0x537b20
TribeTradeShipUnitAIModule::TribeTradeShipUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    if (object->m_master->m_objectClass == 2) {
        m_targetClassCount = 7;
        m_targetClasses = new int[7];
        if (m_targetClasses != NULL) {
            m_targetClasses[0] = 3;
            m_targetClasses[1] = 0x16;
            m_targetClasses[2] = 0x14;
            m_targetClasses[3] = 2;
            m_targetClasses[4] = 0x15;
            m_targetClasses[5] = 0x35;
            m_targetClasses[6] = 0x34;
        }
    } else {
        m_targetClassCount = 5;
        m_targetClasses = new int[5];
        if (m_targetClasses != NULL) {
            m_targetClasses[0] = 3;
            m_targetClasses[1] = 0x11;
            m_targetClasses[2] = 0x12;
            m_targetClasses[3] = 0x34;
            m_targetClasses[4] = 0x13;
        }
    }
    m_state = 0;
}

// 0x537c60
TribeTransportShipUnitAIModule::TribeTransportShipUnitAIModule(RGE_Static_Object *object, int room)
    : UnitAIModule(object, room)
{
    m_targetClassCount = 10;
    m_targetClasses = new int[10];
    if (m_targetClasses != NULL) {
        m_targetClasses[0] = 3;
        m_targetClasses[1] = 0x16;
        m_targetClasses[2] = 0x14;
        m_targetClasses[3] = 2;
        m_targetClasses[4] = 0x15;
        m_targetClasses[5] = 0x35;
        m_targetClasses[6] = 0x34;
        m_targetClasses[7] = 0x1b;
        m_targetClasses[8] = 0x27;
        m_targetClasses[9] = 0x31;
    }
    m_state = 0;
}

// 0x537d60 (deleting)
// The unit AIs' destructors are the compiler's, implicit (taiuaimd.h). The
// executable keeps one scalar deleting destructor per size, folded: 0x537d60
// for the 0x1a8-byte classes, 0x537dc0 for 0x1ac, 0x537e20 for 0x1b4, each
// claimed through one class of its size.
KEPT_OUT_OF_LINE_CALLED(TribePriestUnitAIModule::~TribePriestUnitAIModule);

// 0x537dc0 (deleting)
KEPT_OUT_OF_LINE_CALLED(TribeLionUnitAIModule::~TribeLionUnitAIModule);

// 0x537e20 (deleting)
KEPT_OUT_OF_LINE_CALLED(TribeHuntedAnimalUnitAIModule::~TribeHuntedAnimalUnitAIModule);

// 0x537e80
// A villager attacks an object only when it is not of class 9, 10 or 15
// (an animal or a tree: those it hunts or cuts, slot 24); nothing (0)
// without the object.
int TribeCivilianUnitAIModule::attack(int target, int unk)
{
    RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
    if (object == NULL)
        return 0;
    short objectClass = object->m_master->m_objectClass;
    if (objectClass != 9 && objectClass != 10 && objectClass != 0xf)
        return UnitAIModule::attack(target, unk);
    return hunt(target, unk);
}

// 0x537ee0
// A monk converts (slot 26) a unit it may act on (slot 49); else, with no
// order, a computer's monk moves after it (slot 37, within its range).
int TribePriestUnitAIModule::attack(int target, int unk)
{
    if (canConvert(target, 0) != 0)
        return convert(target, unk);
    if (m_order == -1 && m_object->m_owner->isComputer() != 0)
        return moveToObjectInRange(target, m_object->getMaxRange(), unk);
    return 0;
}

// 0x537f50
int TribePriestUnitAIModule::findUnitToConvert(float *range)
{
    // Of the enemies' units it sees (the unit manager's list 4) that are
    // alive and that it may convert (slot 49), the one with the most hit
    // points by distance (1 at least; 4 more for the scouts and the eagle
    // warriors, masters 0x1c0, 0x222, 0x1b9, 0x2ef and 0x2f0), its distance
    // into the float.
    search(m_object->m_x, m_object->m_y, 1, 0);
    int best = -1;
    float bestValue = 0.0f;
    for (int i = 0; i < g_foundObjectCounts[4]; i++) {
        if (!m_object->m_owner->isEnemy(
                WorldPlayerIndexIncludingGaia(g_foundObjects[4][i].m_player)))
            continue;
        RGE_Static_Object *object = getObject(g_foundObjects[4][i].m_id);
        if (object == NULL || object->m_state >= 3 || canConvert(object->m_id, 0) == 0)
            continue;
        float distance = (float)g_foundObjects[4][i].m_size;
        distance = 1.0f > distance ? 1.0f : distance;
        int hitPoints = object->m_master->m_hitPoints;
        short masterId = object->m_master->m_id;
        float value = (float)hitPoints / distance;
        if (masterId == 0x1c0 || masterId == 0x222 || masterId == 0x1b9 || masterId == 0x2ef || masterId == 0x2f0)
            value = (float)hitPoints / (distance + 4.0f);
        if (best == -1 || value > bestValue) {
            best = object->m_id;
            bestValue = value;
            if (range != NULL)
                *range = distance;
        }
    }
    return best;
}

// 0x5380d0
int TribePriestUnitAIModule::findUnitToHeal(int unk, float *range)
{
    if (range == NULL)
        return -1;
    // Of its own units it sees, then its allies' (the unit manager's lists
    // 1 and 2; Gaia's monk looks at 3 and 4 as well), the wounded one of
    // type 'F' or 'P' (70, 80) that no monk heals, alive and within the
    // range (5 without the flag, 2 for Gaia), that misses the most hit
    // points less its distance; the first list with one wins.
    search(m_object->m_x, m_object->m_y, 1, 0);
    int best = -1;
    float bestNeed = 0.0f;
    int lastList = (m_object->m_owner->m_index == 0) * 2 + 2;
    for (int list = 1; list <= lastList; list++) {
        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
            int id = g_foundObjects[list][i].m_id;
            if (id == m_object->m_id)
                continue;
            RGE_Static_Object *object = getObject(id);
            if (object == NULL)
                continue;
            RGE_Master_Static_Object *master = object->m_master;
            switch (master->m_objectClass) {
            case 2:
            case 3:
            case 0xd:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x1b:
            case 0x27:
            case 0x31:
            case 0x33:
            case 0x34:
            case 0x35:
            case 0x36:
            case 0x37:
                continue;
            }
            if (master->m_masterType != 'F' && master->m_masterType != 'P')
                continue;
            if (static_cast<TRIBE_Combat_Object *>(object)->m_healerCount > 0)
                continue;
            int hitPoints = master->m_hitPoints;
            if (object->m_hitPoints >= (float)hitPoints || object->m_state >= 3)
                continue;
            unsigned char distance = g_foundObjects[list][i].m_size;
            if ((float)distance > *range || (unk == 0 && distance > 5)
                || (m_object->m_owner->m_index == 0 && distance > 2))
                continue;
            float need = (float)hitPoints - object->m_hitPoints - (float)distance;
            if (best == -1 || need > bestNeed) {
                best = object->m_id;
                bestNeed = need;
            }
        }
        if (best != -1)
            return best;
    }
    return -1;
}

// 0x5382e0
// A villager may attack any object but an artifact (class 1) and class 0x2a.
int TribeCivilianUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (object != NULL) {
        short objectClass = object->m_master->m_objectClass;
        if (objectClass != 1 && objectClass != 0x2a)
            return 1;
    }
    return 0;
}

// 0x538310
// A predator attacks objects of the classes 0 (archers), 4 (villagers),
// 6 (infantry), 9, 12 (cavalry), 23, 24, 25, 26, 28, 35, 36, 44, 45, 46, 47,
// 50, 56 and 57; nothing else.
int TribeLionUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (object != NULL) {
        switch (object->m_master->m_objectClass) {
        case 0:
        case 4:
        case 6:
        case 9:
        case 12:
        case 23:
        case 24:
        case 25:
        case 26:
        case 28:
        case 35:
        case 36:
        case 44:
        case 45:
        case 46:
        case 47:
        case 50:
        case 56:
        case 57:
            return 1;
        }
    }
    return 0;
}

// 0x538390
// A monk of a player other than Gaia may attack what it may convert (slot
// 49, by number).
int TribePriestUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (m_object->m_owner->m_index != 0 && object != NULL)
        return canConvert(object->m_id, 0);
    return 0;
}

// 0x5383c0
// (same 0.906: the calls, their arguments, the tests and the stores are the
// executable's in order; the executable keeps the range in the argument's
// slot and shares one jump of the three compares of state 1 and state 2's,
// where this build repeats the return. Layout only.)
// A siege weapon may attack an object that is not an artifact (class 1) or
// of class 0x2a, in a state other than 3: within its range and 0.5 (and
// 1.5 more for Gaia's) of its place in state 2 (any while guarding, order
// 0x2bd); in state 1 within its range and 5 of its patrol path (its
// object's while patrolling, else its own) or of its place. Then not for
// Gaia, not a building with +0x255 set, the weapon alive (state 2 or
// more), a human's of class 0x33 never, nor while it packs or unpacks
// (actions 0x7c and 0x7d); the masters 0x1a6, 0x23 and 0x224 only
// buildings (classes 3, 0x1b, 0x27, 0x31, 0x34); classes 0x36 and 0x33
// those and 0x36 and 0x33; any other anything.
int TribeSiegeUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (object == NULL)
        return 0;
    if (object->m_master->m_objectClass == 1)
        return 0;
    if (object->m_master->m_objectClass == 0x2a)
        return 0;
    if (m_state == 3)
        return 0;
    float distance = object->distance_to_place(m_stateX, m_stateY, m_object->m_z);
    float range = m_object->getMaxRange() + 0.5f;
    if (object->m_owner->m_index == 0)
        range += 1.5f;
    if (m_state == 2) {
        if (m_order != 0x2bd && distance > range)
            return 0;
    } else if (m_state == 1) {
        if ((m_order == 0x2c7 || m_order == 0x2dd) && m_object->isPatrolling() == 1) {
            if (m_object->distanceToPatrolPath(object->getPositionVector()) > m_object->getMaxRange() + 5.0f)
                return 0;
        } else if (hasPatrolPath() == 1) {
            if (m_patrolPath->distanceToPath(object->getPositionVector()) > m_object->getMaxRange() + 5.0f)
                return 0;
        } else if (distance > m_object->getMaxRange() + 5.0f) {
            return 0;
        }
    }
    RGE_Static_Object *unit = m_object;
    if (unit->m_owner->m_index == 0)
        return 0;
    if (object->m_master->m_masterType == 'P' && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid != 0)
        return 0;
    if (unit->m_state < 2)
        return 0;
    if (unit->m_master->m_objectClass == 0x33 && unit->m_owner->isComputer() == 0)
        return 0;
    RGE_Action *action = static_cast<RGE_Action_Object *>(m_object)->m_actions->getAction();
    if (action != NULL && (action->m_actionType == 0x7d || action->m_actionType == 0x7c))
        return 0;
    short unitId = m_object->m_master->m_id;
    short objectClass = object->m_master->m_objectClass;
    if (unitId == 0x1a6 || unitId == 0x23 || unitId == 0x224) {
        if (objectClass == 3 || objectClass == 0x1b || objectClass == 0x27 || objectClass == 0x31
            || objectClass == 0x34)
            return 1;
        return 0;
    }
    short unitClass = m_object->m_master->m_objectClass;
    if ((unitClass != 0x36 && unitClass != 0x33) || objectClass == 3 || objectClass == 0x1b || objectClass == 0x27
        || objectClass == 0x31 || objectClass == 0x34 || objectClass == 0x36 || objectClass == 0x33)
        return 1;
    return 0;
}

// 0x5386c0
// A soldier of a player other than Gaia may attack another player's object
// or Gaia's animals (classes 9 and 10). A computer's: masters 0x23, 0x1a6
// and 0x224 of class 0xd nothing that moves, and a land unit no ship whose
// range is beyond its own. Never for class 0x33 or master 0x1bc, a unit of
// class 0x36 or master 0x6d while it packs or unpacks (actions 0x7c and
// 0x7d), one holding attribute 0x39, an artifact, class 0x2a, a building
// with +0x255 set, or in state 3. Then by its state: 2 within its range
// and 0.5 (1.5 more for Gaia's) of its place, any while guarding (order
// 0x2bd); 1 within its range and 5 of its patrol path (its object's while
// patrolling, else its own) or of its place; any other anything.
// The gaps clamped at 0 as the executable's maxss(0, gap)
// (`gap < 0 ? 0 : gap`, a NaN gap kept, not made 0).
int TribeSoldierUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (object == NULL || m_object->m_owner->m_index == 0)
        return 0;
    if (object->m_owner->m_index == 0 && object->m_master->m_objectClass != 9 && object->m_master->m_objectClass != 10)
        return 0;
    if (m_object->m_owner->isComputer() == 1) {
        RGE_Master_Static_Object *master = m_object->m_master;
        if (master->m_objectClass == 0xd && (master->m_id == 0x23 || master->m_id == 0x1a6 || master->m_id == 0x224)
            && object->getSpeed() > 0.0f)
            return 0;
        if (isShip(object) && !isShip(m_object)) {
            RGE_Static_Object *unit = m_object;
            float unitRange = unit->getMaxRange();
            if (object->getMaxRange() > unitRange)
                return 0;
        }
    }
    RGE_Static_Object *unit = m_object;
    short unitClass = unit->m_master->m_objectClass;
    if (unitClass == 0x33)
        return 0;
    short unitId = unit->m_master->m_id;
    if (unitId == 0x1bc)
        return 0;
    if ((unitClass == 0x36 || unitId == 0x6d) && static_cast<RGE_Action_Object *>(unit)->m_actions != NULL) {
        RGE_Action *action = static_cast<RGE_Action_Object *>(unit)->m_actions->getAction();
        if (action != NULL && (action->m_actionType == 0x7c || action->m_actionType == 0x7d))
            return 0;
    }
    if (m_object->m_heldAttribute == 0x39)
        return 0;
    if (object->m_master->m_objectClass == 1 || object->m_master->m_objectClass == 0x2a)
        return 0;
    if (object->m_master->m_masterType == 'P' && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid != 0)
        return 0;
    if (m_state == 3)
        return 0;
    float gapX = (float)fabs(m_stateX - object->m_x) - object->m_master->m_radiusX;
    float gapY = (float)fabs(m_stateY - object->m_y) - object->m_master->m_radiusY;
    gapX = gapX < 0.0f ? 0.0f : gapX;
    gapY = gapY < 0.0f ? 0.0f : gapY;
    float distanceSquared = gapX * gapX + gapY * gapY;
    float range = m_object->getMaxRange() + 0.5f;
    if (object->m_owner->m_index == 0)
        range += 1.5f;
    if (m_state == 2) {
        if (m_order != 0x2bd && distanceSquared > range * range)
            return 0;
    } else if (m_state == 1) {
        if ((m_order == 0x2c7 || m_order == 0x2dd) && m_object->isPatrolling() == 1) {
            if (m_object->distanceToPatrolPath(object->getPositionVector()) > m_object->getMaxRange() + 5.0f)
                return 0;
        } else if (hasPatrolPath() == 1) {
            if (m_patrolPath->distanceToPath(object->getPositionVector()) > m_object->getMaxRange() + 5.0f)
                return 0;
        } else if (distanceSquared
                   > (float)((m_object->getMaxRange() + 5.0f) * (X87(m_object->getMaxRange()) + 5.0f))) {
            // x87: the second sum kept unrounded into the product (fadds,
            // fmuls, one fstps), the first stored before.
            return 0;
        }
    }
    return 1;
}

// 0x538a70
// A tower of a player other than Gaia may attack another player's object
// or Gaia's animals (classes 9 and 10), not an artifact or class 0x2a, a
// building with +0x255 set or a farm; only while it stands (state 2 or
// more); of the predators (class 10) only the masters 0x405, 0x7e, 0x32c,
// 0x1e6, 0x407, 0x471 and 0x46f.
int TribeTowerUnitAIModule::canAttack(RGE_Static_Object *object)
{
    if (object != NULL) {
        RGE_Static_Object *unit = m_object;
        if (unit->m_owner->m_index != 0) {
            RGE_Master_Static_Object *master = object->m_master;
            short objectClass = master->m_objectClass;
            if (objectClass != 1 && objectClass != 0x2a
                && (object->m_owner->m_index != 0 || objectClass == 9 || objectClass == 10)
                && (master->m_masterType != 'P' || static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid == 0)) {
                short id = master->m_id;
                if (!FUN_004aa9c0(id) && unit->m_state >= 2
                    && (objectClass != 10 || id == 0x405 || id == 0x7e || id == 0x32c || id == 0x1e6 || id == 0x407
                        || id == 0x471 || id == 0x46f))
                    return 1;
            }
        }
    }
    return 0;
}

// 0x538b50
// A predator's slot 20: 0 for the classes 0xd, 0x16, 0x34, 0x36 and 0x37.
int TribeLionUnitAIModule::canAttackNeutralClass(int objectClass)
{
    switch (objectClass) {
    case 0xd:
    case 0x16:
    case 0x34:
    case 0x36:
    case 0x37:
        return 0;
    default:
        return 1;
    }
}

// 0x538bb0
// A monk's: 0 for the classes 3, 0x1b, 0x27, 0x31, 4, 0x15, 2, 0x13 and
// 0x14.
int TribePriestUnitAIModule::canAttackNeutralClass(int objectClass)
{
    if (objectClass != 3 && objectClass != 0x1b && objectClass != 0x27 && objectClass != 0x31 && objectClass != 4
        && objectClass != 0x15 && objectClass != 2 && objectClass != 0x13 && objectClass != 0x14)
        return 1;
    return 0;
}

// 0x538c00
// A siege weapon's: 0 for the classes 3, 0x1b, 0x27, 0x31, 4, 0x15, 2, 0x14
// and 0x3d.
int TribeSiegeUnitAIModule::canAttackNeutralClass(int objectClass)
{
    if (objectClass != 3 && objectClass != 0x1b && objectClass != 0x27 && objectClass != 0x31 && objectClass != 4
        && objectClass != 0x15 && objectClass != 2 && objectClass != 0x14 && objectClass != 0x3d)
        return 1;
    return 0;
}

// 0x538c50 (the tower's slot 20 is the same code: the linker kept this one)
// A soldier's: 0 for the classes 3, 0x1b, 0x27, 0x31, 4, 0x15, 2, 0x13,
// 0x14 and 0x3d.
int TribeSoldierUnitAIModule::canAttackNeutralClass(int objectClass)
{
    if (objectClass != 3 && objectClass != 0x1b && objectClass != 0x27 && objectClass != 0x31 && objectClass != 4
        && objectClass != 0x15 && objectClass != 2 && objectClass != 0x13 && objectClass != 0x14
        && objectClass != 0x3d)
        return 1;
    return 0;
}

// The tower's slot 20: the soldier's code (0x538c50, folded).
int TribeTowerUnitAIModule::canAttackNeutralClass(int objectClass)
{
    if (objectClass != 3 && objectClass != 0x1b && objectClass != 0x27 && objectClass != 0x31 && objectClass != 4
        && objectClass != 0x15 && objectClass != 2 && objectClass != 0x13 && objectClass != 0x14
        && objectClass != 0x3d)
        return 1;
    return 0;
}

// 0x538ca0
// Whether a monk may act on an object (its number; with `unk` 0 only with
// its faith, +0x48, at 100): not a monk of class 0x2b, an object of a
// player other than Gaia, while its player has attribute 67 (and not of
// class 0x3a). A monk of master 0x35 only ships (classes 2, 0x14, 0x15,
// 0x16, 0x35); others ships only with attribute 87, buildings (classes
// 0xd, 0x36, 0x33, masters 0x117 and 0x21e) only with attribute 28, monks
// (0x12, 0x2b) only with 27, classes 3 and 0x34 only with 28; never the
// masters 0x6d, 0x26a to 0x26d, 0x9f, 0x114, 0x68, 0x52, 0xc7, 0x1ae,
// 0x275, a farm, nor the classes 0x1b, 0x27, 0x1e and 0x3b.
int TribePriestUnitAIModule::canConvert(int target, int unk)
{
    if (m_object->m_master->m_objectClass == 0x2b)
        return 0;
    if (unk == 0 && m_object->m_heldAmount < 100.0f)
        return 0;
    RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
    if (object == NULL)
        return 0;
    if (object->m_owner->m_index == 0)
        return 0;
    RGE_Master_Static_Object *master = object->m_master;
    int objectClass = master->m_objectClass;
    float *attributes = m_object->m_owner->m_attributes;
    if (attributes[67] <= 0.0f)
        return 0;
    if (objectClass == 0x3a)
        return 0;
    if (m_object->m_master->m_id == 0x35) {
        switch (objectClass) {
        case 2:
        case 0x14:
        case 0x15:
        case 0x16:
        case 0x35:
            return 1;
        }
        return 0;
    }
    if (attributes[87] <= 0.0f) {
        switch (objectClass) {
        case 2:
        case 0x14:
        case 0x15:
        case 0x16:
        case 0x35:
            return 0;
        }
    }
    short id = master->m_id;
    if (id == 0x6d || id == 0x26a || id == 0x26b || id == 0x26c || id == 0x26d)
        return 0;
    if (objectClass == 0x1b || objectClass == 0x27)
        return 0;
    if ((objectClass == 0xd || id == 0x117 || id == 0x21e || objectClass == 0x36 || objectClass == 0x33)
        && attributes[28] <= 0.0f)
        return 0;
    if (id == 0x9f || id == 0x114 || id == 0x68 || id == 0x52)
        return 0;
    if (FUN_004aa9c0(id))
        return 0;
    if (id == 0xc7 || objectClass == 0x1e || id == 0x1ae || id == 0x275)
        return 0;
    if ((objectClass == 0x12 || objectClass == 0x2b) && attributes[27] <= 0.0f)
        return 0;
    if ((objectClass == 3 || objectClass == 0x34) && attributes[28] <= 0.0f)
        return 0;
    if (objectClass == 0x3b)
        return 0;
    return 1;
}

// 0x538f10
// (same 0.88: the calls, their arguments, the tests and the stores are the
// executable's in order; the compiler here keeps other locals in registers
// and frame slots, sets the first fish trap kept by a branch where the
// executable selects it (cmov), and widens `failedReach` (movsx) where the
// executable pushes the byte's word as it is: slot 113's last argument is
// likely a char, see UnitAIModule::bestUnitToAttack. Two attempts; layout.)
// The fishing ship's search (UnitAIModule's 0x4dab80 with these
// differences): 30 objects tried at most, the bounds of the line of sight
// 15 and 20; after a reach test that fails, the next ones pass 1 (no
// reset of the search between them); an object of class 0x21 (a fish
// trap) is not taken at once: the first such one is kept, and taken when
// the next found lies beyond its distance and 14 (that distance into the
// int).
// 0.884 with the best distance declared just above the
// passes' loop that first uses it (declup4; constant-initialised).
int TribeFishingShipUnitAIModule::findResource(int kind, int target, int maxValue, int *distance)
{
    // The passes: 0 around the target with the value, 1 around it without,
    // 2 around the unit with, 3 around it without.
    int pass = 2;
    RGE_Static_Object *origin = m_object;
    int best = -1;
    RGE_Static_Object *targetObject = m_object->m_owner->m_world->getObject(target);
    if (target != -1 && targetObject != NULL && targetObject->getOwnZone() == m_object->getOwnZone()) {
        origin = targetObject;
        pass = 0;
    }
    if (maxValue == -1) {
        if (pass == 0)
            pass = 1;
        else if (pass == 2)
            pass = 3;
    }
    int seen[100];
    int count = 0;
    int tried = 0;
    char failedReach = 0;
    int bestDistance = -1;
    while (pass <= 3) {
        if (count >= 100 || tried >= 30)
            break;
        while (tried < 30) {
            UnitManagerEntry *entry = m_object->m_owner->m_visibleResources->findNearest(
                (int)origin->m_x, (int)origin->m_y, (unsigned short)origin->getOwnZone(), kind, seen, count);
            if (entry == NULL)
                break;
            if (best > -1 && bestDistance < entry->m_size) {
                if (distance != NULL)
                    *distance = bestDistance;
                return best;
            }
            RGE_Static_Object *object = getObject(entry->m_id);
            if (object != NULL) {
                RGE_Static_Object *unit = m_object;
                if (unit == origin && (float)entry->m_size > unit->m_master->m_lineOfSight + 15.0f)
                    break;
                if (targetObject != NULL && targetObject == origin
                    && (float)entry->m_size > targetObject->m_master->m_lineOfSight + 20.0f)
                    break;
                if (unit->m_state >= 2 && (maxValue == -1 || (pass != 0 && pass != 2) || object->m_workerCount < maxValue)) {
                    if (unit->canReachObject(entry->m_id, 0.0f, 0, -1, -1, failedReach) == 1) {
                        if (object->m_master->m_objectClass != 0x21) {
                            if (distance != NULL)
                                *distance = entry->m_size;
                            return entry->m_id;
                        }
                        if (best == -1) {
                            bestDistance = entry->m_size + 14;
                            best = entry->m_id;
                        }
                    } else {
                        failedReach = 1;
                    }
                }
                tried++;
            }
            seen[count] = entry->m_id;
            count++;
            if (count >= 100)
                break;
        }
        if (pass == 0) {
            pass = 1;
        } else if (pass == 1) {
            origin = m_object;
            pass = (maxValue == -1) + 2;
        } else if (pass == 2) {
            pass = 3;
        } else if (pass == 3) {
            break;
        }
    }
    if (bestDistance > -1 && distance != NULL)
        *distance = bestDistance;
    return best;
}

// 0x5392c0
// The kind of resource a villager gathers from an object class: 2 for 5,
// 31 and 33, 1 for 7, 3 for 8, 0 for 15 (trees), 4 for 32; -1 for any
// other.
int TribeCivilianUnitAIModule::getResourceKind(int objectClass)
{
    switch (objectClass) {
    case 7:
        return 1;
    case 32:
        return 4;
    case 8:
        return 3;
    case 15:
        return 0;
    case 5:
    case 31:
    case 33:
        return 2;
    }
    return -1;
}

// 0x539350
// A fishing ship's: 2 for the classes 0x1f, 5 and 0x21; -1 for any other.
int TribeFishingShipUnitAIModule::getResourceKind(int objectClass)
{
    if (objectClass == 0x1f || objectClass == 5 || objectClass == 0x21)
        return 2;
    return -1;
}

// 0x539380
int TribeSoldierUnitAIModule::findAlertModeObject()
{
    // The closest object of the unit manager's list 4 with a value of its
    // slot 72; -1 for none.
    int closest = -1;
    float closestDistance = 0.0f;
    for (int i = 0; i < g_foundObjectCounts[4]; i++) {
        RGE_Static_Object *object =
            m_object->m_owner->m_world->getObject(g_foundObjects[4][i].m_id);
        if (object != NULL && object->getReloadTime() != 0.0f) {
            float distance = m_object->distance_to(object);
            if (closest == -1 || distance < closestDistance) {
                closest = object->m_id;
                closestDistance = distance;
            }
        }
    }
    return closest;
}

// 0x539440
int TribeFishingShipUnitAIModule::vfunc_9(int objectClass)
{
    if (objectClass == 0x1f || objectClass == 5)
        return 1;
    return 0;
}

// 0x539460
// Whether an object is a ship (classes 0x15, 2, 0x14, 0x16 and 0x35).
static int isShip(RGE_Static_Object *object)
{
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 0x15 || objectClass == 2 || objectClass == 0x14 || objectClass == 0x16 || objectClass == 0x35)
        return 1;
    return 0;
}

// 0x5394a0
int TribeArtifactUnitAIModule::processIdle(int mayResumeOrder)
{
    // An object to take it found (one of its classes): it changes hands
    // to that object's player, when the turn is not too far on.
    int found = findNearestObject(-1, -1, -1, -1, -1, 0);
    if (g_playersSeenCount <= 1 && found != -1) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
        if (object != NULL && m_object->m_owner != object->m_owner) {
            m_object->changeOwner(object->m_owner);
            return 6;
        }
    }
    return 5;
}

// 0x539510
int TribeElephantUnitAIModule::processIdle(int mayResumeOrder)
{
    // One time in 7: back to where it was made when more than 2 tiles
    // away, else a step to a place within 3 tiles drawn at random.
    if (debug_rand(__FILE__, 554) % 7 == 0) {
        float dx = m_object->m_x - m_originX;
        float dy = m_object->m_y - m_originY;
        if ((float)sqrt(dy * dy + dx * dx) > 2.0f) {
            moveToPlace(m_originX, m_originY, m_object->m_z, 0.5f, 1, 1);
            return 6;
        }
        int offsetX = debug_rand(__FILE__, 567) % 6 - 3;
        int offsetY = debug_rand(__FILE__, 569) % 6 - 3;
        moveToPlace((float)offsetX + m_object->m_x, (float)offsetY + m_object->m_y, m_object->m_z, 0.5f, 1, 1);
        return 6;
    }
    return 5;
}

// 0x5397a0
int TribeHuntedAnimalUnitAIModule::processIdle(int mayResumeOrder)
{
    if (m_object->m_master->m_objectClass == 0x3b) {
        // A computer's animal of class 0x3b (not master 0x2c0) that nothing
        // carries, with no order: taken to its player's castle, town centre
        // or a building of master 0x34, the first of them with more than a
        // fifth of its hit points.
        if (m_object->m_master->m_id != 0x2c0 && m_object->m_carrier == NULL && m_order == -1
            && m_object->m_owner->isComputer() != 0) {
            RGE_Static_Object *castle = NULL;
            RGE_Static_Object *townCenter = NULL;
            RGE_Static_Object *other = NULL;
            if (aiFinishedObjectCount(static_cast<WorldPlayer *>(m_object->m_owner), 0x52) > 0)
                castle = m_object->m_owner->m_objects->findBuilt(0x52, m_object->m_x, m_object->m_y);
            if (aiFinishedObjectCount(static_cast<WorldPlayer *>(m_object->m_owner), 0x6d) > 0)
                townCenter = m_object->m_owner->m_objects->findBuilt(0x6d, m_object->m_x, m_object->m_y);
            if (m_object->m_owner->m_finishedClassCounts[0x34] > 0)
                other = m_object->m_owner->m_objects->findBuilt(0x34, m_object->m_x, m_object->m_y);
            RGE_Static_Object *target = NULL;
            if (castle != NULL && castle->m_hitPoints > castle->m_master->m_hitPoints * 0.2f)
                target = castle;
            else if (townCenter != NULL && townCenter->m_hitPoints > townCenter->m_master->m_hitPoints * 0.2f)
                target = townCenter;
            else if (other != NULL && other->m_hitPoints > other->m_master->m_hitPoints * 0.2f)
                target = other;
            if (target != NULL)
                static_cast<RGE_Action_Object *>(m_object)->startTaskFor(target, target->m_x, target->m_y, target->m_z,
                                                                       0, 3);
        }
        return 5;
    }
    // Where the map is hidden (not in a multiplayer game nor in a recorded
    // one), only when the first player sees where it was made.
    bool hidden = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && g_commHandler->m_commandLog.m_isMultiplayer != 1;
    if (!hidden || g_game->world->m_players[1]->m_visibleMap->get_visible((int)m_originX, (int)m_originY)) {
        // Three times its speed away from an object of its classes it
        // finds; else one time in 7 back to where it was made (more than 2
        // tiles away) or a step within 3 tiles drawn at random.
        int found = findNearestObject(-1, -1, -1, -1, -1, 0);
        if (found != -1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
            if (object == NULL)
                return 5;
            float distance = m_object->getSpeed() * 3.0f;
            float dx = object->m_x - m_object->m_x;
            float dy = object->m_y - m_object->m_y;
            float length = (float)sqrt(dy * dy + dx * dx);
            evasiveMoveTo(m_object->m_x - dx / length * distance, m_object->m_y - dy / length * distance, m_object->m_z,
                     1);
            return 6;
        }
        if (debug_rand(__FILE__, 282) % 7 == 0) {
            float dx = m_object->m_x - m_originX;
            float dy = m_object->m_y - m_originY;
            if ((float)sqrt(dy * dy + dx * dx) > 2.0f) {
                moveToPlace(m_originX, m_originY, m_object->m_z, 0.5f, 1, 1);
                return 6;
            }
            int offsetX = debug_rand(__FILE__, 295) % 6 - 3;
            int offsetY = debug_rand(__FILE__, 297) % 6 - 3;
            moveToPlace((float)offsetX + m_object->m_x, (float)offsetY + m_object->m_y, m_object->m_z, 0.5f, 1, 1);
            return 6;
        }
    }
    return 5;
}

// 0x539670 (the fishing ship's is the same code: the linker kept this one)
int TribeTradeShipUnitAIModule::processIdle(int mayResumeOrder)
{
    // A computer's ship moves seven times its speed away from an object
    // of its classes it finds.
    if (m_object->m_owner->isComputer() != 0) {
        int found = findNearestObject(-1, -1, -1, -1, -1, 0);
        if (found != -1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
            if (object != NULL) {
                float distance = m_object->getSpeed() * 7.0f;
                float dx = object->m_x - m_object->m_x;
                float dy = object->m_y - m_object->m_y;
                float length = (float)sqrt(dy * dy + dx * dx);
                evasiveMoveTo(m_object->m_x - dx / length * distance, m_object->m_y - dy / length * distance,
                         m_object->m_z, 1);
                return 6;
            }
        }
    }
    return 5;
}

// The fishing ship's slot 56: the trade ship's code (0x539670, folded).
int TribeFishingShipUnitAIModule::processIdle(int unk1)
{
    if (m_object->m_owner->isComputer() != 0) {
        int found = findNearestObject(-1, -1, -1, -1, -1, 0);
        if (found != -1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
            if (object != NULL) {
                float distance = m_object->getSpeed() * 7.0f;
                float dx = object->m_x - m_object->m_x;
                float dy = object->m_y - m_object->m_y;
                float length = (float)sqrt(dy * dy + dx * dx);
                evasiveMoveTo(m_object->m_x - dx / length * distance, m_object->m_y - dy / length * distance,
                         m_object->m_z, 1);
                return 6;
            }
        }
    }
    return 5;
}

// 0x539ca0
int TribeLionUnitAIModule::processIdle(int mayResumeOrder)
{
    // It attacks the villagers (class 4 first, then any) it finds: at the
    // harder difficulties (3 and 4) only within a half or a third of its
    // line of sight, a third for any other prey.
    m_idleTimeout = 6000;
    setAdjustedIdleTimeout();
    int saved = unk_0x1a8;
    float range = -1.0f;
    int target = findNearestObject(4, 2, 2, -1, -1, 0);
    switch (g_game->getGameOptions().pointer->getDifficulty().pointer->m_id) {
    case 3:
        range = m_object->m_master->m_lineOfSight / 2.0f;
        break;
    case 4:
        range = m_object->m_master->m_lineOfSight / 3.0f;
        break;
    }
    if (target < 0) {
        target = findNearestObject(-1, 2, 2, -1, -1, 0);
        range = m_object->m_master->m_lineOfSight / 3.0f;
    }
    RGE_Static_Object *object = getObject(target);
    if (target != -1 && object != NULL) {
        if (range >= 0.0f) {
            range = range * range;
            if (m_object->distance_squared_to(object) > range)
                return 5;
        }
        attack(target, 0);
        unk_0x1a8 = saved;
        return 6;
    }
    return 5;
}

// 0x539e70
int TribePriestUnitAIModule::processIdle(int mayResumeOrder)
{
    // Not a missionary (class 0x2b). It looks around; a player's monk
    // heals (slot 59, 27) within its player's attribute 90 and a tile, 5
    // without; a computer's attacks as a unit does, else now and then
    // heals within its line of sight, else keeps its range away from an
    // object of class 2 it finds.
    if (m_object->m_master->m_objectClass == 0x2b)
        return 5;
    search(m_object->m_x, m_object->m_y, 1, 0);
    float range;
    if (m_object->m_owner->isComputer() == 0) {
        range = 5.0f;
        float attribute = m_object->m_owner->m_attributes[90];
        if (attribute > 0.0)
            range = attribute + 1.0;
        int found = findUnitToHeal(1, &range);
        if (found == -1)
            return 5;
        heal(found, 0);
        return 6;
    }
    if (UnitAIModule::processIdle(1) == 6)
        return 6;
    int count = g_foundObjectCounts[4];
    int draw = 0;
    if (count > 0)
        draw = debug_rand(__FILE__, 2722) % (count * 2);
    if (count == 0 || draw > count) {
        range = m_object->m_master->m_lineOfSight;
        int found = findUnitToHeal(1, &range);
        if (found != -1) {
            heal(found, 0);
            return 6;
        }
    }
    int found = findNearestObject(-1, 2, -1, -1, -1, 0);
    if (found != -1) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
        if (object != NULL) {
            float dx = object->m_x - m_object->m_x;
            float dy = object->m_y - m_object->m_y;
            float distance = (float)sqrt(dy * dy + dx * dx);
            range = m_object->getMaxRange();
            float gap = range - distance;
            if (!(0.0f >= gap)) { // (a gap that is not a number passes)
                evasiveMoveTo(m_object->m_x - dx / distance * gap, m_object->m_y - dy / distance * gap, m_object->m_z, 1);
                return 6;
            }
        }
    }
    return 5;
}

// 0x53a0c0
int TribeSoldierUnitAIModule::processIdle(int mayResumeOrder)
{
    if (mayResumeOrder == 1 && resumeLastOrder() == 8)
        return 6;
    // Gaia's soldiers stay idle.
    if (m_object->m_owner->m_index == 0)
        return 5;
    // State 3 (stand ground): it looks around, goes back to its place
    // unless patrolling, and in alert mode keeps the closest enemy.
    if (m_state == 3) {
        search(m_object->m_x, m_object->m_y, 1, 0);
        if (m_order != 0x2c7 && m_order != 0x2dd)
            returnToPlace();
        if (m_alertMode > 0)
            m_alertModeObject = findAlertModeObject();
        return 5;
    }
    if (m_object->m_master->m_id == 0x2c2)
        return 5;
    // The best unit to attack from its place: a patrol's path kept for
    // after it; a guard or a patrol keeps its order, the others drop it.
    int best = bestUnitToAttack(m_object->getPositionVector(), 0.0f, 1, 1, NULL, 0, 1, 0);
    if (best != -1) {
        if (m_order == 0x2c7 || m_order == 0x2dd)
            savePatrolPath();
        if (attack(best, 1) == 1) {
            if (m_order != 0x2bd && m_order != 0x2dd)
                setOrder(-1, 0);
            return 6;
        }
        if (m_order == 0x2c7 || m_order == 0x2dd)
            clearPatrolPath();
    }
    if (m_order == 0x2c7 || m_order == 0x2dd)
        return 5;
    if (m_alertMode > 0)
        m_alertModeObject = findAlertModeObject();
    // A player's soldier out of a group goes back to its patrol path, or
    // in states 1 and 2 to its place.
    if (m_object->m_owner->isComputer() == 0) {
        if (m_object->m_unitGroupId == -1) {
            if (hasPatrolPath() == 1 && returnToPatrolPath() == 1)
                return 6;
            if (m_state == 1 || m_state == 2) {
                returnToPlace();
                return 5;
            }
        }
    } else if (m_object->m_owner->m_taskUngroupedSoldiersFlag != 0 && m_order != 0x2bd) {
        // A computer's soldier, when its player tasks the ungrouped ones,
        // moves three times its speed away from an object of class 3 it
        // finds.
        int found = findNearestObject(-1, 3, -1, -1, -1, 0);
        if (found != -1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(found);
            if (object != NULL) {
                float distance = m_object->getSpeed() * 3.0f;
                float dx = object->m_x - m_object->m_x;
                float dy = object->m_y - m_object->m_y;
                float length = (float)sqrt(dy * dy + dx * dx);
                evasiveMoveTo(m_object->m_x - dx / length * distance, m_object->m_y - dy / length * distance,
                         m_object->m_z, 1);
                return 6;
            }
        }
    }
    return 5;
}

// 0x53a3d0
int TribeTransportShipUnitAIModule::processIdle(int mayResumeOrder)
{
    // TODO(decomp): whether a computer plays it is asked and not used
    // (what the test guarded is gone from this build).
    m_object->m_owner->isComputer();
    return 5;
}

// 0x53a3f0
int TribeArtifactUnitAIModule::maintainOrder()
{
    if (processIdle(1) == 6) {
        clearTarget();
        stopActing(1);
        m_idleTimer = 0;
        return 10;
    }
    return 9;
}

// 0x53a430
int TribeCivilianUnitAIModule::maintainOrder()
{
    // An attack move with no target is over; a computer's villager that
    // has fought (an attack move or an attack) for longer than its
    // timeout takes its last order up again, or stops.
    if (m_order == 700 && m_currentTarget == -1)
        stopActing(0);
    if (m_object->m_owner->isComputer() == 1 && (m_order == 700 || m_currentAction == 600)
        && (unsigned int)(g_baseGame->world->m_worldTime - m_object->m_lastAttackOrDamageTime) > (unsigned int)m_attackTimeout) {
        if (resumeLastOrder() != 8)
            stopActing(0);
    }
    return 9;
}

// 0x53a4b0
int TribePriestUnitAIModule::maintainOrder()
{
    if (m_order != 0x2db && m_object->m_owner->isComputer() == 0)
        return UnitAIModule::maintainOrder();
    return 9;
}

// 0x53a4e0
int TribeArtifactUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // What an artifact takes no notice of.
    case 500:
    case 0x1f6:
    case 0x1f7:
    case 0x1f8:
    case 0x1fd:
    case 0x1fe:
    case 0x1ff:
    case 0x200:
    case 0x202:
    case 0x203:
    case 0x20b:
    case 0x20f:
    case 0x259:
    case 0x25a:
    case 0x25b:
    case 0x25c:
    case 0x25d:
    case 0x25e:
    case 0x25f:
    case 0x260:
    case 0x261:
    case 0x262:
    case 0x265:
    case 0x266:
    case 0x267:
    case 0x268:
    case 0x269:
    case 0x278:
    case 699:
        return 2;
    // Its target out of reach: kept while its player sees it.
    case 0x1fc: {
        RGE_Static_Object *target = m_object->m_owner->m_world->getObject(m_currentTarget);
        if (target != NULL && m_object->m_owner->m_visibleMap->get_visible((int)target->m_x, (int)target->m_y) == 0xf)
            return 2;
        break;
    }
    // An action over or failed: kept unless it is the one its order (or,
    // with none, it) carries out.
    case 0x1f9:
    case 0x1fa:
    case 0x1fb: {
        bool itsAction;
        if (m_order == -1)
            itsAction = m_currentAction == notify->m_param1;
        else
            itsAction = m_currentAction + 100 == m_order;
        if (!itsAction)
            return 2;
        break;
    }
    // An attacker counted.
    case 600:
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        return 2;
    }
    clearTarget();
    stopActing(1);
    notifyPlayerOfEvent(notify);
    return 2;
}

// 0x53a680
// Same 0.963: the calls, tests and stores are the executable's; the
// executable dispatches the four cases (and 0x20f's, with the default)
// through a jump table over 500 to 699, the compiler here through
// subtractions (two attempts).
int TribeBuildingUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // Damage: its player told when it is destroyed (0x209), else that it is
    // attacked (0x201), and so are the players of the units inside it; a
    // human player's building asks for help against a new attacker it does
    // not target.
    case 500:
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
        if (m_object->m_carried != NULL) {
            for (int i = 0; i < m_object->m_carried->m_count; i++) {
                RGE_Static_Object *carried = m_object->m_carried->m_objects[i];
                WorldPlayerBase *owner = carried->m_owner;
                if (owner != m_object->m_owner)
                    owner->notify(carried->m_id, carried->m_id, 0x201, notify->m_from, 0, 0);
            }
        }
        if (!m_attackers.containsValue(notify->m_from) && m_object->m_owner->isComputer() == 0
            && m_currentTarget != notify->m_from)
            askForHelp(notify->m_from);
        // fall through
    // An attacker counted.
    case 600:
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        return 2;
    // An attacker no longer one.
    case 699:
        if (m_attackers.containsValue(notify->m_from))
            m_attackers.remove(notify->m_from);
        break;
    // A missile coming: nothing to do.
    case 0x20f:
        break;
    }
    return 2;
}

// 0x53a8f0
int TribeCivilianUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // A computer's hunter (masters 0x7a and 0xd8) takes no notice of
    // 0x200.
    case 0x200:
        if (m_object->m_owner->isComputer() != 0
            && (m_object->m_master->m_id == 0x7a || m_object->m_master->m_id == 0xd8))
            return 2;
        break;
    // A missile coming: dodged by its player's chance, else damage.
    case 0x20f:
        if (static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceToDodgeMissiles
            > debug_rand(__FILE__, 0x4da) * 100 / 0x7fff)
            return 2;
        // fall through
    // Damage: dead, or its player told; a human player's villager asks
    // for help against a new attacker (not a wild animal that fights
    // back), then flees or turns on it.
    case 500: {
        notifyGroupOfDamage(notify);
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        RGE_Static_Object *attacker = getObject(notify->m_from);
        RGE_Static_Object *target = getObject(m_currentTarget);
        if (attacker == NULL)
            return 2;
        if (m_object->m_owner->isComputer() != 0)
            search(m_object->m_x, m_object->m_y, 1, 0);
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
        if (m_object->m_owner->isComputer() == 1)
            return 2;
        if (!m_attackers.containsValue(notify->m_from) && m_object->m_owner->isComputer() == 0
            && m_currentTarget != notify->m_from) {
            short masterId = attacker->m_master->m_id;
            if (masterId != 0x30 && masterId != 0x473 && masterId != 0x336 && masterId != 0x3a8)
                askForHelp(notify->m_from);
        }
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        float speed = m_object->getCurrentSpeed();
        int actionState = m_object->getActionState();
        if (((m_order == 0x2c6 || m_order == 0x2cd) && speed > 0.0f) || m_order == 700)
            return 2;
        if (m_order == 0x2c9 && actionState == 0xc) {
            if (target != NULL && target->m_master->m_objectClass == 10 && attacker->m_owner->m_index == 0)
                return 2;
        } else if (m_order == 0x2ce || (m_order == 0x2c9 && actionState == 0xf)) {
            return 2;
        }
        // Another player's attacker: fought back when it is a scout
        // (masters 0x1c0 and 0x2ef, not a copy) whose two pairs of values
        // (its slots 214 and 213) are in order, else the villager stops and runs (its order given again
        // first), unless it moves already.
        if (attacker->m_owner->m_index != 0) {
            short id = attacker->m_master->m_id;
            bool fightBack = false;
            if ((id == 0x1c0 || id == 0x2ef) && attacker->m_master->m_copyId == id) {
                short first;
                short second;
                static_cast<RGE_Combat_Object *>(attacker)->getAttack(&first, &second);
                if (first <= second) {
                    static_cast<RGE_Combat_Object *>(attacker)->getMeleeArmor(&first, &second);
                    if (first <= second)
                        fightBack = true;
                }
            }
            if (!fightBack) {
                if (m_currentAction == 0x262 && speed != 0.0f)
                    return 3;
                order(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                      m_desiredTargetDistance, 0, 0, m_orderPriority);
                stopActing(1);
                runAwayFromAttackers(1, -1);
                return 3;
            }
        }
        // It turns on its attacker, its order kept to be taken up again.
        if (m_order != -1 && attacker->m_id != m_currentTarget) {
            order(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                  m_desiredTargetDistance, 0, 0, m_orderPriority);
            setOrder(700, 0);
            m_orderPriority = 100;
        }
        attack(notify->m_from, 1);
        m_stopAfterTargetKilled = 1;
        return 3;
    }
    // Its action over or failed: stopped when it is the one it carries out.
    case 0x1f9:
    case 0x1fa:
        if (m_currentAction != notify->m_param1)
            return 2;
        goto stop;
    // Its action over (0x1fb), its target out of reach (0x1fc) or gone
    // (0x202): an attack that has killed its target is over; a gatherer, a
    // builder or an explorer takes the next one up (a human player's, or
    // one that finds none, stops).
    case 0x1fb:
    case 0x1fc:
    case 0x202: {
        int action;
        int found;
        int taken;
        action = m_currentAction;
        if (action == 600) {
            if (notify->m_type == 0x1fc && m_stopAfterTargetKilled == 1) {
                m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 600, 0, 0);
                return 2;
            }
            break;
        }
        if (action == 0x265) {
            int objectClass = notify->m_param2;
            if (objectClass == -1 && (objectClass = m_currentTargetType) == -1
                && (objectClass = m_lastTargetType) == -1)
                goto stop;
            int kind = getResourceKind(objectClass);
            if (kind == -1) {
                if (objectClass == 0x31)
                    found = findNearestObject(objectClass, -1, -1, -1, 1, NULL);
                else
                    found = findNearestObject(objectClass, -1, -1, -1, -1, NULL);
            } else if (kind == 0) {
                found = findResource(0, notify->m_param3, 2, 0);
            } else {
                found = findResource(kind, notify->m_param3, -1, 0);
            }
            if (found == -1)
                goto none;
            taken = hunt(found, 1);
        } else if (action == 0x278) {
            found = findNearestObject(0x3a, -1, 2, -1, -1, NULL);
            if (found == -1)
                goto none;
            taken = shepherd(found, 1);
        } else if (action == 0x261) {
            int objectClass = m_currentTargetType;
            if (objectClass == -1 && (objectClass = m_lastTargetType) == -1
                && (objectClass = notify->m_param2) == -1)
                goto stop;
            int kind = getResourceKind(objectClass);
            if (kind != -1) {
                found = findResource(kind, notify->m_param3, -1, 0);
            } else if (notify->m_param2 != 0x31) {
                found = findNearestObject(objectClass, -1, -1, -1, -1, NULL);
            } else {
                found = findNearestObject(objectClass, -1, -1, 0x32, 1, NULL);
                if (found == -1)
                    found = findNearestObject(objectClass, -1, -1, 0x4a3, 1, NULL);
            }
            if (found == -1)
                goto none;
            taken = gather(found, 1);
        } else {
            if (action == 0x25a) {
                // A builder helps build the closest building of classes 3,
                // 0x1b, 0x27, 0x34 and 0x31 under way (unless its player
                // disables it), else goes back near its target's place; a
                // computer's tells its object its building is over.
                int distance[5] = {-1, -1, -1, -1, -1};
                int house = -1;
                int wall = -1;
                int gate = -1;
                int tower = -1;
                int other = -1;
                if (!m_object->m_owner->m_disableBuildHelp) {
                    house = findNearestObject(3, 3, 0, -1, -1, &distance[0]);
                    wall = findNearestObject(0x1b, 3, 0, -1, -1, &distance[1]);
                    gate = findNearestObject(0x27, 3, 0, -1, -1, &distance[2]);
                    tower = findNearestObject(0x34, 3, 0, -1, -1, &distance[3]);
                    other = findNearestObject(0x31, 3, 0, -1, -1, &distance[4]);
                }
                int best = -1;
                int bestDistance = 9999;
                if (house != -1 && distance[0] < bestDistance) {
                    best = house;
                    bestDistance = distance[0];
                }
                if (wall != -1 && distance[1] < bestDistance) {
                    best = wall;
                    bestDistance = distance[1];
                }
                if (gate != -1 && distance[2] < bestDistance) {
                    best = gate;
                    bestDistance = distance[2];
                }
                if (tower != -1 && distance[3] < bestDistance) {
                    best = tower;
                    bestDistance = distance[3];
                }
                if (other != -1 && distance[4] < bestDistance)
                    best = other;
                if (best != -1 && m_object->canReachObject(best, 0.1f, NULL, -1, -1, 0) == 1) {
                    if (build(best, 1) == 1)
                        return 3;
                } else {
                    RGE_Static_Object *target = getObject(m_currentTarget);
                    if (target != NULL && m_object->distance_squared_to(target) > 16.0f)
                        moveToPlace(m_targetX, m_targetY, m_targetZ, 1.0f, 1, 0);
                }
                if (m_object->m_owner->isComputer() != 0)
                    m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x25a, 0, 0);
            } else if (action == 0x25d) {
                // An explorer goes on to the closest tile not explored.
                int x;
                int y;
                if (closestUndiscoveredTile(&x, &y, 1) == 1) {
                    addRecentPlace(x, y);
                    if (explore(x, y, 1) != 0)
                        return 3;
                }
                goto failed;
            }
            goto over;
        }
        if (taken == 1)
            return 3;
        goto failed;
    none:
        if (m_object->m_owner->isComputer() != 1)
            goto over;
    failed:
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
    over:
        if (notify->m_type == 0x202 || m_currentAction == 0x278 || m_currentAction == 0x26a)
            return 2;
    stop:
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
        return 2;
    }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b1c0
int TribeElephantUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // Damage: dead, or it fights back against its closest attacker (not
    // a building or class 0xd).
    case 500: {
        if (notify->m_param2 <= 0) {
            clearNotifies(time);
            return 4;
        }
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        int attacker = findClosestAttacker(NULL);
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(attacker);
        if (object != NULL) {
            short objectClass = object->m_master->m_objectClass;
            if (objectClass != 3 && objectClass != 0x34 && objectClass != 0xd && objectClass != 0x36) {
                if (m_currentAction != 600) {
                    attack(attacker, 1);
                    return 3;
                }
                attack(attacker, 0);
            }
        }
        return 3;
    }
    case 0x20f:
        return 2;
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b2a0
int TribeFishingShipUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // A missile coming: dodged by its player's chance, else damage.
    case 0x20f:
        if (static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceToDodgeMissiles
            > debug_rand(__FILE__, 0xcf2) * 100 / 0x7fff)
            return 2;
        // fall through
    // Damage: dead, or its player told; a human player's asks for help
    // against a new attacker it does not target; a computer's, or one with
    // no order, runs (its order given again first unless it moves).
    case 500:
        notifyGroupOfDamage(notify);
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
        if (!m_attackers.contains(notify->m_from) && m_object->m_owner->isComputer() == 0
            && m_currentTarget != notify->m_from)
            askForHelp(notify->m_from);
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        if (m_object->m_owner->isComputer() != 0 || m_order == -1) {
            if (m_currentAction != 0x262) {
                order(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                      m_desiredTargetDistance, 0, 0, m_orderPriority);
                stopActing(1);
            }
            runAwayFromAttackers(1, -1);
            return 3;
        }
        return 2;
    // Its target gone while it builds (a fish trap): it helps build the
    // closest building of classes 3, 0x1b, 0x27, 0x34 and 0x31 under way,
    // else goes back near its target's place; a computer's tells its
    // object its building is over.
    case 0x202: {
        if (m_currentAction != 0x25a)
            break;
        int distance[5];
        int house = findNearestObject(3, 3, 0, -1, -1, &distance[0]);
        int wall = findNearestObject(0x1b, 3, 0, -1, -1, &distance[1]);
        int gate = findNearestObject(0x27, 3, 0, -1, -1, &distance[2]);
        int tower = findNearestObject(0x34, 3, 0, -1, -1, &distance[3]);
        int other = findNearestObject(0x31, 3, 0, -1, -1, &distance[4]);
        int best = -1;
        int bestDistance = 9999;
        if (house != -1 && distance[0] < bestDistance) {
            best = house;
            bestDistance = distance[0];
        }
        if (wall != -1 && distance[1] < bestDistance) {
            best = wall;
            bestDistance = distance[1];
        }
        if (gate != -1 && distance[2] < bestDistance) {
            best = gate;
            bestDistance = distance[2];
        }
        if (tower != -1 && distance[3] < bestDistance) {
            best = tower;
            bestDistance = distance[3];
        }
        if (other != -1 && distance[4] < bestDistance)
            best = other;
        if (best != -1 && m_object->canReachObject(best, 0.1f, NULL, -1, -1, 0) == 1) {
            if (build(best, 1) == 1)
                return 3;
        } else {
            RGE_Static_Object *target = getObject(m_currentTarget);
            if (target != NULL && m_object->distance_squared_to(target) > 4.0f)
                moveToPlace(m_targetX, m_targetY, m_targetZ, 1.0f, 1, 0);
        }
        if (m_object->m_owner->isComputer() != 0) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x25a, 0, 0);
            return 2;
        }
        return 2;
    }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b640
int TribeHuntedAnimalUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // Damage: dead, or it runs from its attackers (when it is not doing
    // actions 0x25f or 0x268, even busy).
    case 500:
        if (notify->m_param2 <= 0) {
            clearNotifies(time);
            return 4;
        }
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        if (m_currentAction != 0x25f && m_currentAction != 0x268) {
            runAwayFromAttackers(1, -1);
            return 3;
        }
        runAwayFromAttackers(0, -1);
        return 3;
    case 0x20f:
        return 2;
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b6f0
int TribeLionUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // Its attack over: idle again soon.
    case 0x1fa:
        if (notify->m_param1 == 600) {
            m_idleTimeout = 1000;
            setAdjustedIdleTimeout();
            clearTarget();
            stopActing(1);
        }
        break;
    // Its target out of reach: chased again within its line of sight
    // (not masters 0x1c0 and 0x2ef), else given up.
    case 0x1fc: {
        RGE_Static_Object *target = m_object->m_owner->m_world->getObject(m_currentTarget);
        if (target != NULL && m_object->distance_to(target) <= m_object->m_master->m_lineOfSight
            && target->m_master->m_id != 0x1c0 && target->m_master->m_id != 0x2ef) {
            attack(m_currentTarget, 1);
            return 3;
        }
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
        return UnitAIModule::processNotify(notify, time);
    }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b7e0
int TribePriestUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // An action over or failed (0x1f9, 0x1fb, 0x202): a player's monk
    // stops converting (0x25c); a computer's converts (slot 60, 26) or
    // heals (0x25b: slot 59, 27) the next one it finds, else stops.
    case 0x1f9:
    case 0x1fb:
    case 0x202:
        if (m_object->m_owner->isComputer() == 0 && m_currentAction == 0x25c) {
            clearTarget();
            stopActing(1);
            notifyPlayerOfEvent(notify);
            return 2;
        }
        if (m_currentAction == 0x25c) {
            int target = findUnitToConvert(NULL);
            if (target != -1 && convert(target, 1) == 1)
                return 3;
        } else if (m_currentAction == 0x25b) {
            // TODO(decomp): slot 59 gives -1 without a range, so a
            // computer's monk never heals the next unit from here.
            int target = findUnitToHeal(0, NULL);
            if (target != -1 && heal(target, 1) == 1)
                return 3;
        }
        clearTarget();
        stopActing(0);
        notifyPlayerOfEvent(notify);
        return 2;
    // Its target out of reach: kept while its player sees it, else
    // given up.
    case 0x1fc: {
        RGE_Static_Object *target = getObject(m_currentTarget);
        if (target != NULL
            && getTileVisibility(m_object->m_owner->m_visibleMap, (int)target->m_x, (int)target->m_y) == 0xf)
            return 2;
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
        break;
    }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53b920
int TribeSiegeTowerUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    if (notify->m_type != 500) {
        if (notify->m_type != 0x20f)
            return UnitAIModule::processNotify(notify, time);
        // A missile coming: dodged by its player's chance, else damage.
        if (static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceToDodgeMissiles
            > debug_rand(__FILE__, 0x154f) * 100 / 0x7fff)
            return 2;
    }
    // Damage: dead, or its player told; a human player's asks for help
    // against a new attacker it does not target; with no order, it runs
    // unless its action is under way (its state not 2).
    notifyGroupOfDamage(notify);
    if (notify->m_param2 <= 0) {
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
        clearNotifies(time);
        return 4;
    }
    m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
    if (!m_attackers.contains(notify->m_from) && m_object->m_owner->isComputer() == 0
        && m_currentTarget != notify->m_from)
        askForHelp(notify->m_from);
    m_attackers.add(notify->m_from);
    m_object->setUnderAttack(1);
    if (m_order != -1)
        return 2;
    RGE_Action_Object *object = static_cast<RGE_Action_Object *>(m_object);
    if (object->m_actions->hasActions() && object->m_actions->getAction()->m_state != 2)
        return 3;
    runAwayFromAttackers(1, -1);
    return 3;
}

// 0x53ba90
int TribeSiegeUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    case 500:
        // Damage to a computer's ram (class 0x33): dead, or it stops and
        // runs from its attackers.
        if (m_object->m_master->m_objectClass == 0x33 && m_object->m_owner->isComputer() != 0) {
            notifyGroupOfDamage(notify);
            if (notify->m_param2 <= 0) {
                m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
                clearNotifies(time);
                return 4;
            }
            if (getObject(notify->m_from) == NULL)
                return 2;
            stopActing(1);
            runAwayFromAttackers(1, -1);
            return 3;
        }
        break;
    // Its target too close (0x1fe), or (0x200) a computer's unit that
    // shoots far enough attacking no building, wall, gate, other or
    // villager (classes 3, 0x1b, 0x27, 0x31, 4), by its player's chance
    // to keep its distance: it steps back from its target.
    case 0x1fe:
    case 0x200:
        if (notify->m_type == 0x200
            && (m_object->m_owner->isComputer() == 0 || m_object->getMaxRange() < 1.0f || getCurrentTargetType() == 3
                || getCurrentTargetType() == 0x1b || getCurrentTargetType() == 0x27
                || getCurrentTargetType() == 0x31 || getCurrentTargetType() == 4
                || static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceForArchersToMaintainDistance
                       > debug_rand(__FILE__, 0x143a) * 100 / 0x7fff))
            break;
        if (m_currentAction == 600 || notify->m_type == 0x1fe) {
            float range;
            int tooClose;
            if (notify->m_type == 0x1fe) {
                range = m_object->getMinRange();
                tooClose = 1;
            } else {
                range = m_object->getMaxRange();
                tooClose = 0;
            }
            int target = notify->m_param1;
            if (target == -1 || notify->m_type != 0x1fe)
                target = m_currentTarget;
            if (moveAwayFromTarget(target, range, tooClose) == 1)
                return 3;
        }
        return 2;
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53bcb0
int TribeSoldierUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // Its target too close (0x1fe), or (0x200) a computer's unit that
    // shoots far enough attacking no building, wall, gate, other or
    // villager (classes 3, 0x1b, 0x27, 0x31, 4), by its player's chance
    // to keep its distance: it steps back from its target.
    case 0x1fe:
    case 0x200:
        if (notify->m_type == 0x200
            && (m_object->m_owner->isComputer() == 0 || m_object->getMaxRange() < 1.0f || getCurrentTargetType() == 3
                || getCurrentTargetType() == 0x1b || getCurrentTargetType() == 0x27
                || getCurrentTargetType() == 0x31 || getCurrentTargetType() == 4
                || static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceForArchersToMaintainDistance
                       > debug_rand(__FILE__, 0x101c) * 100 / 0x7fff))
            break;
        if (m_currentAction == 600 || notify->m_type == 0x1fe) {
            float range;
            int tooClose;
            if (notify->m_type == 0x1fe) {
                range = m_object->getMinRange();
                tooClose = 1;
            } else {
                range = m_object->getMaxRange();
                tooClose = 0;
            }
            int target = notify->m_param1;
            if (target == -1 || notify->m_type != 0x1fe)
                target = m_currentTarget;
            if (moveAwayFromTarget(target, range, tooClose) == 1)
                return 3;
        }
        return 2;
    case 0x20f: {
        if (m_object->m_owner->isComputer() == 0)
            break;
        // A missile from a siege weapon (classes 0xd and 0x36) at a
        // computer's busy soldier: it steps aside to a random place within
        // 4 tiles (never its own row or column), its order given again
        // first.
        RGE_Static_Object *attacker = m_object->m_owner->m_world->getObject(notify->m_from);
        if (attacker != NULL
            && (attacker->m_master->m_objectClass == 0xd || attacker->m_master->m_objectClass == 0x36)
            && m_currentAction != -1) {
            if (m_order != -1)
                order(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                      m_desiredTargetDistance, 0, 0, m_orderPriority);
            float x = m_object->m_x - 4.0f + (float)(debug_rand(__FILE__, 0xfe7) % 8);
            if (x == m_object->m_x) {
                if (x > 10.0f)
                    x -= 2.0f;
                else
                    x += 2.0f;
            }
            float y = m_object->m_y - 4.0f + (float)(debug_rand(__FILE__, 0xfef) % 8);
            if (y == m_object->m_y) {
                if (y > 10.0f)
                    y -= 2.0f;
                else
                    y += 2.0f;
            }
            int moved = vfunc_40(x, y, m_object->m_z, 1, 1);
            if (moved == 1) {
                DAT_00adaa6c = moved;
                return 3;
            }
        }
        break;
    }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53bfa0
int TribeTowerUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    // Damage: its player told when it is destroyed (0x209), the players
    // of the units inside it that it is attacked (0x201).
    if (notify->m_type == 500) {
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        if (m_object->m_carried != NULL) {
            for (int i = 0; i < m_object->m_carried->m_count; i++) {
                WorldPlayerBase *owner = m_object->m_carried->m_objects[i]->m_owner;
                if (owner != m_object->m_owner)
                    owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
            }
        }
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53c050
// Same 0.958: the calls, tests and stores are the executable's in its
// order; the executable picks the dock's master (0x2d or 0x54) between the
// pushes of the search's arguments with a branch, the compiler here with a
// conditional move, and its frame slots differ.
int TribeTradeShipUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    switch (notify->m_type) {
    // A missile coming: dodged by its player's chance, else damage.
    case 0x20f:
        if (static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceToDodgeMissiles
            > debug_rand(__FILE__, 0xb47) * 100 / 0x7fff)
            return 2;
        // fall through
    // Damage: dead, or its player told (a human player's only of the first
    // attacker); a human player's asks for help against a new attacker it
    // does not target; a computer's, or one with no order, runs (its order
    // given again first unless it moves).
    case 500:
        notifyGroupOfDamage(notify);
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        if (m_attackers.m_count == 0 || m_object->m_owner->isComputer() == 1)
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
        if (!m_attackers.contains(notify->m_from) && m_object->m_owner->isComputer() == 0
            && m_currentTarget != notify->m_from)
            askForHelp(notify->m_from);
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        if (m_object->m_owner->isComputer() != 0 || m_order == -1) {
            if (m_currentAction != 0x262) {
                order(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                      m_desiredTargetDistance, 0, 0, m_orderPriority);
                stopActing(1);
            }
            runAwayFromAttackers(1, -1);
            return 3;
        }
        return 2;
    // Its target gone: a trader goes on to another market or dock (master
    // 0x2d for a trade cart, class 2, else 0x54), a far one first (6 when
    // it does); an explorer to the closest tile not explored; else, or
    // then, it stops.
    case 0x202:
        if (m_currentAction == 0x267) {
            int found = findNearestObject(-1, 0, 2, m_object->m_master->m_objectClass == 2 ? 0x2d : 0x54, -1, NULL);
            if (found != -1 && trade(found, 1) == 1)
                return 6;
            found = findNearestObject(-1, 1, 2, m_object->m_master->m_objectClass == 2 ? 0x2d : 0x54, -1, NULL);
            if (found != -1 && trade(found, 1) == 1)
                return 6;
        } else if (m_currentAction == 0x25d) {
            int x;
            int y;
            if (closestUndiscoveredTile(&x, &y, 1) != 1 || (addRecentPlace(x, y), explore(x, y, 1) == 0)) {
                clearTarget();
                stopActing(1);
                notifyPlayerOfEvent(notify);
            }
        }
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
        return 2;
    }
    return UnitAIModule::processNotify(notify, time);
}

// 0x53c360
int TribeTransportShipUnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    if (notify->m_type != 500) {
        if (notify->m_type != 0x20f)
            return UnitAIModule::processNotify(notify, time);
        // A missile coming: dodged by its player's chance, else damage.
        if (static_cast<WorldPlayer *>(m_object->m_owner)->m_chanceToDodgeMissiles
            > debug_rand(__FILE__, 0xc4a) * 100 / 0x7fff)
            return 2;
    }
    // Damage: dead, or its player told; a human player's asks for help
    // against a new attacker it does not target; with no order, it runs
    // unless its action is under way (its state not 2).
    notifyGroupOfDamage(notify);
    if (notify->m_param2 <= 0) {
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
        clearNotifies(time);
        return 4;
    }
    m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
    if (!m_attackers.contains(notify->m_from) && m_object->m_owner->isComputer() == 0
        && m_currentTarget != notify->m_from)
        askForHelp(notify->m_from);
    m_attackers.add(notify->m_from);
    m_object->setUnderAttack(1);
    if (m_order != -1)
        return 2;
    RGE_Action_Object *object = static_cast<RGE_Action_Object *>(m_object);
    if (object->m_actions->hasActions() && object->m_actions->getAction()->m_state != 2)
        return 3;
    runAwayFromAttackers(1, -1);
    return 3;
}

// 0x53c4d0
// Slot 10 of a villager: 1 for the orders it takes up again (0x2c1, 0x2c5,
// 0x2c9).
int TribeCivilianUnitAIModule::canResumeOrder(int order)
{
    if (order == 0x2c1 || order == 0x2c5 || order == 0x2c9)
        return 1;
    return 0;
}

// 0x53c500
// A monk's: 0x2c0 and 0x2bf.
int TribePriestUnitAIModule::canResumeOrder(int order)
{
    if (order == 0x2c0 || order == 0x2bf)
        return 1;
    return 0;
}

// 0x53c530
int TribeCivilianUnitAIModule::runAwayFromAttackers(int evenIfBusy, int attacker)
{
    return UnitAIModule::runAwayFromAttackers(evenIfBusy, attacker);
}

// 0x53c540
int TribeSiegeUnitAIModule::runAwayFromAttackers(int evenIfBusy, int attacker)
{
    // Not a carried weapon, nor of class 0x36; a computer's is told to
    // unload first (TRIBE_Combat_Object 0x8ca460).
    if (m_object->getActionTarget() == NULL && m_object->m_master->m_objectClass != 0x36) {
        if (m_object->m_owner->isComputer() != 0)
            static_cast<TRIBE_Combat_Object *>(m_object)->unloadAllCarried();
        return UnitAIModule::runAwayFromAttackers(evenIfBusy, attacker);
    }
    return 0;
}

// 0x53c590
// The masters 0x2a and 0x14b keep their state when told 2 or 1.
void TribeSiegeUnitAIModule::setState(unsigned char state)
{
    short id = m_object->m_master->m_id;
    if ((id == 0x2a || id == 0x14b) && (state == 2 || state == 1))
        return;
    UnitAIModule::setState(state);
}

// 0x53c5d0
int TribeCivilianUnitAIModule::shepherd(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x278) {
        if (static_cast<TRIBE_Combat_Object *>(m_object)->shepherd(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x278);
            if (object == NULL)
                setCurrentTarget(target, -1, 0.0f, 0.0f, 0.0f);
            else
                setCurrentTarget(target, object->m_master->m_objectClass, object->m_x, object->m_y, object->m_z);
            return 1;
        }
    }
    return 0;
}
