// t_b_obj.cpp: the game's buildings (t_b_obj.h).

#include "t_b_obj.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/render/sprite.h"
#include "aspritelist.h"
#include "engine/core/rect.h"
#include "game/campaign/scenarioserver.h"
#include "game/dlc/dlccampaign.h"
#include "game/world.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "obj_list.h"
#include "obstructionmanager.h"
#include "playerhistory.h"
#include "rgesound.h"
#include "techtree.h"
#include "terrain.h"
#include "tmasterobject.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/ai/unitaimodule.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/tribeactions.h"
#include "task.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Set while the game runs without its sounds (0xaeefbc).
extern bool g_isGeneratingMap;

// 0xde21d4: the pile the last building to fall left (makeDeadObject).
TRIBE_Combat_Object *g_lastBuildingPile;

// 0x8b9a30
TRIBE_Building_Object *TRIBE_Building_Object::getBuilding(int id)
{
    return dynamic_cast<TRIBE_Building_Object *>(getObject(id));
}

// 0x8b9a60
// The members are cleared in their order of the executable, which is not
// the other constructors'; the unique number is left as it is.
// +0x1e8 is cleared as its two bytes (lever ck: the other zeros then go
// as the executable's immediates).
// 0.767: the stores, calls and tests follow the executable's in order; it
// writes the later zeros from a register where this build writes
// immediates, and it expands the release of the load's result's failure
// where this build lets the temporary's destructor do it. Putting +0x1e8
// in the initializer list, where the executable stores it, makes this build
// write every zero from a register (0.735); chained assignments from
// +0x218 on 0.772, not kept (contorted, and the Result's release is most
// of what is left); the register's zeros are allocation, layout only.
TRIBE_Building_Object::TRIBE_Building_Object(Result *result, Stream *stream, BaseWorld *world, int load)
    : TRIBE_Combat_Object(result, stream, world, 0), m_extraActions(NULL), m_researchActions(NULL), m_garrisonedVillagerCount(0)
{
    m_removedDamagePercent = 0;
    m_actionCount = 0;
    m_headBuilding = NULL;
    m_trainingQueue = NULL;
    unk_0x218 = 0;
    m_queueCount = 0;
    m_queueEnabled = 1;
    m_queueActions = NULL;
    unk_0x224 = 0;
    m_queueWaitReason = -1;
    m_relicCount = 0;
    m_specificRelicCount = 0;
    unk_0x230 = 0;
    unk_0x24c = NULL;
    unk_0x254 = 0;
    m_isNotSolid = 0;
    m_snowState = 0;
    unk_0x258[0] = 0;
    unk_0x258[1] = 0;
    unk_0x258[2] = 0;
    unk_0x258[3] = 0;
    unk_0x258[4] = 0;
    unk_0x258[5] = 0;
    unk_0x258[6] = 0;
    m_isFirstUpdate = 1;
    m_gateCloseTimer = 0;
    m_hiddenTerrain = 0xff;
    m_isVisibilityFollowed = 0;
    unk_0x288 = 0;
    *result = Result(*result);
    if (result->failure)
        return;
    m_annexes[0] = NULL;
    m_annexes[1] = NULL;
    m_annexes[2] = NULL;
    m_annexes[3] = NULL;
    m_hasGatherPoint = 0;
    m_gatherPointZ = 0;
    m_gatherPointY = 0;
    m_gatherPointX = 0;
    m_gatherPointObject = -1;
    m_gatherPointMaster = -1;
    if (load) {
        *result = TRIBE_Building_Object::load(stream, world);
        if (result->failure)
            return;
    }
    short objectClass = m_master->m_objectClass;
    if (objectClass != 0x33 && objectClass != 0x36 && !m_isNotSolid && (m_headBuilding == NULL || objectClass == 0x27))
        unk_0x288 = m_owner->m_buildingTiles->addBuilding(this, g_unifiedVisMapRows[(int)m_y] + (int)m_x);
}

// 0x8b9d80
// 0.978, and 0x8ba040 0.977: +0x1e8 cleared as its two bytes (lever ck)
// gives the executable's immediate zeros; what is left is where the
// compiler schedules that store and two others (layout only).
TRIBE_Building_Object::TRIBE_Building_Object(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x,
                                             float y, float z, int setUp)
    : TRIBE_Combat_Object(master, owner, x, y, z, 0), m_extraActions(NULL), m_researchActions(NULL), m_garrisonedVillagerCount(0)
{
    m_removedDamagePercent = 0;
    m_actionCount = 0;
    unk_0x218 = 0;
    m_queueCount = 0;
    m_queueActions = NULL;
    unk_0x224 = 0;
    m_headBuilding = NULL;
    m_trainingQueue = NULL;
    m_queueEnabled = 1;
    m_queueWaitReason = -1;
    m_relicCount = 0;
    m_specificRelicCount = 0;
    unk_0x230 = 0;
    unk_0x24c = NULL;
    unk_0x254 = 0;
    m_isNotSolid = 0;
    m_snowState = 0;
    unk_0x258[0] = 0;
    unk_0x258[1] = 0;
    unk_0x258[2] = 0;
    unk_0x258[3] = 0;
    unk_0x258[4] = 0;
    unk_0x258[5] = 0;
    unk_0x258[6] = 0;
    m_isFirstUpdate = 1;
    m_gateCloseTimer = 0;
    m_hiddenTerrain = 0xff;
    m_isVisibilityFollowed = 0;
    m_uniqueBuildId = -1;
    unk_0x288 = 0;
    m_annexes[0] = NULL;
    m_annexes[1] = NULL;
    m_annexes[2] = NULL;
    m_annexes[3] = NULL;
    m_hasGatherPoint = 0;
    m_gatherPointZ = 0;
    m_gatherPointY = 0;
    m_gatherPointX = 0;
    m_gatherPointObject = -1;
    m_gatherPointMaster = -1;
    if (setUp)
        init(master, owner, x, y, z);
    if (m_master->m_id == 0x114)
        startTaskById(static_cast<RGE_Master_Action_Object *>(m_master)->m_defaultTaskId);
    short objectClass = m_master->m_objectClass;
    if (objectClass != 0x33 && objectClass != 0x36 && !m_isNotSolid && (m_headBuilding == NULL || objectClass == 0x27))
        unk_0x288 = m_owner->m_buildingTiles->addBuilding(this, g_unifiedVisMapRows[(int)m_y] + (int)m_x);
}

// 0x8ba040
// 0.977: as the constructor above (layout only).
TRIBE_Building_Object::TRIBE_Building_Object(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x,
                                             float y, float z, int uniqueBuildId, int setUp)
    : TRIBE_Combat_Object(master, owner, x, y, z, 0), m_extraActions(NULL), m_researchActions(NULL), m_garrisonedVillagerCount(0)
{
    m_removedDamagePercent = 0;
    m_actionCount = 0;
    unk_0x218 = 0;
    m_queueCount = 0;
    m_queueActions = NULL;
    unk_0x224 = 0;
    m_relicCount = 0;
    m_specificRelicCount = 0;
    unk_0x230 = 0;
    unk_0x24c = NULL;
    unk_0x254 = 0;
    m_isNotSolid = 0;
    m_snowState = 0;
    m_headBuilding = NULL;
    m_trainingQueue = NULL;
    m_queueEnabled = 1;
    m_queueWaitReason = -1;
    unk_0x258[0] = 0;
    unk_0x258[1] = 0;
    unk_0x258[2] = 0;
    unk_0x258[3] = 0;
    unk_0x258[4] = 0;
    unk_0x258[5] = 0;
    unk_0x258[6] = 0;
    m_gateCloseTimer = 0;
    m_isFirstUpdate = 1;
    m_hiddenTerrain = 0xff;
    m_isVisibilityFollowed = 0;
    m_uniqueBuildId = uniqueBuildId;
    unk_0x288 = 0;
    m_annexes[0] = NULL;
    m_annexes[1] = NULL;
    m_annexes[2] = NULL;
    m_annexes[3] = NULL;
    m_hasGatherPoint = 0;
    m_gatherPointZ = 0;
    m_gatherPointY = 0;
    m_gatherPointX = 0;
    m_gatherPointObject = -1;
    m_gatherPointMaster = -1;
    if (setUp)
        init(master, owner, x, y, z);
    if (m_master->m_id == 0x114)
        startTaskById(static_cast<RGE_Master_Action_Object *>(m_master)->m_defaultTaskId);
    if (m_master->m_objectClass != 0x33 && m_master->m_objectClass != 0x36 && !m_isNotSolid && m_headBuilding == NULL)
        unk_0x288 = m_owner->m_buildingTiles->addBuilding(this, g_unifiedVisMapRows[(int)m_y] + (int)m_x);
}

// 0x8ba2f0, 0x8ba610 (deleting)
// 0.987 with the farm's terrain in a one-element byte array
// (lever s, as in destroy); the rest is the frame's first slots.
TRIBE_Building_Object::~TRIBE_Building_Object()
{
    m_owner->m_buildingTiles->removeBuilding(this);
    if (m_isVisibilityFollowed) {
        m_owner->m_buildingVisibility->removeBuilding(this);
        m_isVisibilityFollowed = 0;
    }
    if (m_annexes[0] != NULL)
        m_annexes[0]->m_headBuilding = NULL;
    if (m_annexes[1] != NULL)
        m_annexes[1]->m_headBuilding = NULL;
    if (m_annexes[2] != NULL)
        m_annexes[2]->m_headBuilding = NULL;
    if (m_annexes[3] != NULL)
        m_annexes[3]->m_headBuilding = NULL;
    TRIBE_Building_Object *head = m_headBuilding;
    if (head != NULL) {
        for (int i = 0; i < 4; i++) {
            if (head->m_annexes[i] == this) {
                head->m_annexes[i] = NULL;
                break;
            }
        }
    }
    if (m_extraActions != NULL) {
        delete m_extraActions;
        m_extraActions = NULL;
    }
    if (m_researchActions != NULL) {
        delete m_researchActions;
        m_researchActions = NULL;
    }
    cancelTrainingQueue();
    if (m_queueActions != NULL) {
        delete m_queueActions;
        m_queueActions = NULL;
    }
    if (m_trainingQueue != NULL) {
        free(m_trainingQueue);
        m_trainingQueue = NULL;
    }
    if (unk_0x24c != NULL) {
        World *world = static_cast<World *>(m_owner->m_world);
        if (world->m_wonders != NULL && world->m_wonders->findById(m_id) == this)
            static_cast<World *>(m_owner->m_world)->m_wonders->removeNode(this, NULL);
        unk_0x24c = NULL;
    }
    unsigned char terrainId = m_owner->m_world->m_map->terrainAt((int)m_x, (int)m_y);
    Terrain *terrain = g_terrains[terrainId].pointer;
    short masterId = m_master->m_id;
    if ((masterId == 0x165 || masterId == 0x4a4) && m_owner->m_world->m_gameState == 0) {
        unsigned char farmTerrain[1] = {(unsigned char)(terrain->isRiceFarm() ? 0x36 : 0x1b)};
        setTerrain(farmTerrain[0]);
    } else if ((masterId == 0x32 || masterId == 0x4a3) && m_owner->m_world->m_gameState == 0) {
        if (terrain->isLandFarm() && terrainId != 8)
            setTerrain(0x1b);
        if (terrain->isRiceFarm() && terrainId != 0x40)
            setTerrain(0x36);
    }
    if (!m_isObstructionRemoved && m_tile != NULL && m_headBuilding == NULL) {
        float radiusX = m_master->m_radiusX;
        float radiusY = m_master->m_radiusY;
        m_owner->m_world->m_map->clearTileFlags((int)(m_x - radiusX), (int)(m_y - radiusY),
                                              (int)(radiusX + m_x - 0.01f), (int)(radiusY + m_y - 0.01f));
    }
    if (m_snowState == 1) {
        m_spriteList->removeSprite(static_cast<TRIBE_Master_Building_Object *>(m_master)->m_snowGraphic);
        m_snowState = 0;
    }
}

// 0x8ba640
// An object taken in (the combat object's): a villager (class 4) counted
// in +0x1f4; a class 'F' unit with +0x1a8 set counted in +0x230; a
// class 0x2a unit, for an owner whose +0x34 is set, counted in +0x228 and
// in the owner's attribute 7.
void TRIBE_Building_Object::addCarriedObject(RGE_Static_Object *object)
{
    TRIBE_Combat_Object::addCarriedObject(object);
    if (object->m_master->m_objectClass == 4)
        m_garrisonedVillagerCount++;
    if (object->m_master->m_masterType == 'F' && static_cast<TRIBE_Combat_Object *>(object)->m_raiderBuildCountdown != 0)
        unk_0x230++;
    if (object->m_master->m_objectClass == 0x2a && m_owner->m_culture != 0) {
        m_relicCount++;
        m_owner->m_attributes[7] += 1.0f;
    }
}

// 0x8ba6b0
// Units of a master added to the queue of training, as many as it has room
// for (15 in all; a full queue tells the game, notice 0x84) and as its
// owner can pay for (one fewer each time it cannot, down to one); the
// population they take (attribute 0x50) held, then the last entry made
// longer when it is of the same master, else a new entry (the queue grown
// by 10 when full).
void TRIBE_Building_Object::addToQueue(short master, short count)
{
    if (m_queueCount >= 15) {
        g_game->notify(0x84, m_owner->m_index, master, 0, 0);
        return;
    }
    if (m_queueCount + count > 15)
        count = 15 - m_queueCount;
    if (!static_cast<WorldPlayer *>(m_owner)->payMasterCost(master, (float)count, 1)) {
        do {
            if (count <= 1)
                return;
            count--;
        } while (!static_cast<WorldPlayer *>(m_owner)->payMasterCost(master, (float)count, 1));
    }
    m_owner->setAttribute(0x50, static_cast<WorldPlayer *>(m_owner)->getMasterPopulation(master) * (float)count, 0);
    if (m_queueEntryCount > 0 && m_trainingQueue[m_queueEntryCount - 1].m_master == master) {
        m_trainingQueue[m_queueEntryCount - 1].m_count += count;
        m_queueCount += count;
        m_unqueuedCount++;
        return;
    }
    if (m_queueEntryCount == m_queueCapacity) {
        TrainingQueueEntry *entries =
            static_cast<TrainingQueueEntry *>(calloc(m_queueCapacity + 10, sizeof(TrainingQueueEntry)));
        if (entries == nullptr)
            return;
        if (m_trainingQueue != nullptr) {
            for (short i = 0; i < m_queueCapacity; i++) {
                entries[i].m_master = m_trainingQueue[i].m_master;
                entries[i].m_count = m_trainingQueue[i].m_count;
            }
            free(m_trainingQueue);
        }
        m_queueCapacity += 10;
        m_trainingQueue = entries;
    }
    m_trainingQueue[m_queueEntryCount].m_master = master;
    m_trainingQueue[m_queueEntryCount].m_count = count;
    m_queueEntryCount++;
    m_queueCount += count;
    m_unqueuedCount++;
}

// 0x8ba8a0
// The first entry of the queue one unit shorter once that unit is out: the
// population it held taken back (attribute 0x50), the counts lowered, and
// an entry left empty dropped (the rest moved up).
void TRIBE_Building_Object::removeTrainedUnit()
{
    if (m_queueEntryCount == 0)
        return;
    m_owner->setAttribute(0x50, -static_cast<WorldPlayer *>(m_owner)->getMasterPopulation(m_trainingQueue->m_master), 0);
    m_trainingQueue->m_count--;
    m_queueCount--;
    m_unqueuedCount++;
    if (m_trainingQueue->m_count < 1) {
        m_queueEntryCount--;
        for (int i = 0; i < m_queueEntryCount; i++) {
            m_trainingQueue[i].m_master = m_trainingQueue[i + 1].m_master;
            m_trainingQueue[i].m_count = m_trainingQueue[i + 1].m_count;
        }
    }
}

// 0x8ba960
// 0.989 with the hit points' scale under
// `!(trainTime < 1)` (the executable's ja over the multiplication) and the
// new total held in a local.
// NaN, behaviour: the last test is the executable's jb to
// `return false` (`!(total >= trainTime)`): a NaN total returns false
// unfinished, where `total < trainTime` would finish the building.
bool TRIBE_Building_Object::addBuildWork(float work)
{
    for (int i = 0; i < 4; i++) {
        if (m_annexes[i] != NULL)
            m_annexes[i]->addBuildWork(work);
    }
    if (m_state == 0 && m_hitPoints >= 1.0f) {
        if (m_isNotSolid) {
            makeSolid();
            removeOverlappingFoundations();
        }
        TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        float built = m_buildPoints;
        if (built + work > (float)master->m_trainTime)
            work = (float)master->m_trainTime - built;
        float hitPoints = (float)master->m_hitPoints;
        if (!((float)master->m_trainTime < 1.0f))
            hitPoints = hitPoints * work / (float)master->m_trainTime + m_hitPoints;
        m_hitPoints = hitPoints;
        if (hitPoints > (float)master->m_hitPoints)
            m_hitPoints = (float)master->m_hitPoints;
        float total = built + work;
        m_buildPoints = total;
        if (!(total >= (float)master->m_trainTime))
            return false;
        set_object_state(2);
    }
    return true;
}

// 0x8baa90
// Slot 68: the combat object's factor against a target, raised a fifth
// when +0x22c is above 0 (else a tenth when +0x228 is), and lowered the same
// way by a building target's own +0x22c or +0x228.
// Exact with the target's two cases as if/else storing the
// factor: `return factor / 1.2f` would return the x87 quotient unrounded where
// the executable rounds it to a float (divss) first (a behaviour fix).
float TRIBE_Building_Object::getAttackFactor(RGE_Static_Object *target)
{
    float factor = TRIBE_Combat_Object::getAttackFactor(target);
    if (m_specificRelicCount > 0)
        factor = factor * 1.2f;
    else if (m_relicCount > 0)
        factor = factor * 1.1f;
    if (target->m_master->m_masterType == 80) {
        TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(target);
        if (building->m_specificRelicCount > 0)
            factor = factor / 1.2f;
        else if (building->m_relicCount > 0)
            factor = factor / 1.1f;
    }
    return factor;
}

// 0x8bab30
void TRIBE_Building_Object::setFrameFromHeldAmount()
{
    TRIBE_Combat_Object::setFrameFromHeldAmount();
}

// 0x8bab40
void TRIBE_Building_Object::removeWithRefund()
{
    setAlive(0);
    if (m_selectionFlags & 1)
        m_owner->removeFromSelection(this);
    TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(m_master);
    float left;
    if (m_state < 2 && m_hitPoints >= 1.0f)
        left = ((float)master->m_trainTime - m_buildPoints) / (float)master->m_trainTime;
    else
        left = 0.0f;
    float share = 1.0f < left ? 1.0f : left;
    if (m_isNotSolid && m_hitPoints > 0.0f)
        share = 1.0f;
    else if (!(share > 0.0f))
        goto refunded;
    for (int i = 0; i < 3; i++) {
        master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        short type = master->m_resourceCosts[i].type;
        if (type >= 0 && (char)master->m_resourceCosts[i].paid != 0)
            m_owner->setAttribute(type, (float)master->m_resourceCosts[i].amount * share, 0);
    }
refunded:
    if (m_isVisibilityFollowed)
        setVisibilityFollowed(0);
    m_hitPoints = 0.0f;
    if (m_state < 2 && m_isNotSolid)
        flagForDeletion();
    static_cast<WorldPlayer *>(m_owner)->buildFailed(6, -1, 0, m_x, m_y, m_uniqueBuildId, -1);
}

// 0x8bac90
// 0.953 with the radii and the bottom held in one-element arrays
// (lever ag: the executable keeps them next to the frame's top).
// 0.917 (the map read from the world at each use,
// lever m): the loads, tests, clamps and the call match in order; the
// executable computes the four floats before converting them and runs the
// loops as counts down over a row pointer (layout only, two attempts).
// The foundations that are not solid yet (+0x255) of any player within its
// size of it (both ways measured with the masters' x radii) on the tiles
// around it, five more each way, removed with their costs given back.
void TRIBE_Building_Object::removeOverlappingFoundations()
{
    float radiusX[1] = {m_master->m_radiusX};
    float radiusY[1] = {m_master->m_radiusY};
    int left = (int)(m_x - radiusX[0]) - 5;
    int right = (int)(m_x + radiusX[0]) + 5;
    int top = (int)(m_y - radiusY[0]) - 5;
    int bottom[1] = {(int)(m_y + radiusY[0]) + 5};
    RGE_Tile **rows = m_owner->m_world->m_map->m_tileRows;
    if (left < 0)
        left = 0;
    if (right >= m_owner->m_world->m_map->m_width)
        right = m_owner->m_world->m_map->m_width - 1;
    if (bottom[0] >= m_owner->m_world->m_map->m_height)
        bottom[0] = m_owner->m_world->m_map->m_height - 1;
    if (top < 0)
        top = 0;
    for (int y = top; y <= bottom[0]; y++) {
        for (int x = left; x <= right; x++) {
            RGE_Tile *tile = &rows[y][x];
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                if (object->m_master->m_masterType == 80
                    && static_cast<TRIBE_Building_Object *>(object)->m_isNotSolid) {
                    float dx = object->m_x - m_x;
                    float dy = object->m_y - m_y;
                    if (dx < 0.0f)
                        dx = -dx;
                    if (dy < 0.0f)
                        dy = -dy;
                    float objectRadius = object->m_master->m_radiusX;
                    float radius = m_master->m_radiusX;
                    if (dx < objectRadius + radius && dy < objectRadius + radius)
                        static_cast<TRIBE_Building_Object *>(object)->removeWithRefund();
                }
            }
        }
    }
}

// 0x8bae30
// Slot 220 (deleted by its owner): marked as the combat object does (+0x1d8),
// its share of damage kept (+0x1e8), then removed with its costs given back.
void TRIBE_Building_Object::removeByOwner()
{
    m_removedByOwner = 1;
    m_removedDamagePercent = m_damagePercent;
    removeWithRefund();
}

// 0x8bae50
// Taken over by another player: its annexes first; the attributes a
// finished one gives (and its hold of attribute 4) taken from the old
// owner, a foundation's sight (slot 62) too; its actions and its queue of
// training dropped, out of the old owner's building lists; then the
// combat object's change, into the new owner's lists, a foundation's
// sight given (slot 61); a finished one makes its stack unit and
// researches its technology for the new owner and gives it its
// attributes. What it carried is let out, then let go of (slots 58, 29).
void TRIBE_Building_Object::changeOwner(WorldPlayerBase *owner)
{
    for (int i = 0; i < 4; i++) {
        if (m_annexes[i] != NULL)
            m_annexes[i]->changeOwner(owner);
    }
    if (m_state == 2) {
        for (int i = 0; i < 3; i++) {
            if (m_master->m_attributeFlag[i] >= 4 && m_master->m_attributeTypeHeld[i] >= 0)
                m_owner->setAttribute(m_master->m_attributeTypeHeld[i], -m_master->m_attributeAmountHeld[i], 0);
        }
        if (m_heldAttribute == 4)
            m_owner->setAttribute(4, -m_heldAmount, 0);
    }
    if (m_state == 0)
        unexploreTerrain(m_owner, 1, -1, 0);
    m_actions->removeAll();
    m_extraActions->removeAll();
    m_researchActions->removeAll();
    cancelTrainingQueue();
    if (unk_0x288 != 0)
        m_owner->m_buildingTiles->removeBuilding(this);
    if (m_isVisibilityFollowed)
        m_owner->m_buildingVisibility->removeBuilding(this);
    TRIBE_Combat_Object::changeOwner(owner);
    if (m_isVisibilityFollowed)
        owner->m_buildingVisibility->addBuilding(this);
    if (unk_0x288 != 0)
        unk_0x288 = owner->m_buildingTiles->addBuilding(this, &g_unifiedVisMapRows[(int)m_y][(int)m_x]);
    if (m_state == 0)
        exploreTerrain(m_owner, 1, -1, 0);
    if (m_state == 2) {
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_stackUnitId > -1)
            m_owner->m_masterObjects[static_cast<TRIBE_Master_Building_Object *>(m_master)->m_stackUnitId]
                ->make_new_obj(m_owner, m_x, m_y, m_z);
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_researchId > -1)
            static_cast<WorldPlayer *>(m_owner)->m_techTree->research(
                static_cast<TRIBE_Master_Building_Object *>(m_master)->m_researchId);
    }
    if (m_state == 2) {
        for (int i = 0; i < 3; i++) {
            if (m_master->m_attributeFlag[i] >= 4 && m_master->m_attributeTypeHeld[i] >= 0)
                m_owner->setAttribute(m_master->m_attributeTypeHeld[i], m_master->m_attributeAmountHeld[i], 0);
        }
        if (m_heldAttribute == 4)
            m_owner->setAttribute(4, m_heldAmount, 0);
    }
    int i = m_carried != NULL ? m_carried->m_count : 0;
    while (--i >= 0)
        ejectObject(m_carried->m_objects[i], -1.0f, -1.0f);
    i = m_carried != NULL ? m_carried->m_count : 0;
    while (--i >= 0) {
        RGE_Static_Object *object = m_carried->m_objects[i];
        object->leaveCarrier();
        object->flagForDeletion();
    }
}

// 0x8bb170
// The building's tiles given a terrain (a farm's, its foundation's, or 1 to
// put them back; 8 and 0x40 ask for the farm's 0x1b and 0x36). Outside the
// editor's mode 4 (but for masters 0x32 and 0x4a3) the terrain is laid
// hidden (0x8c02a0's 0) and kept at +0x27c when the viewed player is
// another and does not see the tile (with fog on, or the map not shown and
// the tile never explored); otherwise laid at once (1).
// 0.964: the executable loads both of the map's flags into registers before
// testing the first; named locals fold away (rule 2).
void TRIBE_Building_Object::setTerrain(unsigned char terrain)
{
    if (g_game->prog_mode.pointer->m_mode == 4 && m_master->m_id != 0x32 && m_master->m_id != 0x4a3)
        return;
    BaseWorld *world = m_owner->m_world;
    WorldPlayerBase *viewer = g_nullWorldPlayerIndex.m_value == world->m_localPlayerIndex ? NULL
                                                                      : world->m_players[world->m_localPlayerIndex].get();
    if (terrain == 8) {
        if (viewer == m_owner)
            goto now;
        terrain = 0x1b;
    } else if (terrain == 0x40) {
        if (viewer == m_owner)
            goto now;
        terrain = 0x36;
    }
    if (viewer != m_owner && terrain != 1 && terrain != 0x1c && terrain != 0xe) {
        char visible = viewer->m_visibleMap->get_visible((int)m_x, (int)m_y);
        if (visible != 15) {
            RGE_Map *map = viewer->m_world->m_map;
            if (map->m_fogFlag != 0 || (map->m_mapVisibleFlag == 0 && visible != (char)0x80)) {
                m_hiddenTerrain = terrain;
                layTerrain(terrain, 0);
                return;
            }
        }
    }
now:
    layTerrain(terrain, 1);
}

// 0x8bb260
// The eight tiles around its own, in the order above, below, left, right,
// then the corners above left, above right, below left, below right: on
// each, an object of its master (a gate, 0x75, takes one of class 0x27; one
// of class 0x27 a gate) of its owner, or none.
int TRIBE_Building_Object::getWallNeighbours(RGE_Static_Object **neighbours)
{
    short neighbourX = 0;
    short neighbourY = 0;
    RGE_Map *map = m_owner->m_world->m_map;
    short x = (short)(int)m_x;
    short y = (short)(int)m_y;
    short width = (short)map->m_width;
    short height = (short)map->m_height;
    short lastX = width - 1;
    short lastY = height - 1;
    int count = 0;
    for (int i = 0; i < 8; i++) {
        neighbours[i] = NULL;
        switch (i) {
        case 0:
            neighbourX = x;
            neighbourY = y - 1;
            break;
        case 1:
            neighbourX = x;
            neighbourY = y + 1;
            break;
        case 2:
            neighbourX = x - 1;
            neighbourY = y;
            break;
        case 3:
            neighbourX = x + 1;
            neighbourY = y;
            break;
        case 4:
            neighbourX = x - 1;
            neighbourY = y - 1;
            break;
        case 5:
            neighbourX = x + 1;
            neighbourY = y - 1;
            break;
        case 6:
            neighbourX = x - 1;
            neighbourY = y + 1;
            break;
        case 7:
            neighbourX = x + 1;
            neighbourY = y + 1;
            break;
        }
        if (neighbourX >= 0 && neighbourX <= lastX && neighbourY >= 0 && neighbourY <= lastY) {
            RGE_Static_Object *object = map->findObject(&map->m_tileRows[neighbourY][neighbourX], m_master->m_id,
                                                        -1.0f, -1.0f, 0, 0, NULL);
            if (object == NULL) {
                if (m_master->m_id == 0x75)
                    object = map->findObjectOfClass(&map->m_tileRows[neighbourY][neighbourX], 0x27);
                else if (m_master->m_objectClass == 0x27)
                    object = map->findObject(&map->m_tileRows[neighbourY][neighbourX], 0x75, -1.0f, -1.0f, 0, 0, NULL);
                else
                    continue;
                if (object == NULL)
                    continue;
            }
            if (object->m_owner == m_owner) {
                neighbours[i] = object;
                count++;
            }
        }
    }
    return count;
}

// 0x8bb470
// The terrain kept hidden from the viewed player (+0x27c, setTerrain) laid
// at once, and none kept.
void TRIBE_Building_Object::layHiddenTerrain()
{
    if (m_hiddenTerrain != 0xff) {
        layTerrain(m_hiddenTerrain, 1);
        m_hiddenTerrain = 0xff;
    }
}

// 0x8bb490
// A wall's frame (one with a sprite) from its neighbours (getWallNeighbours): straight across
// one way or the other (1, 0), along one diagonal or the other (3, 4), else
// a post (2); then, when asked, each neighbour's anew. A building of
// class 0x27 keeps its frame.
void TRIBE_Building_Object::updateWallFrame(int neighboursToo)
{
    if (m_sprite == NULL)
        return;
    RGE_Static_Object *neighbours[8];
    getWallNeighbours(neighbours);
    if (m_master->m_objectClass != 0x27) {
        setFrameUnlessWall();
        if (neighbours[0] && neighbours[1] && !neighbours[2] && !neighbours[3])
            setFrame(1);
        else if (neighbours[2] && neighbours[3] && !neighbours[0] && !neighbours[1])
            setFrame(0);
        else if (neighbours[4] && neighbours[7] && !neighbours[5] && !neighbours[6])
            setFrame(3);
        else if (neighbours[5] && neighbours[6] && !neighbours[4] && !neighbours[7])
            setFrame(4);
        else
            setFrame(2);
    }
    if (neighboursToo) {
        for (int i = 0; i < 8; i++) {
            if (neighbours[i] != NULL)
                static_cast<TRIBE_Building_Object *>(neighbours[i])->updateWallFrame(0);
        }
    }
}

// 0x8bb570
// Upgrade to another master (from research): a building still showing its
// master's construction sprite shows the new one's; the snow sprite laid on
// it (pickSnow) swapped for the new master's, between the same random-seed
// save and restore as where it is laid; then the combat object's upgrade,
// and a wall's frame and its neighbours' anew.
void TRIBE_Building_Object::upgradeTo(RGE_Master_Static_Object *master)
{
    TRIBE_Master_Building_Object *newMaster = static_cast<TRIBE_Master_Building_Object *>(master);
    if (m_sprite == static_cast<TRIBE_Master_Building_Object *>(m_master)->m_constructionGraphic)
        new_sprite(newMaster->m_constructionGraphic);
    int seed = debug_rand(__FILE__, 2360);
    g_syncLogger->FUN_0076dca0(0, "copy snow", __FILE__, 2361);
    if (m_snowState == 1) {
        m_spriteList->removeSprite(static_cast<TRIBE_Master_Building_Object *>(m_master)->m_snowGraphic);
        m_spriteList->addSprite(newMaster->m_snowGraphic, 0x4b, 0, 0, 0);
    }
    g_syncLogger->FUN_0076dca0(1, "copy snow", __FILE__, 2367);
    debug_srand(__FILE__, 2368, seed);
    TRIBE_Combat_Object::upgradeTo(master);
    if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_adjacentMode)
        updateWallFrame(1);
}

// The trebuchet's masters (42 set up, 331 packed, and the four others of
// its kind: 682, 683, 729, 730), which count as units where the other
// buildings count as buildings (inline: the executable tests them at each
// use: a macro, as the compiler here keeps an inline function out of line).
#define isTrebuchetMaster(id)                                                                                     \
    ((id) == 0x2a || (id) == 0x14b || (id) == 0x2aa || (id) == 0x2da || (id) == 0x2ab || (id) == 0x2d9)

// 0x8bb650
// Damaged: no longer followed for the others' sight; an annex hit with
// `unk` set passes the attack to its head building. One with hit points
// takes the combat object's damage (not TRIBE_Combat_Object's), never
// more than one point short of what it had while it stays. A building of
// a player that falls below one point is a castle's (7) or a wonder's (5)
// event in the attacker's history; one that is no annex and no wall piece
// (72, 117, 155) counts for the attacker (units killed, 0x14, for a
// trebuchet, else buildings razed, 0x2b; the value of its costs paid in
// gold, stone and wood, 0xaa, 0xac) and for its owner (lost: 0x98, 0x99,
// 0x9a, 0x9b), and in the counts of each by the other's index (1 to 8).
// Then its hit points shown for 60 turns, and given to its annexes.
void TRIBE_Building_Object::takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                                     RGE_Static_Object *attacker, int unk)
{
    float hitPoints = m_hitPoints;
    if (m_isVisibilityFollowed)
        setVisibilityFollowed(0);
    if (unk != 0 && m_headBuilding != NULL) {
        m_headBuilding->takeDamage(count, attacks, factor, player, attacker, 1);
        return;
    }
    float value = 0.0f;
    if (m_hitPoints <= 0.0f)
        return;
    RGE_Combat_Object::takeDamage(count, attacks, factor, player, attacker, 1);
    if (hitPoints - m_hitPoints < 1.0)
        m_hitPoints = hitPoints - 1.0f;
    if (m_owner->m_index > 0 && m_hitPoints < 1.0) {
        if (m_master->m_id == 0x52)
            static_cast<WorldPlayer *>(player)->m_history->addEvent(7, (float)m_owner->m_index, 0.0f, 0);
        if (m_master->m_id == 0x114)
            static_cast<WorldPlayer *>(player)->m_history->addEvent(5, (float)m_owner->m_index, 0.0f, 0);
        if (m_headBuilding == NULL) {
            RGE_Master_Static_Object *master = m_master;
            short id = master->m_id;
            if (id != 0x48 && id != 0x75 && id != 0x9b) {
                TRIBE_Master_Building_Object *building = static_cast<TRIBE_Master_Building_Object *>(master);
                if (building->m_resourceCosts[0].type >= 0 && (char)building->m_resourceCosts[0].paid == 1)
                    value += (float)building->m_resourceCosts[0].amount;
                if (building->m_resourceCosts[1].type >= 0 && (char)building->m_resourceCosts[1].paid == 1)
                    value += (float)building->m_resourceCosts[1].amount;
                if (building->m_resourceCosts[2].type >= 0 && (char)building->m_resourceCosts[2].paid == 1)
                    value = (float)building->m_resourceCosts[2].amount + value;
                if (isTrebuchetMaster(id)) {
                    player->setAttribute(0x14, 1.0f, 0);
                    player->setAttribute(0xaa, value, 0);
                    m_owner->setAttribute(0x9a, 1.0f, 0);
                    m_owner->setAttribute(0x98, value, 0);
                } else {
                    player->setAttribute(0x2b, 1.0f, 0);
                    player->setAttribute(0xaa, value, 0);
                    m_owner->setAttribute(0x98, value, 0);
                    m_owner->setAttribute(0x9b, 1.0f, 0);
                }
                switch (m_owner->m_index) {
                case 1:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x45, 1.0f, 0);
                    else
                        player->setAttribute(0x76, 1.0f, 0);
                    break;
                case 2:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x46, 1.0f, 0);
                    else
                        player->setAttribute(0x77, 1.0f, 0);
                    break;
                case 3:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x47, 1.0f, 0);
                    else
                        player->setAttribute(0x78, 1.0f, 0);
                    break;
                case 4:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x48, 1.0f, 0);
                    else
                        player->setAttribute(0x79, 1.0f, 0);
                    break;
                case 5:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x49, 1.0f, 0);
                    else
                        player->setAttribute(0x7a, 1.0f, 0);
                    break;
                case 6:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x4a, 1.0f, 0);
                    else
                        player->setAttribute(0x7b, 1.0f, 0);
                    break;
                case 7:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x4b, 1.0f, 0);
                    else
                        player->setAttribute(0x7c, 1.0f, 0);
                    break;
                case 8:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x4c, 1.0f, 0);
                    else
                        player->setAttribute(0x7d, 1.0f, 0);
                    break;
                }
                switch (player->m_index) {
                case 1:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x88, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x90, 1.0f, 0);
                    break;
                case 2:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x89, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x91, 1.0f, 0);
                    break;
                case 3:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8a, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x92, 1.0f, 0);
                    break;
                case 4:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8b, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x93, 1.0f, 0);
                    break;
                case 5:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8c, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x94, 1.0f, 0);
                    break;
                case 6:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8d, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x95, 1.0f, 0);
                    break;
                case 7:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8e, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x96, 1.0f, 0);
                    break;
                case 8:
                    if (isTrebuchetMaster(m_master->m_id))
                        m_owner->setAttribute(0x8f, 1.0f, 0);
                    else
                        m_owner->setAttribute(0x97, 1.0f, 0);
                    break;
                }
                player->setAttribute(0xac, value, 0);
                m_owner->setAttribute(0x99, value, 0);
                switch (m_owner->m_index) {
                case 1:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x6e, value, 0);
                    else
                        player->setAttribute(0x7e, value, 0);
                    break;
                case 2:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x6f, value, 0);
                    else
                        player->setAttribute(0x7f, value, 0);
                    break;
                case 3:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x70, value, 0);
                    else
                        player->setAttribute(0x80, value, 0);
                    break;
                case 4:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x71, value, 0);
                    else
                        player->setAttribute(0x81, value, 0);
                    break;
                case 5:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x72, value, 0);
                    else
                        player->setAttribute(0x82, value, 0);
                    break;
                case 6:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x73, value, 0);
                    else
                        player->setAttribute(0x83, value, 0);
                    break;
                case 7:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x74, value, 0);
                    else
                        player->setAttribute(0x84, value, 0);
                    break;
                case 8:
                    if (isTrebuchetMaster(m_master->m_id))
                        player->setAttribute(0x75, value, 0);
                    else
                        player->setAttribute(0x85, value, 0);
                    break;
                }
            }
        }
    }
    m_damagedLatelyTimer = 60;
    for (int i = 0; i < 4; i++) {
        if (m_annexes[i] != NULL)
            m_annexes[i]->m_hitPoints = m_hitPoints;
    }
}

// 0x8bc2e0
void TRIBE_Building_Object::makeNotSolid()
{
    if (!m_hasOwnMaster && m_buildPoints == 0.0f && !m_isNotSolid) {
        logDebug("TribeBuildingObj ROO 1.");
        g_obstructionManager->removeObject(this);
        m_master = m_master->copy();
        m_hasOwnMaster = 1;
        m_master->m_radiusZ = 0.0f;
        m_master->m_areaEffectLevel = 0;
        m_owner->m_buildingTiles->removeBuilding(this);
        unk_0x288 = 0;
        m_isNotSolid = 1;
    }
}

// 0x8bc370
// Taken out of the world: out of the followed buildings, the attributes
// its finish gave taken back (state 2), then the action object's, and out
// of its owner's buildings' tiles.
void TRIBE_Building_Object::flagForDeletion()
{
    if (m_isVisibilityFollowed)
        setVisibilityFollowed(0);
    if (m_state == 2)
        takeBackFinishedAttributes();
    RGE_Action_Object::flagForDeletion();
    m_owner->m_buildingTiles->removeBuilding(this);
    unk_0x288 = 0;
}

// 0x8bc3c0
// A foundation (state 0, nothing made yet) is drawn only for the viewed
// player's allies (both ways); the terrain kept hidden is laid first.
void TRIBE_Building_Object::draw(TDrawArea *area, short x, short y, RGE_Color_Table *colorTable)
{
    if (m_state == 0 && m_buildPoints == 0.0f) {
        if (!m_owner->isAllyOf(g_game->getViewedPlayer()))
            return;
        if (!g_game->getViewedPlayer()->isAllyOf(m_owner))
            return;
    }
    layHiddenTerrain();
    RGE_Static_Object::draw(area, x, y, colorTable);
}

// 0x8bc440
// Same 1.000 with the entry's master widened to an int when
// read (the executable's cwde before the refunds; the calls take it as a
// short again, the same value).
// Each entry's costs given back to its owner, one unit at a time, and the
// population it held (attribute 0x50) taken back; the queued unit's notice
// withdrawn (0x7d), then the queue, its actions and its count emptied.
void TRIBE_Building_Object::cancelTrainingQueue()
{
    for (int i = 0; i < m_queueEntryCount; i++) {
        int master = m_trainingQueue[i].m_master;
        int count = m_trainingQueue[i].m_count;
        for (int j = 0; j < count; j++)
            static_cast<WorldPlayer *>(m_owner)->refundMasterCost(master, 1);
        m_owner->setAttribute(0x50, -static_cast<WorldPlayer *>(m_owner)->getMasterPopulation(master) * (float)count,
                              0);
    }
    if (m_queueWaitReason != -1) {
        g_game->notify(0x7d, m_owner->m_index, m_queueWaitReason, 0, 0);
        m_queueWaitReason = -1;
    }
    m_queueEntryCount = 0;
    m_queueActions->removeAll();
    m_unqueuedCount++;
    m_queueCount = 0;
}

// 0x8bc540
// A wall or gate (+0x285) marks what a player sees by its size, with the
// last argument 1 for an even size, 0 under g_noEvenWallSight; a house of a
// person's (master 0x54) then tells each computer player allied with its
// owner of its place (the player's +0x40 list), unless the scenario's rules
// say not to (their 1). Any other building marks it by its size.
// 0.961 (0.92 before the rules' flags became HashMap::tryGet): the calls,
// their arguments and the tests follow the executable's; the frame's slots
// of the rules and the flag differ, and the players' index is scaled once
// here (as in onRelationChanged).
int TRIBE_Building_Object::exploreTerrain(WorldPlayerBase *player, unsigned char bySize, int radius, int unk)
{
    if (!m_isBuilt)
        return RGE_Static_Object::exploreTerrain(player, 1, radius, unk);
    int last = ((int)(m_master->m_radiusY + m_master->m_radiusX) & 1) ? unk : 1;
    last = g_noEvenWallSight ? 0 : last;
    ref_ptr<DlcCampaignScenario> rules = m_owner->m_world->getScenarioRules();
    bool tell = true;
    bool value = true;
    if (rules.pointer != NULL) {
        tell = rules.pointer->m_campaign->m_group->m_flags.tryGet(static_cast<DlcCampaignGroupFlag>(1), &value);
        tell = value & tell;
    }
    if (m_master->m_id == 0x54 && m_owner != NULL && !m_owner->isComputer() && tell) {
        for (int i = 0; i < m_owner->m_world->m_players.end() - m_owner->m_world->m_players.begin(); i++) {
            WorldPlayer *other = m_owner->m_world->m_players[i].get();
            if (other != NULL && other->m_index != m_owner->m_index && other->isComputer()
                && m_owner->isAllyOf(m_owner->m_world->m_players[i].get()))
                m_owner->m_world->m_players[i].get()->m_exploredTiles.add((int)m_x, (int)m_y);
        }
    }
    return RGE_Static_Object::exploreTerrain(player, bySize, radius, last);
}

// 0x8bc710
// Exact with the minimum as `count <= most ? count : most`
// (0.889 as `count > most ? most : count`).
int TRIBE_Building_Object::getExtraArrowCount()
{
    int count = (int)m_projectileCount;
    int most = static_cast<TRIBE_Master_Combat_Object *>(m_master)->m_maxTotalProjectiles;
    int arrows = count <= most ? count : most;
    return arrows > 0 ? arrows - 1 : arrows;
}

// Who asks (0xde223c): the gate, and its two annexes at its ends.
static int s_gateIds[3];

// 0x8bc730
// What is in a gate's way, on the line between its two end annexes: up to
// `capacity` numbers, leaving out classes 0x1b, 3, 0x27 and 0x34 and, unless a
// player's other than Gaia's, what doesn't move. `allies`: those of
// them of the gate's player's allies. A speed that is not a number counts
// as moving, as the executable's test has it (0.981).
void TRIBE_Building_Object::findGateBlockers(int *found, int *count, int capacity, int *allies)
{
    s_gateIds[0] = m_id;
    if (m_annexes[0] != NULL)
        s_gateIds[1] = m_annexes[0]->m_id;
    else
        s_gateIds[1] = -1;
    if (m_annexes[1] != NULL)
        s_gateIds[2] = m_annexes[1]->m_id;
    else
        s_gateIds[2] = -1;
    g_obstructionManager->setIgnoredObjects(1, s_gateIds, 3);
    g_obstructionManager->setGrowBounds(1, 0.4f);
    int obstructionCount;
    ObstructionRecord *obstructions[10];
    g_obstructionManager->findObstructions(m_annexes[0]->m_x, m_annexes[0]->m_y, m_annexes[1]->m_x, m_annexes[1]->m_y, 0x10,
                                   &obstructionCount, obstructions, 10, -2, 0, 0);
    *count = 0;
    *allies = 0;
    for (int i = 0; i < obstructionCount && *count < capacity; i++) {
        RGE_Static_Object *object = obstructions[i]->m_object;
        if (object != NULL && object->m_master->m_objectClass != 0x1b && object->m_master->m_objectClass != 3
            && object->m_master->m_objectClass != 0x27 && object->m_master->m_objectClass != 0x34) {
            if (!(1e-07f > object->getSpeed()) || obstructions[i]->m_object->m_owner->m_index != 0) {
                found[*count] = obstructions[i]->m_object->m_id;
                (*count)++;
                if (m_owner->isAllyOf(obstructions[i]->m_object->m_owner) == true)
                    (*allies)++;
            }
        }
    }
    g_obstructionManager->setGrowBounds(0, 0.0f);
}

// What is in a gate's way, for the gate's turn (0xde21d8).
static int s_gateBlockers[25];

// 0x8c2790
// A gate's turn (class 0x27, one that changes into another master): its two
// end annexes' places kept once (+0x258, +0x264; +0x274 while not yet). A
// closed gate (of some height) not locked (+0x270) opens (its owner's slot
// 81) for allies in its way; an open one with nothing in its way closes
// (slot 80) half a second later (+0x278, by the world's time step), even
// when locked. A closed and locked gate does nothing.
void TRIBE_Building_Object::updateGate()
{
    if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_transformUnit == -1 || m_state != 2)
        return;
    if (m_isFirstUpdate == 1) {
        Vector3 *ends = reinterpret_cast<Vector3 *>(unk_0x258);
        ends[0] = m_annexes[0]->getPositionVector();
        ends[1] = m_annexes[1]->getPositionVector();
        m_isFirstUpdate = 0;
    }
    if (unk_0x258[6] == 1 && m_master->m_radiusZ > 1e-07f)
        return;
    int inTheWay;
    int allies;
    findGateBlockers(s_gateBlockers, &inTheWay, 0x19, &allies);
    float height = m_master->m_radiusZ;
    if (height > 1e-07f && allies > 0 && unk_0x258[6] == 0) {
        m_owner->openGateById(m_id);
        m_gateCloseTimer = 0;
        return;
    }
    if (height < 1e-07f && inTheWay == 0) {
        float &delay = *reinterpret_cast<float *>(&m_gateCloseTimer);
        if (delay > 0.0f) {
            delay -= m_owner->m_world->m_worldTimeDeltaSeconds;
            if (delay < 0.0f) {
                delay = 0.0f;
                m_owner->closeGateById(m_id);
            }
        } else {
            delay = 0.5f;
        }
    }
}

// 0x8bc910
bool TRIBE_Building_Object::tryExitAt(RGE_Master_Static_Object *master, float x, float y, float *outX, float *outY)
{
    if (!master->checkPlacement(m_owner, x, y, NULL, 1, 1, 1, 0, 0, 1, NULL, 0)) {
        *outX = x;
        *outY = y;
        return true;
    }
    return false;
}

// 0x8bc980
bool TRIBE_Building_Object::tryExitNear(RGE_Master_Static_Object *master, float x, float y, float stepX, float stepY,
                                        unsigned int *best, float *outX, float *outY)
{
    float atX = x;
    float atY = y;
    for (int i = 0; i < 4; i++) {
        switch (i) {
        case 1:
            atY -= stepY;
            break;
        case 2:
            atX += stepX;
            break;
        case 3:
            atY += stepY;
            break;
        }
        if (!master->checkPlacement(m_owner, atX, atY, NULL, 1, 1, 1, 0, 0, 1, this, 0)) {
            *outX = atX;
            *outY = atY;
            *best = 0;
            return true;
        }
    }
    int tileX = (int)x;
    int tileY = (int)y;
    RGE_Map *map = m_owner->m_world->m_map;
    if (tileX >= 0 && tileX < map->m_width && tileY >= 0 && tileY < map->m_height) {
        RGE_Tile *tile = &map->m_tileRows[tileY][tileX];
        if (tile != NULL && (int)tile->m_objectCount < (int)*best) {
            *outX = x;
            *outY = y;
            *best = tile->m_objectCount;
            return true;
        }
    }
    return false;
}

// 0x8bcac0
bool TRIBE_Building_Object::tryExitAround(RGE_Master_Static_Object *master, float x, float y, float stepX,
                                          float stepY, float *outX, float *outY)
{
    for (int i = 0; i < 4; i++) {
        switch (i) {
        case 1:
            y -= stepY;
            break;
        case 2:
            x += stepX;
            break;
        case 3:
            y += stepY;
            break;
        }
        if (!master->checkPlacement(m_owner, x, y, NULL, 1, 1, 1, 0, 0, 1, NULL, 0)) {
            *outX = x;
            *outY = y;
            return true;
        }
    }
    return false;
}

// 0x8bcb80
// Slot 138: the combat object's count, less +0x230.
int TRIBE_Building_Object::getCarriedCount()
{
    return TRIBE_Combat_Object::getCarriedCount() - unk_0x230;
}

// 0x8bcb90
// A gate's lock (+0x270).
int TRIBE_Building_Object::isGateLocked()
{
    return unk_0x258[6];
}

// 0x8bcba0
int TRIBE_Building_Object::getAnnexId(int index)
{
    if ((unsigned int)index <= 3 && m_annexes[index] != NULL)
        return m_annexes[index]->m_id;
    return -1;
}

// 0x8bccc0
short TRIBE_Building_Object::getBuiltPercent()
{
    if (m_state == 0) {
        short time = static_cast<TRIBE_Master_Building_Object *>(m_master)->m_trainTime;
        if (time != 0)
            return (short)(m_buildPoints / (float)time * 100.0f);
    }
    return 100;
}

// 0x8bcd10
// 0.905: the calls, their arguments and the tests follow the executable's in
// order; the frame's slots and the layout of the branches differ (the
// corners' places are kept apart as the executable keeps them; the order of
// the bottom side's blocks is the executable's in effect, its jumps are
// not). TODO(decomp): game logic below 0.95; two forms tried.
// 0.906 with `pass` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
bool TRIBE_Building_Object::findExit(RGE_Master_Static_Object *master, float *x, float *y)
{
    int pass = 1;
    float stepX = master->m_radiusX * 2.0f + 0.1f;
    float radiusX = m_master->m_radiusX;
    float radiusY = m_master->m_radiusY;
    float stepY = master->m_radiusY * 2.0f + 0.1f;
    float leftTopX = m_x - (radiusX + stepX);
    float leftTopY = radiusY + stepY + m_y;
    float rightTopX = radiusX + stepX + m_x;
    float rightTopY = radiusY + stepY + m_y;
    float rightBottomX = radiusX + stepX + m_x;
    float rightBottomY = m_y - (radiusY + stepY);
    float leftBottomX = m_x - (radiusX + stepX);
    float leftBottomY = m_y - (radiusY + stepY);
    int wallLeftTop = 0;
    int wallRightTop = 0;
    int wallRightBottom = 0;
    int wallLeftBottom = 0;
    unsigned int count;
    if (m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)leftTopX, (int)(leftTopY - 1.0f), &count, 0) != -1)
        wallLeftTop = m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)(leftTopX + 1.0f), (int)leftTopY, &count, 0) != -1;
    if (m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)(rightTopX - 1.0f), (int)rightTopY, &count, 0) != -1)
        wallRightTop = m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)rightTopX, (int)(rightTopY - 1.0f), &count, 0) != -1;
    if (m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)rightBottomX, (int)(rightBottomY + 1.0f), &count, 0) != -1)
        wallRightBottom =
            m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)(rightBottomX - 1.0f), (int)rightBottomY, &count, 0) != -1;
    if (m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)(leftBottomX + 1.0f), (int)leftBottomY, &count, 0) != -1)
        wallLeftBottom =
            m_owner->m_world->findObjectOfClassAt(-1, 0x1b, (int)leftBottomX, (int)(leftBottomY + 1.0f), &count, 0) != -1;

    float toX = *x;
    float toY = *y;
    if (toX == -1.0f && m_hasGatherPoint && m_gatherPointObject != m_id) {
        toX = m_gatherPointX;
        toY = m_gatherPointY;
    }
    float distanceX = (float)fabs(m_x - toX);
    float distanceY = (float)fabs(m_y - toY);
    float at;
    float end;
    do {
        if (!wallLeftTop) {
            if (toY == -1.0f || pass == 2
                || (m_y < toY && distanceX <= distanceY && (toX == -1.0f || toX < m_x))) {
                end = radiusX * 0.25f + radiusX + leftTopX;
                for (at = leftTopX; at < end; at += stepX) {
                    if (tryExitAround(master, at, leftTopY, stepX, stepY, x, y))
                        return true;
                }
            }
            if (toX == -1.0f || pass == 2
                || (toX < m_x && distanceY < distanceX && (toY == -1.0f || m_y < toY))) {
                end = leftTopY - (radiusY * 0.25f + radiusY);
                for (at = leftTopY; end < at; at -= stepY) {
                    if (tryExitAround(master, leftTopX, at, stepX, stepY, x, y))
                        return true;
                }
            }
            if (!wallRightTop && (toY == -1.0f || pass == 2 || (m_y < toY && distanceX <= distanceY))) {
                end = radiusX * 2.0f + leftTopX + stepX * 2.0f;
                for (at = radiusX * 0.25f + radiusX + leftTopX; at < end; at += stepX) {
                    if (tryExitAround(master, at, leftTopY, stepX, stepY, x, y))
                        return true;
                }
            }
            if (!wallLeftBottom && (toX == -1.0f || pass == 2 || (toX < m_x && distanceY < distanceX))) {
                end = leftTopY - (radiusY * 2.0f + stepY * 2.0f);
                for (at = leftTopY - (radiusY * 0.25f + radiusY); end < at; at -= stepY) {
                    if (tryExitAround(master, leftTopX, at, stepX, stepY, x, y))
                        return true;
                }
            }
        }
        if (!wallRightTop && (toX == -1.0f || pass == 2 || (m_x < toX && distanceY < distanceX))) {
            if (toY == -1.0f || pass == 2 || m_y < toY) {
                end = rightTopY - radiusY;
                for (at = rightTopY; end < at; at -= stepY) {
                    if (tryExitAround(master, rightTopX, at, stepX, stepY, x, y))
                        return true;
                }
            }
            if (!wallRightBottom) {
                end = rightTopY - (radiusY * 2.0f + stepY * 2.0f);
                for (at = rightTopY - radiusY; end < at; at -= stepY) {
                    if (tryExitAround(master, rightTopX, at, stepX, stepY, x, y))
                        return true;
                }
            }
        }
        if (!wallLeftBottom && (toY == -1.0f || pass == 2 || (toY < m_y && distanceX <= distanceY))) {
            if (toX == -1.0f || pass == 2 || toX < m_x) {
                end = leftBottomX + radiusX;
                for (at = leftBottomX; at < end; at += stepX) {
                    if (tryExitAround(master, at, leftBottomY, stepX, stepY, x, y))
                        return true;
                }
            }
            if (!wallRightBottom) {
                end = radiusX * 2.0f + stepX * 2.0f + leftBottomX;
                for (at = leftBottomX + radiusX; at < end; at += stepX) {
                    if (tryExitAround(master, at, leftBottomY, stepX, stepY, x, y))
                        return true;
                }
            }
        }
        if (!wallRightBottom && wallRightTop && wallLeftBottom && pass == 2) {
            end = rightBottomX - radiusX;
            for (at = rightBottomX; end < at; at -= stepX) {
                if (tryExitAround(master, at, rightBottomY, stepX, stepY, x, y))
                    return true;
            }
            end = rightBottomY + radiusY;
            for (at = rightBottomY; at < end; at += stepY) {
                if (tryExitAround(master, rightBottomX, at, stepX, stepY, x, y))
                    return true;
            }
        }
    } while (toX != -1.0f && ++pass < 3);

    // The tiles just around it: the top row, the right side, the bottom row
    // and the left side.
    float aroundLeft = m_x - (radiusX + 0.5f);
    float aroundTop = radiusY + 0.5f + m_y;
    float aroundRightTopY = radiusY + 0.5f + m_y;
    float aroundRight = radiusX + 0.5f + m_x;
    float aroundRightX = radiusX + 0.5f + m_x;
    float aroundBottom = m_y - (radiusY + 0.5f);
    float aroundLeftX = m_x - (radiusX + 0.5f);
    float aroundBottomY = m_y - (radiusY + 0.5f);
    for (at = aroundLeft + 1.0f; at < aroundRight; at += 1.0f) {
        if (tryExitAt(master, at, aroundTop, x, y))
            return true;
    }
    for (at = aroundRightTopY - 1.0f; aroundBottom < at; at -= 1.0f) {
        if (tryExitAt(master, aroundRight, at, x, y))
            return true;
    }
    for (at = aroundRightX - 1.0f; aroundLeftX < at; at -= 1.0f) {
        if (tryExitAt(master, at, aroundBottom, x, y))
            return true;
    }
    for (at = aroundBottomY + 1.0f; at < aroundTop; at += 1.0f) {
        if (tryExitAt(master, aroundLeftX, at, x, y))
            return true;
    }

    // The ones just inside its edge: the first free, else the least
    // crowded.
    unsigned int best = 0xff;
    float left = m_x - (radiusX - 0.5f);
    float right = (radiusX - 0.5f) + m_x;
    float top = (radiusY - 0.5f) + m_y;
    float bottom = m_y - (radiusY - 0.5f);
    for (at = left; at <= right; at += 1.0f) {
        if (tryExitNear(master, at, top, stepX, stepY, &best, x, y) && best == 0)
            return true;
    }
    for (at = top - 1.0f; at >= bottom; at -= 1.0f) {
        if (tryExitNear(master, left, at, stepX, stepY, &best, x, y) && best == 0)
            return true;
    }
    for (at = top - 1.0f; at >= m_y - (radiusY - 0.5f); at -= 1.0f) {
        if (tryExitNear(master, right, at, stepX, stepY, &best, x, y) && best == 0)
            return true;
    }
    for (at = left + 1.0f; at <= (radiusX - 0.5f) + m_x; at += 1.0f) {
        if (tryExitNear(master, at, bottom, stepX, stepY, &best, x, y) && best == 0)
            return true;
    }
    return (int)best < 0xff;
}

// 0x8bcbd0
// What it costs a trader or a transport to go to the building from a point: the
// distance to its edge (0.1 at least) by two, the cost, and the share of the
// map's width past 0.3, over the speed. The caps written `x < k ? k : x` give
// the executable's maxss operand order; one cvtps2pd/cvtss2sd
// choice is left.
float TRIBE_Building_Object::getTravelCost(float x, float y, float workRate, float speed)
{
    float dx = x - m_x;
    float dy = y - m_y;
    if (dx < 0.0f)
        dx = -dx;
    if (dy < 0.0f)
        dy = -dy;
    float outX = dx - m_master->m_radiusX * 2.0f - 1.0f;
    float edgeX = outX < 0.0f ? 0.0f : outX;
    float outY = dy - m_master->m_radiusY * 2.0f - 1.0f;
    float edgeY = outY < 0.0f ? 0.0f : outY;
    float distance = (float)sqrt((double)(edgeY * edgeY + edgeX * edgeX));
    float edge = distance < 0.1f ? 0.1f : distance;
    return edge * 2.0f * workRate * (edge / (float)m_owner->m_world->m_map->m_width + 0.3f) / speed;
}

// 0x8bdda0
unsigned char TRIBE_Building_Object::get_visible(WorldPlayerBase *player)
{
    char visible = player->m_visibleMap->get_visible((int)m_x, (int)m_y);
    if (visible != 0xf && m_master->m_masterType >= 50 && m_multiUnifiedPoints != 0
        && ((player->m_visibleBits & m_visibility) != 0 || (player->m_exploredBits & m_visibility) != 0))
        visible = 0xf;
    return visible;
}

// 0x8bde70
// Whether it has something to do: an action of its own or of its training.
bool TRIBE_Building_Object::hasAction()
{
    return m_actions->hasActions() || m_queueActions->hasActions();
}

// 0x8bde00
void TRIBE_Building_Object::giveHeldAttributes()
{
    for (int i = 0; i < 3; i++) {
        if (m_master->m_attributeFlag[i] >= 4 && m_master->m_attributeTypeHeld[i] >= 0)
            m_owner->setAttribute(m_master->m_attributeTypeHeld[i], m_master->m_attributeAmountHeld[i], 0);
    }
}

// 0x8bdea0
// Hit points added in proportion to the master's build time (+0x19e), at
// most up to its hit points, its owner paying the share of half the
// master's cost (2 when that cannot be paid); then the combat object's.
unsigned char TRIBE_Building_Object::addHitPoints(float amount)
{
    RGE_Master_Static_Object *master = m_master;
    int hitPoints = master->m_hitPoints;
    float added = (float)hitPoints * amount / (float)static_cast<TRIBE_Master_Combat_Object *>(master)->m_trainTime;
    if (m_hitPoints + added > (float)hitPoints)
        added = (float)hitPoints - m_hitPoints;
    if (!static_cast<WorldPlayer *>(m_owner)->payMasterCost(master->m_id, added / (float)(hitPoints * 2), 0))
        return 2;
    return TRIBE_Combat_Object::addHitPoints(added);
}

// 0x8bdf40
// Walls and gates (classes 0x33 and 0x36) as any combat object. An annex
// repaired from its head (unk set) passes the repair to its head; any
// other building repairs its annexes too (unk 0), then pays the share of
// half its master's cost for the hit points it lacks at most (2 when that
// cannot be paid), and is repaired as a combat object with unk 1.
unsigned char TRIBE_Building_Object::repair(float amount, WorldPlayer *payer, int unk)
{
    short objectClass = m_master->m_objectClass;
    if (objectClass != 0x33 && objectClass != 0x36) {
        short master = m_master->m_id;
        if (unk != 0 && m_headBuilding != NULL)
            return m_headBuilding->repair(amount, payer, 1);
        float paid = amount;
        for (int i = 0; i < 4; i++) {
            if (m_annexes[i] != NULL)
                m_annexes[i]->repair(amount, payer, 0);
        }
        int hitPoints = m_master->m_hitPoints;
        if (m_hitPoints + amount > (float)hitPoints)
            paid = (float)hitPoints - m_hitPoints;
        if (!payer->payMasterCost(master, paid / (float)(hitPoints * 2), 1))
            return 2;
        return TRIBE_Combat_Object::repair(paid, payer, 1);
    }
    return TRIBE_Combat_Object::repair(amount, payer, unk);
}

// 0x8be070
// A gate (class 0x27 with a form to turn into) not shut (+0x270 not 1) lets
// its owner's allies through.
int TRIBE_Building_Object::passableFor(WorldPlayerIndexIncludingGaia player)
{
    if (m_master->m_objectClass == 0x27 && static_cast<TRIBE_Master_Building_Object *>(m_master)->m_transformUnit != -1
        && unk_0x258[6] != 1 && m_owner->isAlly(player)
        && m_owner->m_world->m_players[player.m_value].get()->isAllyOf(m_owner))
        return 1;
    return 0;
}

// 0x8be0e0
// Attribute 17 of a building is the frame its sprite shows.
void TRIBE_Building_Object::modifyAttribute(float amount, unsigned char attribute)
{
    if (attribute != 17) {
        TRIBE_Combat_Object::modifyAttribute(amount, attribute);
        return;
    }
    m_frame = (unsigned char)amount;
}

// 0x8be110
// The combat object's, as it is (the executable jumps to it).
void TRIBE_Building_Object::new_sprite(RGE_Sprite *sprite)
{
    TRIBE_Combat_Object::new_sprite(sprite);
}

// 0x8be120
// A foundation not yet begun (state 0, no time spent) is drawn only for the
// player viewing when each is the other's ally.
void TRIBE_Building_Object::normal_draw(TDrawArea *area, short x, short y)
{
    if (m_state != 0 || m_buildPoints != 0.0f
        || (m_owner->isAllyOf(g_game->getViewedPlayer()) && g_game->getViewedPlayer()->isAllyOf(m_owner)))
        RGE_Static_Object::normal_draw(area, x, y);
}

// 0x8be190
// The combat object's part first. Once its owner is no longer allied with a
// player, it lets out each unit of that player it carries. Allied again, a
// house of the game's (master 0x54) of a person's tells a computer player
// of its place (the player's +0x40 list), unless the scenario's rules say
// not to (their 1).
// TODO(decomp): the player is compared with the building's own number (+0x8),
// not its owner's.
// 0.951 (0.869 before the rules' flags became HashMap::tryGet): the calls,
// their arguments, the tests and the stores follow the executable's; the
// frame's slots (the two bools sit apart here) and the order of the carried
// count's two blocks differ (two forms tried).
void TRIBE_Building_Object::onRelationChanged(int player, unsigned char relation)
{
    TRIBE_Combat_Object::onRelationChanged(player, relation);
    ref_ptr<DlcCampaignScenario> rules = m_owner->m_world->getScenarioRules();
    bool tell = true;
    bool value = true;
    if (rules.pointer != NULL) {
        tell = rules.pointer->m_campaign->m_group->m_flags.tryGet(static_cast<DlcCampaignGroupFlag>(1), &value);
        tell = value & tell;
    }
    if (relation != 0) {
        int i = m_carried != NULL ? m_carried->m_count : 0;
        while (--i >= 0) {
            RGE_Static_Object *object = m_carried->m_objects[i];
            if (object->m_owner->m_index == player) {
                ejectObject(object, -1.0f, -1.0f);
                if (object->m_carrier != NULL) {
                    object->leaveCarrier();
                    object->flagForDeletion();
                }
            }
        }
    } else if (m_master != NULL && m_master->m_id == 0x54 && m_owner != NULL && !m_owner->isComputer()
               && player != m_id && m_owner->m_world->m_players[player].get() != NULL
               && m_owner->m_world->m_players[player].get()->isComputer() && tell) {
        m_owner->m_world->m_players[player].get()->m_exploredTiles.add((int)m_x, (int)m_y);
    }
}

// 0x8be320
// The sound of letting a unit out (the world's sound 407), where it is heard.
void TRIBE_Building_Object::playEjectSound()
{
    int pan;
    int volume;
    if (getSoundPlace(&pan, &volume)) {
        RGE_Sound *sound = static_cast<RGE_Sound *>(m_owner->m_world->m_sounds[407].pointer);
        if (sound != NULL)
            sound->play(2, pan, volume, -1, -1);
    }
}

// 0x8be380
// -1 and 0 first; a unit being made (action 0x66) gives its master and
// percent, else the queue's first master (0 percent).
int TRIBE_Building_Object::getTrainingProgress(short *unit, short *percent)
{
    *unit = -1;
    *percent = 0;
    RGE_Action *action = m_queueActions->getAction();
    if (action != NULL && action->m_actionType == 0x66) {
        ((TRIBE_Action_Make_Obj *)action)->getProgress(unit, percent, 0, 0);
        return 1;
    }
    if (m_queueEntryCount > 0) {
        *unit = m_trainingQueue->m_master;
        *percent = 0;
        return 1;
    }
    return 0;
}

// 0x8be400
// The building taken out of the world (as it dies): its action lists
// emptied, its training queue given up and freed, out of the world's
// +0x2ac list, a farm's terrain made again (as the destructor does), the
// hidden terrain and the counters reset, the snow sprite taken off; then
// the action object's part.
// 0.993 with the farm's terrain in a one-element byte array
// (lever s: the executable keeps it in its frame's top byte and pushes it
// from there); the rest is one store's place.
void TRIBE_Building_Object::destroy()
{
    if (m_extraActions != NULL)
        m_extraActions->removeAll();
    if (m_researchActions != NULL)
        m_researchActions->removeAll();
    cancelTrainingQueue();
    if (m_queueActions != NULL)
        m_queueActions->removeAll();
    if (m_trainingQueue != NULL) {
        free(m_trainingQueue);
        m_trainingQueue = NULL;
        unk_0x218 = 0;
        m_queueCount = 0;
        unk_0x224 = 0;
        m_queueEnabled = 1;
        m_queueWaitReason = -1;
    }
    if (unk_0x24c != NULL) {
        World *world = static_cast<World *>(m_owner->m_world);
        if (world->m_wonders != NULL && world->m_wonders->findById(m_id) == this)
            static_cast<World *>(m_owner->m_world)->m_wonders->removeNode(this, NULL);
        unk_0x24c = NULL;
    }
    unsigned char terrainId = m_owner->m_world->m_map->terrainAt((int)m_x, (int)m_y);
    Terrain *terrain = g_terrains[terrainId].pointer;
    short masterId = m_master->m_id;
    if ((masterId == 0x165 || masterId == 0x4a4) && m_owner->m_world->m_gameState == 0) {
        unsigned char farmTerrain[1] = {(unsigned char)(terrain->isRiceFarm() ? 0x36 : 0x1b)};
        setTerrain(farmTerrain[0]);
    } else if ((masterId == 0x32 || masterId == 0x4a3) && m_owner->m_world->m_gameState == 0) {
        if (terrain->isLandFarm() && terrainId != 8)
            setTerrain(0x1b);
        if (terrain->isRiceFarm() && terrainId != 0x40)
            setTerrain(0x36);
    }
    unk_0x258[0] = 0;
    unk_0x258[1] = 0;
    unk_0x258[2] = 0;
    unk_0x258[3] = 0;
    unk_0x258[4] = 0;
    unk_0x258[5] = 0;
    unk_0x258[6] = 0;
    m_isFirstUpdate = 1;
    m_gateCloseTimer = 0;
    m_hiddenTerrain = 0xff;
    if (m_snowState == 1) {
        m_spriteList->removeSprite(static_cast<TRIBE_Master_Building_Object *>(m_master)->m_snowGraphic);
        m_snowState = 0;
    }
    RGE_Action_Object::destroy();
}

// 0x8be610
// 0.969 with the file's successes written
// `Result("", 0)` as the executable's are (docs/levers.md).
// The number looked up held in a one-element array (lever
// ag).
// 0.945 after two attempts: the calls, tests and stores match in order;
// the rest is the frame and where the compiler puts the failed results'
// counted-pointer releases.
Result TRIBE_Building_Object::rehook()
{
    RESULT_CHECK(RGE_Action_Object::rehook());
    if (m_linkedObjectIds.get() != NULL) {
        int id[1] = {m_linkedObjectIds->m_headId};
        if (id[0] != -1) {
            m_headBuilding = getBuilding(id[0]);
            if (m_headBuilding == NULL)
                return Result(0, "", 0, "Failed to resolve building object linked owner, id: %d", id[0]);
            if (m_master->m_objectClass != 0x27)
                m_owner->m_buildingTiles->removeBuilding(this);
        }
        for (int i = 0; i < 4; i++) {
            id[0] = m_linkedObjectIds->m_annexIds[i];
            if (id[0] != -1) {
                m_annexes[i] = getBuilding(id[0]);
                if (m_annexes[i] == NULL)
                    return Result(0, "", 0, "Failed to resolve linked building object child, id: %d", id[0]);
            }
        }
        m_linkedObjectIds.reset();
    }
    RESULT_CHECK(m_extraActions->rehook());
    RESULT_CHECK(m_researchActions->rehook());
    RESULT_CHECK(m_queueActions->rehook());
    return Result("", 0);
}

// 0x8bea00
// 0.94: the calls, stores and tests match in order; the executable counts
// the search down with sub/jns (two attempts; layout only). Lever
// ll: 0.950, the count test with `count` first.
// Units of a master taken off the queue of training: the last entry of
// that master, at most its count; their costs given back one at a time,
// the population they held released, and an entry left empty dropped
// (the first one also withdraws its notice, 0x7d, and stops its action).
void TRIBE_Building_Object::removeFromQueue(short master, short count)
{
    if (m_queueEntryCount == 0)
        return;
    int entry = m_queueEntryCount - 1;
    if (entry < 0)
        return;
    while (m_trainingQueue[entry].m_master != master) {
        entry--;
        if (entry < 0)
            return;
    }
    if (count > m_trainingQueue[entry].m_count)
        count = m_trainingQueue[entry].m_count;
    int n = count;
    for (int i = n; i > 0; i--)
        static_cast<WorldPlayer *>(m_owner)->refundMasterCost(master, 1);
    m_owner->setAttribute(0x50, -static_cast<WorldPlayer *>(m_owner)->getMasterPopulation(master) * (float)n, 0);
    m_trainingQueue[entry].m_count -= count;
    m_queueCount -= count;
    m_unqueuedCount++;
    if (m_trainingQueue[entry].m_count <= 0) {
        m_queueEntryCount--;
        for (short i = (short)entry; i < m_queueEntryCount; i++) {
            m_trainingQueue[i].m_master = m_trainingQueue[i + 1].m_master;
            m_trainingQueue[i].m_count = m_trainingQueue[i + 1].m_count;
        }
        if (entry == 0) {
            if (m_queueWaitReason != -1) {
                g_game->notify(0x7d, m_owner->m_index, m_queueWaitReason, 0, 0);
                m_queueWaitReason = -1;
            }
            m_queueActions->removeAll();
        }
    }
}

// 0x8beb80
void TRIBE_Building_Object::removeQueuedUnit(int index)
{
    if (m_queueEntryCount == 0)
        return;
    int entry = 0;
    int position = 0;
    int n = 0;
    while (index != position) {
        n++;
        if (n >= m_trainingQueue[entry].m_count) {
            entry++;
            if (entry >= m_queueEntryCount)
                return;
            n = 0;
        }
        position++;
    }
    short master = m_trainingQueue[entry].m_master;
    ((WorldPlayer *)m_owner)->refundMasterCost(master, 1);
    m_owner->setAttribute(80, -((WorldPlayer *)m_owner)->getMasterPopulation(master), 0);
    m_trainingQueue[entry].m_count--;
    m_queueCount--;
    m_unqueuedCount++;
    if (m_trainingQueue[entry].m_count <= 0) {
        m_queueEntryCount--;
        for (short i = (short)entry; i < m_queueEntryCount; i++) {
            m_trainingQueue[i].m_master = m_trainingQueue[i + 1].m_master;
            m_trainingQueue[i].m_count = m_trainingQueue[i + 1].m_count;
        }
    }
    if (index == 0) {
        if (m_queueWaitReason != -1) {
            g_game->notify(0x7d, m_owner->m_index, m_queueWaitReason, 0, 0);
            m_queueWaitReason = -1;
        }
        m_queueActions->removeAll();
    }
}

// 0x8becf0
// An object let out (the combat object's): the counts slot 59 raised
// lowered again.
void TRIBE_Building_Object::removeCarriedObject(RGE_Static_Object *object)
{
    TRIBE_Combat_Object::removeCarriedObject(object);
    if (object->m_master->m_objectClass == 4)
        m_garrisonedVillagerCount--;
    if (object->m_master->m_masterType == 'F' && static_cast<TRIBE_Combat_Object *>(object)->m_raiderBuildCountdown != 0)
        unk_0x230--;
    if (object->m_master->m_objectClass == 0x2a && m_owner->m_culture != 0) {
        m_relicCount--;
        m_owner->m_attributes[7] -= 1.0f;
    }
}

// 0x8bed60
bool TRIBE_Building_Object::startResearch(int tech, int unk)
{
    TRIBE_Action_Make_Tech *action = new TRIBE_Action_Make_Tech(this, (short)tech, unk);
    if (action == NULL)
        return false;
    m_researchActions->removeAll();
    m_researchActions->addAction(action);
    return true;
}

// 0x8bee10
// Turned: a house (master 0x46) takes its sprite's next frame, the first again
// past the last. Then the moving object's.
// A behaviour fix: the frame wraps at the sprite's frame count
// (+0x66), not its angle count (+0x68). Exact with the
// wrap written `frame >= count ? 0 : frame` (0.897 with the other sense).
void TRIBE_Building_Object::turnByFacets(int steps)
{
    if (m_master->m_id == 0x46 && m_sprite != NULL) {
        short frame = m_spriteList->getFrame(m_sprite) + 1;
        m_spriteList->setSpriteFrame(m_sprite, (unsigned short)(frame >= m_sprite->m_frameCount ? 0 : frame));
    }
    RGE_Moving_Object::turnByFacets(steps);
}

// 0x8bee70
// Its part of a saved game, after the TRIBE combat object's: whether it is
// a wall, the time to make it, its unique number, the culture, its
// numbers and its gather point, the building it is an annex of and its
// four annexes (by number, -1 for none), the first two action lists, the
// queue of training (each entry's master and count), the third list, then
// +0x258's first three words (written twice) and the hidden terrain's
// words.
Result TRIBE_Building_Object::save(Stream *stream)
{
    RESULT_CHECK(TRIBE_Combat_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_isBuilt, 1));
    RESULT_CHECK(stream->Write(&m_buildPoints, 4));
    RESULT_CHECK(stream->Write(&m_uniqueBuildId, 4));
    RESULT_CHECK(stream->Write(&m_culture, 1));
    RESULT_CHECK(stream->Write(&m_isBurning, 1));
    RESULT_CHECK(stream->Write(&m_lastBurnTime, 4));
    RESULT_CHECK(stream->Write(&m_lastGarrisonTime, 4));
    RESULT_CHECK(stream->Write(&m_relicCount, 4));
    RESULT_CHECK(stream->Write(&m_specificRelicCount, 4));
    RESULT_CHECK(stream->Write(&m_hasGatherPoint, 4));
    RESULT_CHECK(stream->Write(&m_gatherPointX, 4));
    RESULT_CHECK(stream->Write(&m_gatherPointY, 4));
    RESULT_CHECK(stream->Write(&m_gatherPointZ, 4));
    RESULT_CHECK(stream->Write(&m_gatherPointObject, 4));
    RESULT_CHECK(stream->Write(&m_gatherPointMaster, 2));
    RESULT_CHECK(stream->Write(&m_isNotSolid, 1));
    int id;
    if (m_headBuilding == NULL)
        id = -1;
    else
        id = m_headBuilding->m_id;
    RESULT_CHECK(stream->Write(&id, 4));
    for (int i = 0; i < 4; i++) {
        if (m_annexes[i] == NULL)
            id = -1;
        else
            id = m_annexes[i]->m_id;
        RESULT_CHECK(stream->Write(&id, 4));
    }
    RESULT_CHECK(stream->Write(&m_actionCount, 1));
    RESULT_CHECK(m_extraActions->save(stream));
    RESULT_CHECK(m_researchActions->save(stream));
    RESULT_CHECK(stream->Write(&m_queueCapacity, 2));
    for (short i = 0; i < m_queueCapacity; i++) {
        RESULT_CHECK(stream->Write(&m_trainingQueue[i].m_master, 2));
        RESULT_CHECK(stream->Write(&m_trainingQueue[i].m_count, 2));
    }
    RESULT_CHECK(stream->Write(&m_queueEntryCount, 2));
    RESULT_CHECK(stream->Write(&m_queueCount, 2));
    RESULT_CHECK(stream->Write(&m_queueEnabled, 1));
    RESULT_CHECK(m_queueActions->save(stream));
    RESULT_CHECK(stream->Write(unk_0x258, 0xc));
    RESULT_CHECK(stream->Write(unk_0x258, 0xc));
    RESULT_CHECK(stream->Write(&unk_0x258[6], 4));
    RESULT_CHECK(stream->Write(&m_isFirstUpdate, 4));
    RESULT_CHECK(stream->Write(&m_gateCloseTimer, 4));
    RESULT_CHECK(stream->Write(&m_hiddenTerrain, 1));
    RESULT_CHECK(stream->Write(&m_isVisibilityFollowed, 1));
    RESULT_CHECK(stream->Write(&m_snowState, 1));
    return Result("", 0);
}

// 0x8bf9d0
// A gate locked or opened (+0x270); locked, the world's time kept.
void TRIBE_Building_Object::setGateLocked(int locked)
{
    unk_0x258[6] = locked;
    if (locked == 1)
        m_lastMoveTime = g_game->world->m_worldTime;
}

// 0x8bfa00
void TRIBE_Building_Object::setFrameUnlessWall()
{
    if (m_master->m_objectClass != 0x1b)
        setFrameFromFacing();
}

// 0x8bfa10
// Taken as a target: the animated object's, then out of its owner's
// buildings whose visibility is followed when in them (0x8c0250).
void TRIBE_Building_Object::addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk)
{
    RGE_Animated_Object::addTargetingObject(object, actionType, unk);
    if (m_isVisibilityFollowed != 0)
        setVisibilityFollowed(0);
}

// 0x8bfa40
// The building's state changes (its annexes' first). Finished (0 to 2):
// its count, its finished sprite, a stacked building's own object, the
// snow (on a snowy terrain, between a random number kept and given back,
// so that the pick changes nothing), the farm's terrain, its technology,
// its sound and the game told, its AI told, and the owner's attributes of
// its kind (the castles' and wonders' too) and of what it cost. Destroyed
// (2 to 3): those taken back. Then the combat object's change; a building
// that disappears when built goes (slot 29).
void TRIBE_Building_Object::set_object_state(int newState)
{
    unsigned char state = (unsigned char)newState;
    bool finished = false;
    bool destroyed = false;
    for (int i = 0; i < 4; i++) {
        if (m_annexes[i] != NULL)
            m_annexes[i]->set_object_state(newState);
    }
    if (m_state == 0 && state >= 2) {
        m_owner->changeFinishedObjectCount(m_master->m_id, 1);
        WorldPlayer *owner = static_cast<WorldPlayer *>(m_owner);
        if (owner->m_cpNomadTcBuildLock != 0 && m_master->m_id == 0x6d)
            owner->m_cpNomadTcBuildLock = 0;
    }
    if (m_state == 0 && state != 0)
        makeSolid();
    if (state == 0 && static_cast<TRIBE_Master_Building_Object *>(m_master)->m_adjacentMode)
        updateWallFrame(1);
    if (m_state == 0 && state == 2) {
        finished = true;
        m_buildPoints = (float)static_cast<TRIBE_Master_Building_Object *>(m_master)->m_trainTime;
        giveHeldAttributes();
        if (!m_isBuilt) {
            m_isBuilt = 1;
            unexploreTerrain(m_owner, 1, -1, 0);
            exploreTerrain(m_owner, 0, -1, 0);
        }
        new_sprite(m_master->m_standingSprite);
        TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        if (!master->m_adjacentMode && master->m_objectClass != 0x33 && master->m_objectClass != 0x36)
            m_frame = (unsigned char)master->m_graphicsAngle;
        m_spriteList->setSpriteFrame(m_sprite, (unsigned char)unk_0x254);
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_adjacentMode)
            updateWallFrame(1);
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_stackUnitId > -1) {
            g_obstructionManager->removeObject(this);
            if (m_tile != NULL && m_headBuilding == NULL)
                m_owner->m_world->m_map->clearTileFlags(
                    (int)(m_x - m_master->m_radiusX), (int)(m_y - m_master->m_radiusY),
                    (int)(m_x + m_master->m_radiusX - 0.01f), (int)(m_y + m_master->m_radiusY - 0.01f));
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
            float lost = (float)master->m_hitPoints - m_hitPoints;
            RGE_Static_Object *stack = m_owner->createObject(master->m_stackUnitId, m_x, m_y, m_z, 1);
            if (stack != NULL)
                stack->m_hitPoints = stack->m_hitPoints - lost;
            m_isObstructionRemoved = 1;
        }
        int seed = debug_rand(__FILE__, 962);
        g_syncLogger->FUN_0076dca0(0, "pick snow", __FILE__, 963);
        if (!m_snowState) {
            int x = (int)m_x;
            if (x >= 0) {
                int y = (int)m_y;
                if (y >= 0) {
                    unsigned char terrain = m_owner->m_world->m_map->m_tileRows[y][x].m_terrain;
                    if (terrain == 0x20 || terrain == 0x21 || terrain == 0x22 || terrain == 0x24) {
                        m_spriteList->addSprite(static_cast<TRIBE_Master_Building_Object *>(m_master)->m_snowGraphic,
                                                0x4b, 0, 0, 0);
                        m_snowState = 1;
                    }
                }
            }
        }
        g_syncLogger->FUN_0076dca0(1, "pick snow", __FILE__, 978);
        debug_srand(__FILE__, 979, seed);
        master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        if (master->m_foundationTerrainId > -1) {
            setTerrain((unsigned char)master->m_foundationTerrainId);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_researchId > -1)
            static_cast<WorldPlayer *>(m_owner)->m_techTree->research(master->m_researchId);
        if (!g_isGeneratingMap) {
            if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_constructionSound != NULL
                && m_owner->isViewedPlayer())
                static_cast<TRIBE_Master_Building_Object *>(m_master)->m_constructionSound->play(1, 0, 0, -1, -1);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
            short id = master->m_id;
            if (id != 0x165 && id != 0x4a4 && id != 0x32 && id != 0x4a3 && master->m_objectClass != 0x33
                && m_headBuilding == NULL && master->m_stackUnitId == -1)
                g_game->notify(0x69, m_owner->m_index, id, m_id, 0);
        }
        static_cast<WorldPlayer *>(m_owner)->buildingFinished(this, m_uniqueBuildId);
        master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        int cost = 0;
        if (master->m_resourceCosts[0].type >= 0 && (char)master->m_resourceCosts[0].paid == 1)
            cost = master->m_resourceCosts[0].amount;
        if (master->m_resourceCosts[1].type >= 0 && (char)master->m_resourceCosts[1].paid == 1)
            cost += master->m_resourceCosts[1].amount;
        if (master->m_resourceCosts[2].type >= 0 && (char)master->m_resourceCosts[2].paid == 1)
            cost += master->m_resourceCosts[2].amount;
        if (master->m_id == 0x52) {
            static_cast<WorldPlayer *>(m_owner)->m_history->addEvent(6, (float)m_owner->m_index, 0.0f, 0);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_id == 0x114) {
            static_cast<WorldPlayer *>(m_owner)->m_history->addEvent(4, (float)m_owner->m_index, 0.0f, 0);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_id == 0x68) {
            m_owner->setAttribute(0x34, 1.0f, 0);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_id == 0x114) {
            m_owner->setAttribute(0x2a, 1.0f, 0);
            m_owner->setAttribute(0xae, 1.0f, 0);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_id == 0x52) {
            m_owner->setAttribute(0x86, 1.0f, 0);
            m_owner->setAttribute(0xad, 1.0f, 0);
            master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        }
        if (master->m_id == 0x52 || master->m_id == 0x114) {
            m_owner->setAttribute(0xb8, (float)cost, 0);
        } else if (m_headBuilding == NULL && master->m_stackUnitId == -1) {
            m_owner->setAttribute(0x62, (float)cost, 0);
            m_owner->setAttribute(0xa5, (float)cost, 0);
        }
    } else if (state == 3 && m_state == 2) {
        destroyed = true;
        takeBackFinishedAttributes();
        m_owner->m_buildingTiles->removeBuilding(this);
        unk_0x288 = 0;
        if (m_tile != NULL && m_headBuilding == NULL)
            m_owner->m_world->m_map->clearTileFlags(
                (int)(m_x - m_master->m_radiusX), (int)(m_y - m_master->m_radiusY),
                (int)(m_x + m_master->m_radiusX - 0.01f), (int)(m_y + m_master->m_radiusY - 0.01f));
        if (m_master->m_id == 0x68) {
            m_owner->setAttribute(0x34, -1.0f, 0);
            if (m_owner->m_attributes[0x34] < 0.0f)
                m_owner->setAttributeValue(0x34, 0.0f);
        }
        if (m_master->m_id == 0x114) {
            m_owner->setAttribute(0x2a, -1.0f, 0);
            if (m_owner->m_attributes[0x2a] < 0.0f)
                m_owner->setAttributeValue(0x2a, 0.0f);
        }
        if (m_master->m_id == 0x52) {
            m_owner->setAttribute(0x86, -1.0f, 0);
            if (m_owner->m_attributes[0x86] < 0.0f)
                m_owner->setAttributeValue(0x86, 0.0f);
        }
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_foundationTerrainId == 0x1c)
            setTerrain(1);
        if (m_snowState == 1) {
            m_spriteList->removeSprite(static_cast<TRIBE_Master_Building_Object *>(m_master)->m_snowGraphic);
            m_snowState = 0;
        }
    }
    TRIBE_Combat_Object::set_object_state(newState);
    if (destroyed && m_owner->m_objects->findObject(m_master->m_id, -1.0f, -1.0f, 1, 2, NULL) == NULL
        && static_cast<TRIBE_Master_Building_Object *>(m_master)->m_researchId > -1)
        static_cast<WorldPlayer *>(m_owner)->m_techTree->resetTechState(
            static_cast<TRIBE_Master_Building_Object *>(m_master)->m_researchId);
    if (finished && static_cast<TRIBE_Master_Building_Object *>(m_master)->m_disappearsWhenBuilt)
        flagForDeletion();
}

// 0x8c0250
void TRIBE_Building_Object::setVisibilityFollowed(char followed)
{
    if (followed == (char)m_isVisibilityFollowed)
        return;
    m_isVisibilityFollowed = followed;
    if (followed) {
        setAlive(1);
        m_owner->m_buildingVisibility->addBuilding(this);
    }
    else {
        setAlive(0);
        m_owner->m_buildingVisibility->removeBuilding(this);
    }
}

// 0x8c02a0
// 0.906 with the terrain laid held in a one-element array (lever s);
// the rest as below.
// The terrain laid under the building's clearance (its tiles clipped to
// the map): at once (each tile's terrain, its +0x21 back to 0xff, and the
// rectangle made again when any changed) or hidden (kept in +0x21). The
// farm's terrain (0x1b; 0x24 while +0x256 is set) goes only on tiles of
// terrains 0, 3, 9, 0xc, 0x20, 0x22 or a farm's; another on tiles not of it
// already. Master 0x6d keeps four tiles of its own (its left two columns'
// third and fourth rows). Same 0.90 after two attempts: the tests, the
// stores and the call are the executable's, in order; it keeps the loop's
// pointer to the tile's terrain byte and swaps two frame slots (layout).
// 0.912 with `keptCount` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
// 0.917 with the farm's terrain choice tested `m_snowState == 0` first
// (ifflip, the same choice).
// 0.923 with `changed` declared just above the walk that uses it
// (declup4, constant-initialised).
void TRIBE_Building_Object::layTerrain(unsigned char terrain, int now)
{
    int keptCount = 0;
    RGE_Map *map = m_owner->m_world->m_map;
    float sizeX = m_master->m_clearanceSize[0];
    float sizeY = m_master->m_clearanceSize[1];
    int left = (int)(m_x - sizeX);
    int top = (int)(m_y - sizeY);
    int right = (int)(m_x + sizeX - 0.001);
    int bottom = (int)(m_y + sizeY - 0.001);
    Clip(&left, &top, &right, &bottom, 0, 0, map->m_width - 1, map->m_height - 1);
    int keptY[4];
    int keptX[4];
    if (m_master->m_id == 0x6d) {
        keptCount = 4;
        keptX[0] = left;
        keptY[0] = top + 2;
        keptX[1] = left;
        keptY[1] = top + 3;
        keptX[2] = left + 1;
        keptY[2] = top + 2;
        keptX[3] = left + 1;
        keptY[3] = top + 3;
    }
    unsigned char laid[1] = {terrain};
    if (terrain == 0x1b)
        laid[0] = m_snowState == 0 ? terrain : 0x24;
    int changed = 0;
    for (int y = top; y <= bottom; y++) {
        RGE_Tile *tile = &map->m_tileRows[y][left];
        for (int x = left; x <= right; x++, tile++) {
            unsigned char current = tile->m_terrain;
            if (terrain == 0x1b) {
                if (current != 0 && current != 0xc && current != 9 && current != 3
                    && !g_terrains[current].pointer->isFarm() && current != 0x20 && current != 0x22)
                    continue;
            } else if (terrain == current) {
                continue;
            }
            int i;
            for (i = 0; i < keptCount; i++) {
                if (x == keptX[i] && y == keptY[i])
                    break;
            }
            if (i < keptCount)
                continue;
            if (now) {
                tile->m_terrain = laid[0];
                tile->unk_0x21 = 0xff;
                changed = 1;
            } else {
                tile->unk_0x21 = laid[0];
            }
        }
    }
    if (changed)
        map->setTerrainRect(NULL, NULL, left, top, right, bottom, terrain, 0, 0);
}

// 0x8c04c0
// The load of save (0x8bee70): the TRIBE combat object's part, its class
// (80), then each member save writes in turn; the numbers of the building
// it is an annex of and of its annexes go to +0x1f8 for the rehook, after a
// number older versions wrote in front of them (from 10.54, until 11.991).
// The three action lists are made (slot 208) and read; its numbers +0x228
// and +0x22c are read and then zeroed. Version 10.64 wrote a list of
// numbers and twelve bytes, passed over; before 10.65 +0x258's words and
// those behind them were not written (+0x278 0), before 10.67 +0x27c
// (0xff), before 11.43 whether its visibility is followed (not), before
// 11.54 +0x256 (0).
// 0.930 (the annexes' loop as a while, lever
// cb): the reads, tests, calls and stores follow the executable's in
// order; it calls Result's constructor for the last result (0x4327c0)
// where this build expands it; the rest is frame slots and registers.
// The first version test in the executable's sense.
Result TRIBE_Building_Object::load(Stream *stream, BaseWorld *world)
{
    RESULT_CHECK(TRIBE_Combat_Object::load(stream, world));
    m_type = 80;
    RESULT_CHECK(stream->Read(&m_isBuilt, 1));
    RESULT_CHECK(stream->Read(&m_buildPoints, 4));
    RESULT_CHECK(stream->Read(&m_uniqueBuildId, 4));
    RESULT_CHECK(stream->Read(&m_culture, 1));
    RESULT_CHECK(stream->Read(&m_isBurning, 1));
    RESULT_CHECK(stream->Read(&m_lastBurnTime, 4));
    RESULT_CHECK(stream->Read(&m_lastGarrisonTime, 4));
    RESULT_CHECK(stream->Read(&m_relicCount, 4));
    RESULT_CHECK(stream->Read(&m_specificRelicCount, 4));
    m_relicCount = 0;
    m_specificRelicCount = 0;
    RESULT_CHECK(stream->Read(&m_hasGatherPoint, 4));
    RESULT_CHECK(stream->Read(&m_gatherPointX, 4));
    RESULT_CHECK(stream->Read(&m_gatherPointY, 4));
    RESULT_CHECK(stream->Read(&m_gatherPointZ, 4));
    RESULT_CHECK(stream->Read(&m_gatherPointObject, 4));
    RESULT_CHECK(stream->Read(&m_gatherPointMaster, 2));
    RESULT_CHECK(stream->Read(&m_isNotSolid, 1));
    int unused;
    if (!(g_readVersion >= 11.991f)) {
        if (g_readVersion >= 11.99f) {
            RESULT_CHECK(stream->Read(&unused, 4));
        } else if (g_readVersion >= 10.54f) {
            RESULT_CHECK(stream->Read(&unused, 4));
        }
    }
    m_linkedObjectIds = std::unique_ptr<BuildingLinkIds>(new BuildingLinkIds());
    RESULT_CHECK(SRead("", 0, "& muptLinkedObjectReferences->mLinkedOwnerId", stream, &m_linkedObjectIds->m_headId));
    int i = 0;
    while (i < 4) {
        RESULT_CHECK(SRead("", 0, "& muptLinkedObjectReferences->mLinkedObjectIds[ i ]", stream,
                           &m_linkedObjectIds->m_annexIds[i]));
        i++;
    }
    m_extraActions = createActionList();
    m_researchActions = createActionList();
    m_queueActions = createActionList();
    RESULT_CHECK(stream->Read(&m_actionCount, 1));
    RESULT_CHECK(m_extraActions->load(stream));
    RESULT_CHECK(m_researchActions->load(stream));
    RESULT_CHECK(stream->Read(&m_queueCapacity, 2));
    if (m_queueCapacity > 0) {
        m_trainingQueue = static_cast<TrainingQueueEntry *>(calloc(m_queueCapacity, 4));
        for (short i = 0; i < m_queueCapacity; i++) {
            RESULT_CHECK(stream->Read(&m_trainingQueue[i].m_master, 2));
            RESULT_CHECK(stream->Read(&m_trainingQueue[i].m_count, 2));
        }
    }
    RESULT_CHECK(stream->Read(&m_queueEntryCount, 2));
    RESULT_CHECK(stream->Read(&m_queueCount, 2));
    RESULT_CHECK(stream->Read(&m_queueEnabled, 1));
    RESULT_CHECK(m_queueActions->load(stream));
    if (m_master->m_id == 0x114 && static_cast<World *>(m_owner->m_world)->m_wonders != NULL)
        unk_0x24c = static_cast<World *>(m_owner->m_world)->m_wonders->addNode(this);
    if (g_readVersion == 10.64f) {
        int count = 0;
        RESULT_CHECK(stream->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            int number;
            RESULT_CHECK(stream->Read(&number, 4));
        }
        int words[3] = {0, 0, 0};
        RESULT_CHECK(stream->Read(words, 0xc));
        RESULT_CHECK(stream->Read(words, 0xc));
    }
    if (g_readVersion >= 10.65f) {
        RESULT_CHECK(stream->Read(unk_0x258, 0xc));
        RESULT_CHECK(stream->Read(unk_0x258, 0xc));
        RESULT_CHECK(stream->Read(&unk_0x258[6], 4));
        RESULT_CHECK(stream->Read(&m_isFirstUpdate, 4));
    }
    if (g_readVersion >= 10.65f) {
        RESULT_CHECK(stream->Read(&m_gateCloseTimer, 4));
    } else {
        m_gateCloseTimer = 0;
    }
    if (g_readVersion >= 10.67f) {
        RESULT_CHECK(stream->Read(&m_hiddenTerrain, 1));
    } else {
        m_hiddenTerrain = 0xff;
    }
    char followed;
    if (g_readVersion >= 11.43f) {
        RESULT_CHECK(stream->Read(&followed, 1));
    } else {
        followed = 0;
    }
    setVisibilityFollowed(followed);
    if (g_readVersion >= 11.54f) {
        RESULT_CHECK(stream->Read(&m_snowState, 1));
    } else {
        m_snowState = 0;
    }
    return Result("", 0);
}

// 0x8c13b0
int TRIBE_Building_Object::init(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x, float y,
                                float z)
{
    if (master->m_id == 0x32) {
        int tileX = (int)x;
        int tileY = (int)y;
        if (tileX >= 0 && tileY >= 0) {
            unsigned char terrain = owner->m_world->m_map->m_tileRows[tileY][tileX].m_terrain;
            if (terrain == 0x20 || terrain == 0x21 || terrain == 0x22 || terrain == 0x24)
                m_snowState = 2;
        }
    }
    m_isBuilt = 0;
    if (master->m_objectClass == 0x33 || master->m_objectClass == 0x36)
        m_isBuilt = 1;
    TRIBE_Combat_Object::init(master, owner, x, y, z);
    m_type = 0x50;
    m_state = 0;
    set_object_state(0);
    m_owner->changeFinishedObjectCount(m_master->m_id, -1);
    TRIBE_Master_Building_Object *buildingMaster = static_cast<TRIBE_Master_Building_Object *>(m_master);
    float buildTime = 0.0f;
    if (buildingMaster->m_objectClass == 0x33 || buildingMaster->m_id == 0x165 || buildingMaster->m_id == 0x4a4 ||
        buildingMaster->m_headUnit != -1) {
        buildTime = (float)buildingMaster->m_trainTime;
    } else if (buildingMaster->m_trainTime > 0) {
        new_sprite(buildingMaster->m_constructionGraphic);
        if (static_cast<TRIBE_Master_Building_Object *>(m_master)->m_adjacentMode)
            updateWallFrame(1);
        if (m_master->m_id == 0x32)
            setTerrain(0x1d);
        else if (m_master->m_id == 0x4a3)
            setTerrain(0x41);
        buildTime = 0.0f;
        if (m_master->m_objectClass != 0x33)
            m_hitPoints = 1.0f;
    }
    m_buildPoints = buildTime;
    buildingMaster = static_cast<TRIBE_Master_Building_Object *>(m_master);
    if (buildingMaster->m_trainTime > 0 && buildingMaster->m_objectClass != 0x33 && buildingMaster->m_objectClass != 0x36) {
        makeNotSolid();
        buildingMaster = static_cast<TRIBE_Master_Building_Object *>(m_master);
    }
    if (!buildingMaster->m_adjacentMode && buildingMaster->m_objectClass != 0x33 && buildingMaster->m_objectClass != 0x36)
        m_frame = (unsigned char)buildingMaster->m_graphicsAngle;
    m_culture = owner->m_culture;
    m_isBurning = 0;
    m_lastBurnTime = 0;
    m_headBuilding = NULL;
    m_annexes[0] = NULL;
    m_annexes[1] = NULL;
    m_annexes[2] = NULL;
    m_annexes[3] = NULL;
    m_lastGarrisonTime = 0;
    static_cast<World *>(m_owner->m_world)
        ->clearUnderObject(WorldPlayerIndexIncludingGaia(m_owner->m_index), m_master->m_id, m_x, m_y, 0);
    m_owner->m_world->m_usePresetObjectId = false;
    for (int i = 0; i < 4; i++) {
        if (master->m_annexUnits[i] != -1) {
            m_annexes[i] = static_cast<TRIBE_Building_Object *>(
                owner->m_masterObjects[master->m_annexUnits[i]]->make_new_obj(
                    owner, x + master->m_annexMisplacementX[i], master->m_annexMisplacementY[i] + y, z));
            if (m_annexes[i] != NULL) {
                m_annexes[i]->m_headBuilding = this;
                if (m_master->m_objectClass != 0x27)
                    m_owner->m_buildingTiles->removeBuilding(m_annexes[i]);
            }
        }
    }
    m_extraActions = createActionList();
    m_researchActions = createActionList();
    m_queueActions = createActionList();
    if (m_master->m_id == 0x114 && static_cast<World *>(m_owner->m_world)->m_wonders != NULL)
        unk_0x24c = static_cast<World *>(m_owner->m_world)->m_wonders->addNode(this);
    unk_0x258[0] = 0;
    unk_0x258[1] = 0;
    unk_0x258[2] = 0;
    unk_0x258[3] = 0;
    unk_0x258[4] = 0;
    unk_0x258[5] = 0;
    unk_0x258[6] = 0;
    m_isFirstUpdate = 1;
    m_gateCloseTimer = 0;
    return 1;
}

// 0x8c1770
// As normal_draw for the shadow.
void TRIBE_Building_Object::shadow_draw(TDrawArea *area, short x, short y, unsigned char skipLayer)
{
    if (m_state != 0 || m_buildPoints != 0.0f
        || (m_owner->isAllyOf(g_game->getViewedPlayer()) && g_game->getViewedPlayer()->isAllyOf(m_owner)))
        RGE_Static_Object::shadow_draw(area, x, y, skipLayer);
}

// 0x8c17e0
// The master's number is read before the copy is let go of; +0x134 takes
// the world's time.
void TRIBE_Building_Object::makeSolid()
{
    if (m_hasOwnMaster && m_isNotSolid) {
        int id = m_master->m_id;
        delete m_master;
        m_master = m_owner->m_masterObjects[id];
        m_hasOwnMaster = 0;
        m_isNotSolid = 0;
        short objectClass = m_master->m_objectClass;
        if (objectClass != 0x33 && objectClass != 0x36 && (m_headBuilding == NULL || objectClass == 0x27))
            unk_0x288 = m_owner->m_buildingTiles->addBuilding(this, g_unifiedVisMapRows[(int)m_y] + (int)m_x);
        g_obstructionManager->placeObject(this);
        m_lastMoveTime = m_owner->m_world->m_worldTime;
    }
}

// 0x8c1890
// 0.931 with the counter's index held in a one-element array (lever
// ag); the rest as below.
// Besides: the calls, tests and stores match in order; the executable keeps
// the total in ebx where this keeps it in a frame slot (layout only).
// The executable has no frame at all (edi, esi, ebx, edx hold
// it all); the counter as a plain int (0.926), the type declared then
// assigned, an unsigned index (0.916) keep this build's frame.
// A building of a master that leaves a pile (+0x230), when it is not being
// deleted (+0x1d8): the pile made by Gaia at its place, holding three
// tenths of each of the costs it was made of (rounded) in its counters;
// told to hold that much (attribute 0xc) and its slot 222, or flagged for
// deletion with nothing. Then the combat object's dead object, which a
// farm on a farm terrain's (2) is too.
RGE_Static_Object *TRIBE_Building_Object::makeDeadObject()
{
    short pile = static_cast<TRIBE_Master_Building_Object *>(m_master)->m_pileUnit;
    if (pile != -1 && m_removedByOwner == 0) {
        WorldPlayer *gaia = g_game->world->m_players[0].get();
        RGE_Master_Static_Object *master = gaia->m_masterObjects[pile];
        if (master != NULL) {
            g_lastBuildingPile = static_cast<TRIBE_Combat_Object *>(master->make_new_obj(gaia, m_x, m_y, m_z));
            if (g_lastBuildingPile != NULL) {
                short total = 0;
                for (int i = 0; i < 3; i++) {
                    short type = static_cast<TRIBE_Master_Building_Object *>(m_master)->m_resourceCosts[i].type;
                    if (type != -1 &&
                        static_cast<TRIBE_Master_Building_Object *>(m_master)->m_resourceCosts[i].amount > 0) {
                        int counter[1] = {getCounterIndex(type)};
                        if (counter[0] != -1) {
                            short amount = (short)((float)static_cast<TRIBE_Master_Building_Object *>(m_master)
                                                       ->m_resourceCosts[i]
                                                       .amount *
                                                       0.3f +
                                                   0.5f);
                            total += amount;
                            g_lastBuildingPile->m_counters[counter[0]] = amount;
                        }
                    }
                }
                if (total > 0) {
                    g_lastBuildingPile->setHeldAttributeAndAmount(0xc, (float)total);
                    g_lastBuildingPile->setFrameFromHeldAmount();
                }
                else {
                    g_lastBuildingPile->flagForDeletion();
                }
            }
        }
    }
    RGE_Static_Object *dead = TRIBE_Combat_Object::makeDeadObject();
    if (dead != NULL && m_snowState == 2)
        static_cast<TRIBE_Building_Object *>(dead)->m_snowState = 2;
    return dead;
}

// 0x8c19f0
// Told to stop (slot 45): not a farm (masters 0x32, 0x4a3), a fish trap
// (199) or master 0x114; the combat object's, then the research under
// way stopped and the research list emptied, or, with none, the training
// queue given up.
void TRIBE_Building_Object::stop()
{
    short id = m_master->m_id;
    if (id == 0x32 || id == 0x4a3 || id == 199 || id == 0x114)
        return;
    RGE_Combat_Object::stop();
    if (m_researchActions->getAction() != NULL) {
        m_researchActions->stopFirstAction();
        m_researchActions->removeAll();
        return;
    }
    cancelTrainingQueue();
}

// 0x8c1a60
// The reverse of giveHeldAttributes (slot 230): its master's attributes
// given when finished (their flag above 3) taken back from its owner's;
// what it holds of the attribute 4 taken too, and slot 35 told (-1, 0).
// TODO(decomp): slot 35's second argument is a float (0.0) in the
// executable; stat_obj.h declares it an int (the push differs only).
void TRIBE_Building_Object::takeBackFinishedAttributes()
{
    for (int i = 0; i < 3; i++) {
        if (m_master->m_attributeFlag[i] >= 4 && m_master->m_attributeTypeHeld[i] >= 0)
            m_owner->setAttribute(m_master->m_attributeTypeHeld[i], -m_master->m_attributeAmountHeld[i], 0);
    }
    if (m_heldAttribute == 4) {
        m_owner->setAttribute(4, -m_heldAmount, 0);
        setHeldAttributeAndAmount(-1, 0);
    }
}

// 0x8c1b20
// A building that is no annex frees the tiles it covered (clearTileFlags)
// before it moves, and marks the ones it covers after (markFootprint), with
// the number of its rectangle's outline (+0x188) and its mean radius
// (+0x189).
float TRIBE_Building_Object::new_location(float x, float y, float z)
{
    if (m_tile != NULL && m_headBuilding == NULL) {
        RGE_Master_Static_Object *master = m_master;
        float radiusX = master->m_radiusX;
        float radiusY = master->m_radiusY;
        m_owner->m_world->m_map->clearTileFlags((int)(m_x - radiusX), (int)(m_y - radiusY),
                                                (int)(radiusX + m_x - 0.01f), (int)(radiusY + m_y - 0.01f));
    }
    float result = RGE_Combat_Object::new_location(x, y, z);
    if (m_tile != NULL && m_headBuilding == NULL) {
        float x = m_x;
        float y = m_y;
        int tileX = (int)x;
        int tileY = (int)y;
        float radiusX = m_master->m_radiusX;
        float radiusY = m_master->m_radiusY;
        int left = (int)(x - radiusX);
        int right = (int)(radiusX + x - 0.01f);
        int top = (int)(y - radiusY);
        int bottom = (int)(radiusY + y - 0.01f);
        m_owner->m_world->m_map->markFootprint((int)x, tileY, left, top, right, bottom);
        m_multiUnifiedPoints = (unsigned char)m_owner->m_world->m_map->footprintList(tileX, tileY, left, top, right, bottom);
        m_largeObjectRadius = (unsigned char)(int)((m_master->m_radiusY + m_master->m_radiusX) / 2.0f + 0.5f);
    }
    return result;
}

// 0x8c1cc0
// The combat object's (the compiler's jump to it).
void TRIBE_Building_Object::changeMaster(RGE_Master_Static_Object *master)
{
    TRIBE_Combat_Object::changeMaster(master);
}

// 0x8c1cd0
// As slot 61's start: a wall or gate's last argument 1 for an even size, 0
// under g_noEvenWallSight.
void TRIBE_Building_Object::unexploreTerrain(WorldPlayerBase *player, int bySize, int radius, int even)
{
    int last;
    if (m_isBuilt) {
        last = ((int)(m_master->m_radiusY + m_master->m_radiusX) & 1) ? even : 1;
        last = g_noEvenWallSight ? 0 : last;
    } else {
        last = even;
    }
    RGE_Static_Object::unexploreTerrain(player, bySize, radius, last);
}

// 0x8c1d20
short TRIBE_Building_Object::getQueuedMaster(int index)
{
    if (m_queueEntryCount == 0)
        return -1;
    int inEntry = 0;
    int entry = 0;
    for (int i = 0; index != i; i++) {
        inEntry++;
        if (inEntry >= m_trainingQueue[entry].m_count) {
            entry++;
            if (entry >= m_queueEntryCount)
                return -1;
            inEntry = 0;
        }
    }
    return m_trainingQueue[entry].m_master;
}

// 0x8c1d90
// 0.991 (0.833 before findExit, 0x8bcd10, was written in this file: the
// compiler then dropped the stack cookie the executable does not have).
int TRIBE_Building_Object::ejectObject(RGE_Static_Object *object, float x, float y)
{
    float exitX = x;
    float exitY = y;
    if (!findExit(object->m_master, &exitX, &exitY))
        return 0;
    playEjectSound();
    object->setLocation(exitX, exitY, m_z);
    object->leaveCarrier();
    object->new_location(exitX, exitY, m_z);
    if (x == -1.0f && m_hasGatherPoint != 0 && m_gatherPointObject != m_id) {
        x = m_gatherPointX;
        y = m_gatherPointY;
        if (m_gatherPointObject != -1) {
            RGE_Static_Object *target = m_owner->m_world->getObject(m_gatherPointObject);
            if (target != NULL) {
                if (object->getUnitAI() != NULL)
                    object->getUnitAI()->clearTarget();
                object->vfunc_83(1);
                if (target->m_master->m_masterType == 80
                    && ((RGE_Master_Action_Object *)object->m_master)
                               ->m_tasks->findTask(object, object->m_master, target, x, y, 0.0f, 3, 0)
                           != NULL) {
                    ((RGE_Action_Object *)object)->startTaskFor(target, x, y, 0.0f, 0, 3);
                    return 1;
                }
                object->interactWith(target, x, y, 0);
                return 1;
            }
        }
    }
    if (x != -1.0f && y != -1.0f) {
        if (object->getUnitAI() != NULL)
            object->getUnitAI()->clearTarget();
        object->vfunc_83(1);
        object->interactWith(NULL, x, y, 0);
        return 1;
    }
    if (object->getUnitAI() != NULL) {
        object->getUnitAI()->stopActing(1);
        object->getUnitAI()->clearTarget();
        object->getUnitAI()->setState(object->getUnitAI()->m_state);
    }
    return 1;
}

// 0x8c2060
// A building out of the world (+0x27d) is only put back in its owner's
// lists as alive. One at a fifth of its hit points or less lets out what it
// carries. A wall (class 0x1b) or a master 0x46 under construction shows
// its progress (the frame of its sprite, or its facet) and becomes alive
// when done, then the combat object's update. Any other: its annexes and
// head building forgotten once dead (state 7 and on); under construction
// the same progress (a farm, 0x32 or 0x4a3, by its terrain in three steps);
// alive, each second: a monastery (0x68) of a player who is not the
// world's +0x35 gives the gold of its relics (attribute 191 a minute each,
// twice for +0x22c), a carried unit whose +0x1a8 runs out is let out, and
// the carried units heal at the master's rate. After the combat object's
// update, a dead one's two action lists emptied (0x8bc440), a live one's
// run.
unsigned char TRIBE_Building_Object::update()
{
    if (m_isVisibilityFollowed) {
        if (m_gotoSleepFlag) {
            m_gotoSleepFlag = 0;
            m_alive = 1;
            m_owner->removeObject(this, 0, m_doppleganger, m_listEntry);
            m_listEntry = m_owner->addObject(this, 1, m_doppleganger);
        }
        return 0;
    }
    if (m_state == 2 && (float)m_master->m_hitPoints * 0.2f >= m_hitPoints && m_carried != NULL) {
        for (int i = m_carried->m_count - 1; i >= 0; i--)
            ejectObject(m_carried->m_objects[i], -1.0f, -1.0f);
        for (int i = m_carried->m_count - 1; i >= 0; i--) {
            RGE_Static_Object *object = m_carried->m_objects[i];
            object->leaveCarrier();
            object->flagForDeletion();
        }
    }
    TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(m_master);
    short objectClass = master->m_objectClass;
    if (objectClass == 0x1b || master->m_id == 0x46) {
        short time;
        if (m_state == 0 && (time = master->m_trainTime) > 0 && m_spriteList != NULL && m_sprite != NULL) {
            if (objectClass == 0x1b) {
                int frame = (int)(m_sprite->m_frameCount * m_buildPoints / time);
                if ((unsigned char)frame < m_sprite->m_frameCount &&
                    (unsigned char)frame != m_spriteList->getFrame(m_sprite)) {
                    m_spriteList->setSpriteFrame(m_sprite, (unsigned char)frame);
                    RGE_Master_Static_Object *drawn = m_master;
                    m_owner->m_world->m_map->requestRedraw(
                        (int)(m_x - drawn->m_radiusX - 1.0f), (int)(m_y - drawn->m_radiusY - 1.0f),
                        (int)(m_x + drawn->m_radiusX), (int)(m_y + drawn->m_radiusY), 0);
                }
            } else {
                unsigned char facet = (unsigned char)(int)(m_sprite->m_angleCount * m_buildPoints / time);
                if (facet < m_sprite->m_angleCount && facet != m_frame) {
                    m_frame = facet;
                    m_owner->m_world->m_map->requestRedraw(
                        (int)(m_x - master->m_radiusX - 1.0f), (int)(m_y - master->m_radiusY - 1.0f),
                        (int)(m_x + master->m_radiusX), (int)(m_y + master->m_radiusY), 0);
                }
            }
        }
        if (m_buildPoints >= (float)static_cast<TRIBE_Master_Building_Object *>(m_master)->m_trainTime)
            set_object_state(2);
        return TRIBE_Combat_Object::update();
    }
    if (m_headBuilding != NULL && m_headBuilding->m_state >= 7)
        m_headBuilding = NULL;
    if (m_annexes[0] != NULL && m_annexes[0]->m_state >= 7)
        m_annexes[0] = NULL;
    if (m_annexes[1] != NULL && m_annexes[1]->m_state >= 7)
        m_annexes[1] = NULL;
    if (m_annexes[2] != NULL && m_annexes[2]->m_state >= 7)
        m_annexes[2] = NULL;
    if (m_annexes[3] != NULL && m_annexes[3]->m_state >= 7)
        m_annexes[3] = NULL;
    if (m_master->m_objectClass == 0x27)
        updateGate();
    switch (m_state) {
    case 0: {
        master = static_cast<TRIBE_Master_Building_Object *>(m_master);
        short time = master->m_trainTime;
        if (time > 0) {
            // A wall (class 0x1b) never comes this far: the test is the
            // executable's.
            if (master->m_objectClass == 0x1b) {
                if (m_spriteList != NULL && m_sprite != NULL) {
                    int frame = (int)(m_sprite->m_frameCount * m_buildPoints / time);
                    if ((unsigned char)frame < m_sprite->m_frameCount &&
                        (unsigned char)frame != m_spriteList->getFrame(m_sprite)) {
                        m_spriteList->setSpriteFrame(m_sprite, (unsigned char)frame);
                        RGE_Master_Static_Object *drawn = m_master;
                        m_owner->m_world->m_map->requestRedraw(
                            (int)(m_x - drawn->m_radiusX - 1.0f), (int)(m_y - drawn->m_radiusY - 1.0f),
                            (int)(m_x + drawn->m_radiusX), (int)(m_y + drawn->m_radiusY), 0);
                    }
                }
            } else if (master->m_id == 0x32 || master->m_id == 0x4a3) {
                unsigned char step = (unsigned char)(int)(m_buildPoints * 3.0f / time);
                if (step > 2)
                    step = 2;
                setTerrain((master->m_id == 0x32 ? 0x1d : 0x41) + step);
            } else {
                unsigned char facet = (unsigned char)(int)(m_sprite->m_angleCount * m_buildPoints / time);
                if (facet < m_sprite->m_angleCount && facet != m_frame) {
                    m_frame = facet;
                    m_owner->m_world->m_map->requestRedraw(
                        (int)(m_x - master->m_radiusX - 1.0f), (int)(m_y - master->m_radiusY - 1.0f),
                        (int)(m_x + master->m_radiusX), (int)(m_y + master->m_radiusY), 0);
                }
            }
        }
        if (m_buildPoints >= (float)static_cast<TRIBE_Master_Building_Object *>(m_master)->m_trainTime)
            set_object_state(2);
        break;
    }
    case 2: {
        WorldPlayerBase *owner = m_owner;
        int last = m_lastGarrisonTime;
        int seconds = (unsigned int)(owner->m_world->m_worldTime - last) / 1000;
        if (seconds > 0) {
            m_lastGarrisonTime = seconds * 1000 + last;
            if (m_damagedLatelyTimer)
                m_damagedLatelyTimer--;
            if (m_master->m_id == 0x68 && !owner->m_gameStatus) {
                float gold = (float)(m_relicCount + m_specificRelicCount * 2) * (owner->m_attributes[191] / 60.0f) * (float)seconds;
                owner->setAttribute(3, gold, 1);
                m_owner->setAttribute(100, gold, 1);
            }
            for (int i = (m_carried == NULL ? 0 : m_carried->m_count) - 1; i >= 0; i--) {
                TRIBE_Combat_Object *object = static_cast<TRIBE_Combat_Object *>(m_carried->m_objects[i]);
                if (object->m_master->m_masterType == 70 && object->m_raiderBuildCountdown > 0) {
                    if (object->m_raiderBuildCountdown <= 1) {
                        if (object->getUnitAI() != NULL)
                            object->getUnitAI()->stopActing(1);
                        ejectObject(object, -1.0f, -1.0f);
                    } else {
                        object->m_raiderBuildCountdown--;
                    }
                }
            }
            ObjectArray *carried = m_carried;
            if (carried != NULL && carried->m_count > 0) {
                int heals = static_cast<TRIBE_Master_Building_Object *>(m_master)->m_garrisonHealRate > 0;
                for (int i = 0; i < carried->m_count; carried = m_carried, i++) {
                    if (heals) {
                        RGE_Static_Object *object = carried->m_objects[i];
                        if ((float)object->m_master->m_hitPoints > object->m_hitPoints)
                            object->addHitPoints(
                                static_cast<TRIBE_Master_Building_Object *>(m_master)->m_garrisonHealRate);
                    }
                }
            }
        }
        break;
    }
    }
    unsigned char result = TRIBE_Combat_Object::update();
    if (m_state > 2) {
        if (m_extraActions->m_list != NULL)
            m_extraActions->removeAll();
        if (m_researchActions->m_list != NULL)
            m_researchActions->removeAll();
        cancelTrainingQueue();
        return result;
    }
    m_actionCount = (unsigned char)m_extraActions->updateAll();
    m_researchActions->updateAll();
    updateTraining();
    return result;
}

// 0x8c28f0
// Nothing while what it is told to do holds its training back (slot 225:
// tasks 0x67, 0x7b to 0x7d, and 0x66 for a human's building). With no action
// running, the population the queue's first unit needs is checked: past the
// cap (attribute 0x20, counting 0xb and 0x51) the warning 0x20, past the room
// (attribute 4) the warning 4, told once (notice 0x7c, the last withdrawn
// with 0x7d) to a human, while a computer gives its queue up; otherwise the
// warning is withdrawn and the unit's action started. An action that is over
// (states 1 to 3) is dropped and the queue shortened.
void TRIBE_Building_Object::updateTraining()
{
    if (!m_queueEnabled || m_queueEntryCount == 0)
        return;
    short task;
    short itemId;
    short percent;
    if (getCurrentActivity(&task, &itemId, &percent, 0, 0) != 0 &&
        ((task == 0x66 && !m_owner->isComputer()) || task == 0x67 || task == 0x7b || task == 0x7c || task == 0x7d)) {
        m_trainingHeld = 1;
        return;
    }
    m_trainingHeld = 0;
    if (m_queueActions->m_list == NULL) {
        float population = static_cast<WorldPlayer *>(m_owner)->getMasterPopulation(m_trainingQueue->m_master);
        float *attributes = m_owner->m_attributes;
        short warning;
        if (attributes[0xb] + attributes[0x51] + population > attributes[0x20])
            warning = 0x20;
        else if (attributes[4] - attributes[0x51] - population < 0.0f)
            warning = 4;
        else {
            if (m_queueWaitReason != -1) {
                g_game->notify(0x7d, m_owner->m_index, m_queueWaitReason, 0, 0);
                m_queueWaitReason = -1;
            }
            TRIBE_Action_Make_Obj *action = new TRIBE_Action_Make_Obj(this, m_trainingQueue->m_master, -1, 0);
            if (action != NULL)
                m_queueActions->addAction(action);
            goto running;
        }
        if (m_owner->isComputer()) {
            cancelTrainingQueue();
            return;
        }
        if (m_queueWaitReason != warning) {
            if (m_queueWaitReason != -1)
                g_game->notify(0x7d, m_owner->m_index, m_queueWaitReason, 0, 0);
            m_queueWaitReason = warning;
            g_game->notify(0x7c, m_owner->m_index, warning, 0, 0);
        }
        return;
    }
running:
    char state = m_queueActions->update();
    if (state == 3 || state == 2 || state == 1) {
        m_queueActions->removeFirst();
        removeTrainedUnit();
    }
}

// 0x8c2b60
// What it is doing: a research (0x67) from its first action list, else, for
// a computer's building, a unit being trained (0x66), else the combat
// object's answer.
int TRIBE_Building_Object::getCurrentActivity(short *task, short *itemId, short *percent, char *unk3, int unk4)
{
    RGE_Action *action = m_researchActions->getAction();
    if (action != NULL) {
        *itemId = -1;
        *percent = 0;
        *task = action->m_actionType;
        if (*task == 0x67) {
            ((TRIBE_Action_Make_Tech *)action)->getProgress(itemId, percent, 0, 0);
            return 1;
        }
    }
    if (m_owner->isComputer() && getTrainingProgress(itemId, percent)) {
        *task = 0x66;
        if (unk3 != NULL)
            *unk3 = 0;
        return 1;
    }
    return TRIBE_Combat_Object::getCurrentActivity(task, itemId, percent, 0, 0);
}
