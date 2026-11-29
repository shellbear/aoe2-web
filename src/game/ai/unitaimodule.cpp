// unitaimodule.cpp: the AI of a unit (unitaimodule.h). Partly
// reconstructed: the constructor and the destructor, the getters the
// computer player's AI and the commands call, the random timeouts, the
// unit's turn (update) with the slots it calls (the notifications, the
// orders, idle, slot 57's checks, stop and the search) and their helpers,
// the best unit to attack with its statistics, the call for help, and the
// slots that hand an action to the object (14, 22 to 37, 42 to 46), and
// running away (slot 41), the save (slot 1) and the load (slot 2).
// A few others are not yet.
//
// Original path: game/ai/aiuaimod.cpp by the source anchors of its random
// draws; this file's name is provisional (the class's code lies
// at 0x4d8350 to about 0x4e3200).

// The log (slot 18) formats with vsprintf, which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/ai/unitaimodule.h"

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

#include "Decomp/Placeholders.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world.h"
#include "game/world/worldplayerbase.h"
#include "group.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "stat_obj.h"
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
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0xadaa6c to 0xadaa78: cleared at the start of each unit's turn; slot 8
// sets 0xadaa70 while it runs; 0xadaa74 the objects its search found,
// 0xadaa78 the players whose objects were seen. 0xadaa6c is not known.
int DAT_00adaa6c;
int g_searchedThisUpdate;
int g_searchFoundCount;
int g_playersSeenCount;

// A candidate of bestUnitToAttack (0x34 bytes; the names follow the texts
// of the Definitive Edition's log of it: "TTK", "Dist", "AC", "Total"). Its
// kind of attack is never set in this build: the statistics count it
// without keeping it (the totals then give it no weight).
struct UnitAITargetCandidate {
    UnitAITargetCandidate()
        : m_id(-1), m_moves(1), m_timeToKill(FLT_MAX), m_distance(FLT_MAX), m_attackCategory(-1),
          m_timeToKillScore(0.0f), m_distanceScore(0.0f), m_categoryScore(0.0f), m_currentTargetScore(0.0f),
          m_total(0.0f)
    {
        m_name[0] = 0;
    }

    char m_name[10];                    // +0x0, its master's name (9 letters at most)
    int m_id;                           // +0xc
    unsigned char m_moves;              // +0x10, 1 when it has a speed
    float m_timeToKill;                 // +0x14
    float m_distance;                   // +0x18
    int m_attackCategory;               // +0x1c, -1
    float m_timeToKillScore;            // +0x20
    float m_distanceScore;              // +0x24
    float m_categoryScore;              // +0x28
    float m_currentTargetScore;         // +0x2c, 5 for the current target
    float m_total;                      // +0x30
};

// What bestUnitToAttack gathers of its candidates (0x1c6c bytes; one, its
// static local at 0xadaa80, its guard at 0xadc6ec): the ranges of their
// distances and times to kill (all of them, and those that move), counts,
// up to 128 candidates and their order once sorted. The name is ours.
class UnitAITargetStatistics {
public:
    UnitAITargetStatistics() { reset(); }

    // 0x4dfae0: the ranges emptied, the counts cleared, no candidates.
    void reset();
    // 0x4e2670: a target (of a kind of attack, -1 for none) at a distance
    // from an attacker added, when both have a unit AI and there is room.
    void add(RGE_Static_Object *attacker, RGE_Static_Object *target, float distance, int category);
    // 0x4da470: each candidate's scores: up to 10 (times the targeting
    // scalar's share in mode 1) for the quickest to kill, up to 75 for the
    // closest, 10 times its kind of attack's weight, and in mode 2 the
    // total times the scalar's share for a target of pierce armour 100 or
    // more. The last argument is not used.
    void computeTotals(float *categoryWeights, int targetingMode, int targetingScalar, int unused);
    // 0x4e1c70: the candidates' order by their totals: the moving ones
    // first (with `movingFirst`, as many as moving were counted); for a
    // computer's attacker the ones of a speed that do not move; then the
    // others but class 0x31, then those of class 0x31; without
    // `movingFirst` the moving ones last. The last argument is not used.
    void sort(RGE_Static_Object *attacker, char movingFirst, int unused);

    float m_minDistance;                // +0x0
    float m_maxDistance;                // +0x4
    float m_minTimeToKill;              // +0x8
    float m_maxTimeToKill;              // +0xc
    float m_minMovingDistance;          // +0x10
    float m_maxMovingDistance;          // +0x14
    float m_minMovingTimeToKill;        // +0x18
    float m_maxMovingTimeToKill;        // +0x1c
    int m_otherCount;                   // +0x20, not the attacker's current target
    int m_movingCount;                  // +0x24
    int m_threatCount;                  // +0x28, those that attack or may attack it
    int m_inRangeCount;                 // +0x2c, within the attacker's range
    int m_categoryCounts[12];           // +0x30, by kind of attack
    float m_closestMovingDistance;      // +0x60
    int m_closestMovingId;              // +0x64
    UnitAITargetCandidate m_entries[128]; // +0x68
    int m_count;                        // +0x1a68
    int m_order[128];                   // +0x1a6c, indices into m_entries
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(UnitAITargetCandidate) == 0x34, "");
static_assert(offsetof(UnitAITargetStatistics, m_entries) == 0x68, "");
static_assert(offsetof(UnitAITargetStatistics, m_count) == 0x1a68, "");
static_assert(sizeof(UnitAITargetStatistics) == 0x1c6c, "");
#endif

// 0x42c680 (the linker's one copy of identical getters: Log's
// getSessionName)
int UnitAIModule::getOrderPriority()
{
    return m_orderPriority;
}

// 0x46af60 (the linker's one copy of identical getters: Sound's getUnk0x30)
int UnitAIModule::getCurrentAction()
{
    return m_currentAction;
}

// 0x4d6180 (the linker's one body with AIFact's destructor, which
// clears the same offset)
void UnitAIModule::clearOrderQueue()
{
    m_orderQueueSize = 0;
}

// 0x4d8350
UnitAIModule::UnitAIModule(RGE_Static_Object *object, int room)
    : m_object(object), m_mood(-1), m_objectClass(-1), m_orderQueueSize(0), m_orderQueueRoom(room),
      m_notifyQueueSize(0), m_notifyQueueRoom(room), m_order(-1), m_orderPriority(-1), m_currentAction(-1),
      m_currentTarget(-1), m_currentTargetType(-1), m_targetX(-1.0f), m_targetY(-1.0f), m_targetZ(-1.0f),
      m_desiredTargetDistance(2.0f), m_defendTarget(-1), m_lastOrder(-1), m_lastAction(-1), m_lastTarget(-1),
      m_lastTargetType(-1), m_lastRetargetTime((unsigned int)debug_rand(__FILE__, 361) % 500), m_attackers(10),
      m_recentPlaceIndex(0), m_lastUpdateTime(0), m_idleTimer(0), m_idleTimeout(3000), m_secondaryTimer(2000),
      m_lookAroundTimer(0), m_lookAroundTimeout(1000), m_timeSinceLastSearch(0), m_defenseBuffer(1.0f),
      m_targetClasses(NULL), m_targetClassCount(0), m_stopAfterTargetKilled(0), m_state(3), m_stateX(object->m_x),
      m_stateY(object->m_y),
      m_timeSinceEnemySighting(0), m_alertMode(0), m_alertModeObject(-1), m_patrolPath(NULL), m_patrolWaypoint(0),
      m_bestUnitToAttack(-1), m_formationType(0), m_isAutoAttack(0), m_retargetEntryCount(0), m_retargetEntryRoom(0),
      m_retargetEntries(NULL)
{
    m_objectClass = object->m_master->m_objectClass;
    m_defenseBuffer = object->m_master->m_lineOfSight;
    m_orderQueue = new UnitAIOrderEvent[m_orderQueueRoom];
    m_notifyQueue = new UnitAINotifyEvent[m_notifyQueueRoom];
    m_lastWorldX = -1.0f;
    m_lastWorldY = -1.0f;
    m_lastWorldZ = -1.0f;
    m_orderHistory.m_next = &m_orderHistory;
    m_orderHistory.m_previous = &m_orderHistory;
    m_orderHistorySize = 0;
    setAdjustedIdleTimeout();
    setRandomizedRetargetTimer(1000);
}

// 0x4d8660
inline UnitAIOrderHistoryEntry::UnitAIOrderHistoryEntry()
    : m_order(-1), m_action(-1), m_time(0), m_x(0), m_y(0), m_z(0), m_targetId(-1), m_targetCategory(-1),
      m_targetX(0), m_targetY(0), m_targetZ(0)
{
    m_previous = this;
    m_next = this;
}

// 0x4d86c0, 0x4d8800 (deleting)
UnitAIModule::~UnitAIModule()
{
    if (m_orderQueue != NULL) {
        delete[] m_orderQueue;
        m_orderQueue = NULL;
    }
    if (m_notifyQueue != NULL) {
        delete[] m_notifyQueue;
        m_notifyQueue = NULL;
    }
    if (m_targetClasses != NULL) {
        delete[] m_targetClasses;
        m_targetClasses = NULL;
    }
    if (m_patrolPath != NULL) {
        delete m_patrolPath;
        m_patrolPath = NULL;
    }
    if (m_retargetEntries != NULL) {
        delete[] m_retargetEntries;
        m_retargetEntries = NULL;
    }
    m_retargetEntryCount = 0;
    m_retargetEntryRoom = 0;
    clearOrderHistory();
    m_object = NULL;
}

// 0x4d87d0
template
int &ManagedArray<int>::element(int index);

// 0x4d8830
int UnitAIModule::needsLiveTarget(int action)
{
    if (m_stopAfterTargetKilled == 1 || action == 600 || action == 0x259 || action == 0x25b || action == 0x25c
        || action == 0x26a || action == 0x264)
        return 1;
    return 0;
}

// 0x4d8880
bool UnitAIModule::addOrderHistory(int order, int action, Vector3 from, int target, Vector3 to)
{
    if (target < 0)
        return false;
    RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
    if (object == NULL)
        return false;
    UnitAIOrderHistoryEntry *entry;
    if (m_orderHistorySize >= 8) {
        entry = takeOldestOrderHistory();
        if (entry == NULL)
            return false;
        entry->reset();
    } else {
        entry = new UnitAIOrderHistoryEntry;
    }
    // TODO(decomp): the original zeroes the new entry (memset, /sdl) before
    // its constructor; this build does not (the constructor sets every
    // member, so nothing differs).
    if (entry == NULL)
        return false;
    entry->m_order = order;
    entry->m_action = action;
    entry->m_time = m_object->m_owner->m_world->m_worldTime;
    // The places are copied whole, as Vector3s (unitaimodule.h declares
    // them as floats: Vector3 is not complete there).
    *(Vector3 *)&entry->m_x = from;
    entry->m_targetId = target;
    entry->m_targetCategory = getAttackCategory(object->m_master->m_id, object->m_master->m_objectClass);
    *(Vector3 *)&entry->m_targetX = to;
    insertOrderHistory(entry);
    return true;
}

// 0x4d89c0
int UnitAIModule::addRetargetEntry(int target, unsigned int timeout)
{
    if (m_retargetEntryCount >= m_retargetEntryRoom || m_retargetEntryRoom == 0) {
        int room = m_retargetEntryRoom * 2;
        if (room <= 0)
            room = 10;
        UnitAIRetargetEntry *entries = new UnitAIRetargetEntry[room];
        if (entries == NULL)
            return 0;
        int i = 0;
        if (m_retargetEntries != NULL) {
            for (; i < m_retargetEntryCount; i++) {
                entries[i].m_targetId = m_retargetEntries[i].m_targetId;
                entries[i].m_timeout = m_retargetEntries[i].m_timeout;
            }
            delete[] m_retargetEntries;
        }
        for (; i < m_retargetEntryRoom; i++) {
            entries[i].m_targetId = -1;
            entries[i].m_timeout = 0;
        }
        m_retargetEntries = entries;
        m_retargetEntryRoom = room;
    }
    m_retargetEntries[m_retargetEntryCount].m_targetId = target;
    m_retargetEntries[m_retargetEntryCount].m_timeout = timeout;
    m_retargetEntryCount++;
    return 1;
}

// 0x4d8ad0
bool UnitAIModule::appendOrderHistory(UnitAIOrderHistoryEntry *entry)
{
    entry->m_next = &m_orderHistory;
    UnitAIOrderHistoryEntry *oldest = m_orderHistory.m_previous;
    entry->m_previous = oldest;
    oldest->m_next = entry;
    m_orderHistorySize++;
    m_orderHistory.m_previous = entry;
    return true;
}

// 0x4d8b00
bool UnitAIModule::insertOrderHistory(UnitAIOrderHistoryEntry *entry)
{
    entry->m_previous = &m_orderHistory;
    UnitAIOrderHistoryEntry *newest = m_orderHistory.m_next;
    entry->m_next = newest;
    newest->m_previous = entry;
    m_orderHistorySize++;
    m_orderHistory.m_next = entry;
    return true;
}

// 0x4d8b30
int UnitAIModule::addNotify(int from, int to, int type, int param1, int param2, int param3)
{
    if (m_notifyQueueRoom == m_notifyQueueSize) {
        UnitAINotifyEvent *queue = new UnitAINotifyEvent[m_notifyQueueRoom * 2];
        if (queue == NULL)
            return 0;
        for (int i = 0; i < m_notifyQueueSize; i++) {
            queue[i].m_from = m_notifyQueue[i].m_from;
            queue[i].m_to = m_notifyQueue[i].m_to;
            queue[i].m_type = m_notifyQueue[i].m_type;
            queue[i].m_param1 = m_notifyQueue[i].m_param1;
            queue[i].m_param2 = m_notifyQueue[i].m_param2;
            queue[i].m_param3 = m_notifyQueue[i].m_param3;
        }
        if (m_notifyQueue != NULL)
            delete[] m_notifyQueue;
        m_notifyQueue = queue;
        m_notifyQueueRoom *= 2;
    }
    m_notifyQueue[m_notifyQueueSize].m_from = from;
    m_notifyQueue[m_notifyQueueSize].m_to = to;
    m_notifyQueue[m_notifyQueueSize].m_type = type;
    m_notifyQueue[m_notifyQueueSize].m_param1 = param1;
    m_notifyQueue[m_notifyQueueSize].m_param2 = param2;
    m_notifyQueue[m_notifyQueueSize].m_param3 = param3;
    m_notifyQueueSize++;
    return 1;
}

// 0x4d8c50
int UnitAIModule::addNotify(const UnitAINotifyEvent &event)
{
    return addNotify(event.m_from, event.m_to, event.m_type, event.m_param1, event.m_param2, event.m_param3);
}

// 0x4d8c70 (same 0.954, the queue's size read into a local
// first and again after the growth, as the executable keeps it in a register)
int UnitAIModule::addOrder(int from, int kind, int target, int targetPlayer, float x, float y, float z, float range,
                           int atFront, int priority)
{
    int size = m_orderQueueSize;
    if (m_orderQueueRoom == size) {
        UnitAIOrderEvent *queue = new UnitAIOrderEvent[m_orderQueueRoom * 2];
        if (queue == NULL)
            return 0;
        for (int i = 0; i < m_orderQueueSize; i++) {
            queue[i].m_player = m_orderQueue[i].m_player;
            queue[i].m_kind = m_orderQueue[i].m_kind;
            queue[i].m_priority = m_orderQueue[i].m_priority;
            queue[i].m_target = m_orderQueue[i].m_target;
            queue[i].m_targetPlayer = m_orderQueue[i].m_targetPlayer;
            queue[i].m_x = m_orderQueue[i].m_x;
            queue[i].m_y = m_orderQueue[i].m_y;
            queue[i].m_z = m_orderQueue[i].m_z;
            queue[i].m_range = m_orderQueue[i].m_range;
        }
        if (m_orderQueue != NULL)
            delete[] m_orderQueue;
        size = m_orderQueueSize;
        m_orderQueue = queue;
        m_orderQueueRoom *= 2;
    }
    if (atFront != 0 && size != 0) {
        // TODO(decomp): the entries are moved up from the first, not the
        // last: each takes the one below it, so the first is copied into
        // every place (kept as the executable does it).
        for (int i = 0; i < size; i++) {
            m_orderQueue[i + 1].m_player = m_orderQueue[i].m_player;
            m_orderQueue[i + 1].m_kind = m_orderQueue[i].m_kind;
            m_orderQueue[i + 1].m_priority = m_orderQueue[i].m_priority;
            m_orderQueue[i + 1].m_target = m_orderQueue[i].m_target;
            m_orderQueue[i + 1].m_targetPlayer = m_orderQueue[i].m_targetPlayer;
            m_orderQueue[i + 1].m_x = m_orderQueue[i].m_x;
            m_orderQueue[i + 1].m_y = m_orderQueue[i].m_y;
            m_orderQueue[i + 1].m_z = m_orderQueue[i].m_z;
            m_orderQueue[i + 1].m_range = m_orderQueue[i].m_range;
        }
        m_orderQueue[0].m_player = from;
        m_orderQueue[0].m_kind = kind;
        m_orderQueue[0].m_priority = priority;
        m_orderQueue[0].m_target = target;
        m_orderQueue[0].m_targetPlayer = targetPlayer;
        m_orderQueue[0].m_x = x;
        m_orderQueue[0].m_y = y;
        m_orderQueue[0].m_z = z;
        m_orderQueue[0].m_range = range;
        m_orderQueueSize++;
        return 1;
    }
    m_orderQueue[m_orderQueueSize].m_player = from;
    m_orderQueue[m_orderQueueSize].m_kind = kind;
    m_orderQueue[m_orderQueueSize].m_priority = priority;
    m_orderQueue[m_orderQueueSize].m_target = target;
    m_orderQueue[m_orderQueueSize].m_targetPlayer = targetPlayer;
    m_orderQueue[m_orderQueueSize].m_x = x;
    m_orderQueue[m_orderQueueSize].m_y = y;
    m_orderQueue[m_orderQueueSize].m_z = z;
    m_orderQueue[m_orderQueueSize].m_range = range;
    m_orderQueueSize++;
    return 1;
}

// 0x4d8f10
int UnitAIModule::addOrder(const UnitAIOrderEvent &event, int atFront)
{
    return addOrder(event.m_player, event.m_kind, event.m_target, event.m_targetPlayer, event.m_x, event.m_y,
                    event.m_z, event.m_range, atFront, event.m_priority);
}

// 0x4d8f40
int UnitAIModule::addRecentPlace(int x, int y)
{
    if (m_recentPlaceIndex >= 8)
        m_recentPlaceIndex = 0;
    m_recentPlaces[m_recentPlaceIndex].m_x = (float)x;
    m_recentPlaces[m_recentPlaceIndex].m_y = (float)y;
    m_recentPlaceIndex++;
    return 1;
}

// 0x4d8fa0
int UnitAIModule::isAlertIdle()
{
    if (m_alertMode == 1 && m_attackers.m_count == 0 && m_currentAction == -1)
        return 1;
    return 0;
}

// 0x4d8fd0
void UnitAIModule::askForHelp(int attacker)
{
    RGE_Static_Object *enemy = getObject(attacker);
    if (enemy == NULL)
        return;
    search(m_object->m_x, m_object->m_y, 1, 0);
    // The unit manager's lists 1 and 2: its own and its allies' units
    // within 3 tiles, idle and with nothing to do, that may attack it.
    for (int list = 1; list < 3; list++) {
        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
            int id = g_foundObjects[list][i].m_id;
            if (m_object->m_id == id)
                continue;
            RGE_Static_Object *object = getObject(id);
            if (object == NULL || object->getUnitAI() == NULL || object->m_owner == NULL || object->m_state > 2)
                continue;
            short objectClass = object->m_master->m_objectClass;
            if (objectClass == 1 || objectClass == 3 || objectClass == 0x15 || objectClass == 0x12
                || objectClass == 0x14 || objectClass == 2 || objectClass == 0x1b || objectClass == 0x27
                || objectClass == 0x13)
                continue;
            if (object->getUnitAI() != NULL && object->getUnitAI()->canAttack(enemy) == 0)
                continue;
            if (enemy->m_owner->m_index != 0 && objectClass == 4)
                continue;
            if (object->m_owner->m_index != m_object->m_owner->m_index
                && !object->m_owner->isAllyOf(m_object->m_owner))
                continue;
            if (m_object->distance_squared_to(object) > 3.0f * 3.0f)
                continue;
            if (object->getUnitAI()->getCurrentAction() != -1 || object->hasAction() == 1
                || object->getUnitAI()->getOrder() != -1 || object->getUnitAI()->getOrderQueueSize() > 0
                || object->getUnitAI()->getCurrentTarget() != -1)
                continue;
            if (object->canReachObject(attacker, object->getMaxRange(), 0, -1, -1, 0) != 0)
                object->getUnitAI()->attack(attacker, 1);
        }
    }
}

// 0x4d9250
int UnitAIModule::attack(int target, int unk)
{
    m_isAutoAttack = 0;
    if (unk != 0 || m_currentAction == -1) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
        if (object != NULL && canAttack(object) != 0 && m_object->attackObject(target, unk) == 1) {
            setCurrentAction(600);
            setCurrentTargetAt(target, object->m_x, object->m_y, object->m_z);
            return 1;
        }
    }
    return 0;
}

// 0x4d92f0
int UnitAIModule::vfunc_23(int target)
{
    if (m_currentTarget != target) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
        if (object != NULL && canAttack(object) != 0) {
            if (m_currentAction != -1 && m_object->canReachObject(target, m_object->getMaxRange(), 0, -1, -1, 0) == 0)
                return 0;
            if (m_object->attackObject(target, 1) == 1) {
                setCurrentAction(600);
                setCurrentTargetAt(target, object->m_x, object->m_y, object->m_z);
                return 1;
            }
        }
    }
    return 0;
}

// ManagedArray<int>'s operator[] expanded, where the executable expands it
// and this compiler calls its out-of-line copy (0x4d87d0).
static __forceinline int &elementExpanded(ManagedArray<int> &array, int index)
{
    if (index > array.m_capacity - 1)
        array.resize(index + 1);
    return array.m_values[index];
}

// 0x4d93c0
// Same 0.994 (the test's operator[] expanded and element() called
// for the number): the calls, tests and stores are the
// executable's in its order. The executable expands operator[] for the
// test and calls its out-of-line copy (0x4d87d0) for the attacker's number.
int UnitAIModule::moveAwayFromTarget(int target, float range, int tooClose)
{
    if (m_object->getSpeed() == 0.0f || target == m_object->m_id)
        return 0;
    RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
    if (object == NULL)
        return 0;
    if (tooClose == 0 && m_object->distance_squared_to(object) >= range * range * 0.81f)
        return 0;
    if (m_object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(object->m_owner->m_index)) || m_state == 2)
        return 0;

    // A step of what the range leaves (1.5 at least) away from the target
    // and the unit's other attackers, its attack move kept in the queue.
    float left = range - m_object->distance_to(object);
    float step = 1.5f > left ? 1.5f : left;
    float awayX = object->m_x - m_object->m_x;
    float awayY = object->m_y - m_object->m_y;
    int queued = order(m_object->m_id, 700, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                       m_desiredTargetDistance, 0, 1, m_orderPriority);
    for (int i = 0; i < m_attackers.m_count; i++) {
        if (elementExpanded(m_attackers, i) != m_currentTarget) {
            RGE_Static_Object *attacker = m_object->m_owner->m_world->getObject(m_attackers.element(i));
            if (attacker != NULL) {
                awayX = attacker->m_x - m_object->m_x + awayX;
                awayY = attacker->m_y - m_object->m_y + awayY;
            }
        }
    }
    float length = (float)sqrt((double)(awayY * awayY + awayX * awayX));
    if (vfunc_40(m_object->m_x - awayX / length * step, m_object->m_y - awayY / length * step, m_object->m_z, 0, 1)
        == 1)
        return 1;
    if (queued != 0)
        removeOrder(0);
    return 0;
}

// 0x4d9620
// Same 0.92 (the candidates' index a
// one-element array, lever ag): the calls, their arguments, the tests and the stores are the
// executable's in its order; the compiler here gives the locals other frame
// slots (the executable keeps the walls' flag and canAttackWalls in one, and
// the first `tried` in the distance's) and places the blocks of the returns
// elsewhere (two attempts; layout only). The executable pushes `tried`, a
// byte, as a whole word to slot 113 (whose last argument may be a char;
// typed so it gained nothing here).
int UnitAIModule::bestUnitToAttack(Vector3 from, float range, char idleCheck, char checkPathing, int *candidates,
                                   int count, char structures, char attackWorkState)
{
    // The place's x and y (the vector's x and z).
    search(from.x, from.z, 1, 0);
    float searchRange = getAttackSearchRange();
    bool canAttackWalls = m_order != 0x2dd || m_object->m_master->m_objectClass == 0xd;

    RGE_Static_Object *target = NULL;
    if (m_currentTarget != -1) {
        target = m_object->m_owner->m_world->getObject(m_currentTarget);
        if (target != NULL && m_object->m_owner->isAllyOf(target->m_owner) == 1)
            target = NULL;
    }

    // The kinds of attack of the targets of the last minute, the latest
    // counting most.
    float weights[12] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    for (UnitAIOrderHistoryEntry *entry = m_orderHistory.m_next; entry != &m_orderHistory; entry = entry->m_next) {
        unsigned int time = m_object->m_owner->m_world->m_worldTime;
        unsigned int age = time - entry->m_time;
        if (age > 60000)
            break;
        if (entry->m_targetCategory != -1)
            weights[entry->m_targetCategory] = (float)(60000 - age) / 60000.0f + weights[entry->m_targetCategory];
    }

    static UnitAITargetStatistics statistics;
    statistics.reset();

    if ((m_currentTargetType == 0x1b || m_lastTargetType == 0x1b || m_currentTargetType == 0x27
         || m_lastTargetType == 0x27)
        && m_order == 700)
        canAttackWalls = true;
    else
        canAttackWalls = getPlayer()->m_mayAttackWalls && canAttackWalls;
    bool canMove = canPursue(-1) != 0;
    float maxRange = m_object->getMaxRange();

    // The current target first; within the range (and moving) it decides
    // the kind of attack of the others.
    int forcedCategory = -1;
    if (target != NULL) {
        float distance = m_object->distance_to(target);
        if (distance <= m_object->getMaxRange() || m_object->getSpeed() > 0.0f) {
            statistics.add(m_object, target, distance,
                           getAttackCategory(target->m_master->m_id, target->m_master->m_objectClass));
            if (idleCheck == 0 && distance <= range && target->getSpeed() > 0.0f)
                forcedCategory = getAttackCategory(target->m_master->m_id, target->m_master->m_objectClass);
        }
    }

    if (count > 0 && candidates != NULL) {
        for (int i = 0; i < count; i++) {
            if (candidates[i] == m_currentTarget)
                continue;
            RGE_Static_Object *object = g_game->world->getObject(candidates[i]);
            if (object == NULL || canAttack(object) == 0)
                continue;
            float distance = m_object->distance_to(object);
            statistics.add(m_object, object, distance,
                           getAttackCategory(object->m_master->m_id, object->m_master->m_objectClass));
        }
    }

    bool isBoat = false;
    short objectClass = m_object->m_master->m_objectClass;
    if (objectClass == 0x15 || objectClass == 2 || objectClass == 0x14 || objectClass == 0x16 || objectClass == 0x35)
        isBoat = true;

    // What its player sees: the unit manager's lists 4 down to 2 (to 0 for
    // a computer).
    int lastList = m_object->m_owner->isComputer() == 1 ? 0 : 2;
    float wallDistance = -1.0f;
    float gateDistance = -1.0f;
    int wall = -1;
    int gate = -1;
    bool found = false;
    int list = 4;
    do {
        if (statistics.m_count >= 128)
            break;
        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
            if (statistics.m_count >= 128)
                break;
            int id = g_foundObjects[list][i].m_id;
            if (id == m_currentTarget)
                continue;
            int j[1];
            for (j[0] = 0; j[0] < count; j[0]++) {
                if (candidates[j[0]] == id)
                    break;
            }
            if (j[0] < count)
                continue;
            int k;
            for (k = 0; k < m_retargetEntryCount; k++) {
                if (m_retargetEntries[k].m_targetId == id)
                    break;
            }
            if (k < m_retargetEntryCount)
                continue;

            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(id);
            if (object == NULL || object->getUnitAI() == NULL || object->m_state > 2
                || m_object->m_owner->isAllyOf(object->m_owner) == 1 || object->m_carrier != NULL
                || canAttack(object) == 0)
                continue;
            if (m_object->m_master->m_masterType == 'F'
                && !((TRIBE_Combat_Object *)m_object)->blastSparesAllies(object))
                continue;
            if (list == 3 && canAttackNeutralClass(object->m_master->m_objectClass) == 0)
                continue;
            if (structures == 0) {
                short targetClass = object->m_master->m_objectClass;
                if (targetClass == 3 || targetClass == 0x1b || targetClass == 0x34 || targetClass == 0x27
                    || targetClass == 0x33 || targetClass == 0x36)
                    continue;
            }
            // A computer's unit leaves Gaia's objects alone but for a few
            // (relics, animals...).
            if (m_object->m_owner->isComputer() == 1 && object->m_owner->m_index == 0) {
                short master = object->m_master->m_id;
                if (master != 0x405 && master != 0x7e && master != 0x32c && master != 0x1e6 && master != 0x407
                    && master != 0x471 && master != 0x46f)
                    continue;
            }
            // And boats to boats, but for class 0x34 and master 0x52.
            if (m_object->m_owner->isComputer() == 1 && m_object->m_master->m_objectClass != 0x34
                && m_object->m_master->m_id != 0x52) {
                short targetClass = object->m_master->m_objectClass;
                if ((targetClass == 0x15 || targetClass == 2 || targetClass == 0x14 || targetClass == 0x16
                     || targetClass == 0x35)
                    && !isBoat)
                    continue;
            }

            float distance = m_object->distance_to(object);
            if (m_object->getMinRange() > distance)
                continue;
            if (distance > m_object->getMaxRange() && m_object->getSpeed() == 0.0f)
                continue;
            if (!canMove && distance > maxRange)
                continue;
            if (range > 0.0f && distance > range)
                continue;
            if (distance > searchRange)
                continue;
            short targetClass = object->m_master->m_objectClass;
            int category = getAttackCategory(object->m_master->m_id, targetClass);
            if (forcedCategory != -1 && category != forcedCategory)
                continue;
            if (targetClass == 0x27) {
                if (gateDistance < 0.0f || gateDistance > distance) {
                    gate = object->m_id;
                    gateDistance = distance;
                }
                if (!canAttackWalls)
                    continue;
            } else if (targetClass == 0x1b) {
                if (wallDistance < 0.0f || wallDistance > distance) {
                    wall = object->m_id;
                    wallDistance = distance;
                }
                if (!canAttackWalls)
                    continue;
            } else {
                found = true;
            }
            statistics.add(m_object, object, distance, category);
        }
    } while (list-- > lastList);

    if (canAttackWalls && !found && gate != -1)
        return gate;
    if (statistics.m_count <= 0)
        return canAttackWalls ? wall : -1;
    if (statistics.m_count == 1 && statistics.m_entries[0].m_id == m_currentTarget)
        return m_currentTarget;

    WorldPlayerBase *owner = m_object->m_owner;
    statistics.computeTotals(weights, owner->m_localTargetingMode, owner->m_targetingFactorScalar, 0);
    short master = m_object->m_master->m_id;
    statistics.sort(m_object, master != 0x23, 0);

    // The current target kept while few move, unless it does not fight
    // and others do.
    char tried = 0;
    if (statistics.m_movingCount < 5 && target != NULL
        && ((target->getSpeed() < 1e-07f && statistics.m_movingCount == 0) || target->getSpeed() > 0.0f)
        && idleCheck == 0) {
        if (!(target->getTotalAttack() > 0.0f)
            && (target->getUnitAI() == NULL || target->getUnitAI()->canConvert(m_object->m_id, 1) != 1)
            && statistics.m_threatCount > 0)
            goto best;
        if (checkPathing == 0)
            return target->m_id;
        if (m_object->canReachObject(target->m_id, m_object->getMaxRange(), 0, -1, -1, 0) == 1)
            return target->m_id;
        tried = 1;
    }

best:
    // The first three that move (any, while none moves; any for master
    // 0x23) and that it reaches from where it is.
    for (int i = 0; i < statistics.m_count; i++) {
        if (i >= 3)
            break;
        UnitAITargetCandidate &entry = statistics.m_entries[statistics.m_order[i]];
        int id = entry.m_id;
        if (entry.m_moves != 0 || statistics.m_movingCount <= 0 || master == 0x23) {
            if (m_object->canShortPathToObject(id, m_object->getMaxRange(), 0) == 1)
                return id;
        }
    }

    // Many moving: the closest of them.
    int closestMoving = -1;
    if (idleCheck == 0 && statistics.m_movingCount > 5) {
        closestMoving = statistics.m_closestMovingId;
        if (checkPathing == 0)
            return closestMoving;
        if (m_object->canReachObject(statistics.m_closestMovingId, m_object->getMaxRange(), 0, -1, -1, tried) == 1)
            return statistics.m_closestMovingId;
        tried = 1;
    }

    int first = statistics.m_entries[statistics.m_order[0]].m_id;
    if (attackWorkState == 1 && first == m_currentTarget)
        return m_currentTarget;
    if (checkPathing == 0)
        return first;
    // The first three it can reach; each one it cannot is given up for a
    // while (5 seconds for one that moves, 10 for one that does not).
    for (int i = 0; i < statistics.m_count; i++) {
        if (i >= 3)
            break;
        int id = statistics.m_entries[statistics.m_order[i]].m_id;
        if (id != closestMoving) {
            if (m_object->canReachObject(id, m_object->getMaxRange(), 0, -1, -1, tried) == 1)
                return id;
        }
        int delay = statistics.m_entries[statistics.m_order[i]].m_moves != 0 ? 5000 : 10000;
        addRetargetEntry(id, delay + g_game->world->m_worldTime);
        tried = 1;
    }
    return canAttackWalls ? wall : -1;
}

// 0x4da200
int UnitAIModule::build(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x25a) {
        if (m_object->buildObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x25a);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4da2b0
float UnitAIModule::getAttackSearchRange()
{
    int difficulty = m_object->m_owner->m_world->getGameOptions()->getDifficulty().pointer->m_id;
    if (m_object->m_owner->isComputer() == 0 || difficulty < 3)
        return m_object->m_master->m_lineOfSight * 2.0f;
    int percentage = 100;
    bool modes = g_game->getGameOptions().pointer->isScenarioMode();
    if (modes) {
        if (difficulty == 3)
            percentage = m_object->m_owner->m_easierReactionPercentage;
        else if (difficulty == 4)
            percentage = m_object->m_owner->m_easiestReactionPercentage;
        if (percentage != 100 && percentage > 100)
            percentage = 100;
        if (percentage < 0)
            percentage = 0;
    } else if (difficulty == 3) {
        percentage = 75;
    } else if (difficulty == 4) {
        percentage = 50;
    }
    float result = (float)percentage * m_object->m_master->m_lineOfSight / 100.0f;
    if (result < 1.0f)
        return 1.0f;
    return result;
}

// 0x4da470
// Same 0.87: the scores, their tests and stores are the executable's in its
// order; it walks the candidates with a pointer to their +0x1c (this build
// to their +0x14), keeps 10 in a register and stores the distance's score
// through a pointer both ways join on (two attempts; layout only).
void UnitAITargetStatistics::computeTotals(float *categoryWeights, int targetingMode, int targetingScalar, int unused)
{
    float timeToKillRange = m_maxTimeToKill - m_minTimeToKill;
    float distanceRange = m_maxDistance - m_minDistance;
    float movingTimeToKillRange = m_maxMovingTimeToKill - m_minMovingTimeToKill;
    float movingDistanceRange = m_maxMovingDistance - m_minMovingDistance;
    UnitAITargetCandidate *entry = m_entries;
    for (int i = 0; i < m_count; i++, entry++) {
        float factor;
        if (targetingMode == 1)
            factor = (float)targetingScalar * 0.01f;
        else
            factor = 1.0f;
        float score = factor * 10.0f;
        if (entry->m_moves == 1) {
            if (!(movingTimeToKillRange < 1e-07f))
                score = score - (entry->m_timeToKill - m_minMovingTimeToKill) / movingTimeToKillRange * score;
            entry->m_timeToKillScore = score;
            score = 75.0f;
            if (!(movingDistanceRange < 1e-07f))
                score = 75.0f - (entry->m_distance - m_minMovingDistance) / movingDistanceRange * 75.0f;
        } else {
            if (!(timeToKillRange < 1e-07f))
                score = score - (entry->m_timeToKill - m_minTimeToKill) / timeToKillRange * score;
            entry->m_timeToKillScore = score;
            if (distanceRange < 1e-07f)
                score = 75.0f;
            else
                score = 75.0f - (entry->m_distance - m_minDistance) / distanceRange * 75.0f;
        }
        entry->m_distanceScore = score;
        if (entry->m_attackCategory != -1)
            entry->m_categoryScore = categoryWeights[entry->m_attackCategory] * 10.0f;
        else
            entry->m_categoryScore = 0.0f;
        entry->m_total = entry->m_timeToKillScore + entry->m_distanceScore + entry->m_categoryScore
                        + entry->m_currentTargetScore;
        if (targetingMode == 2) {
            float share = (float)targetingScalar * 0.01f;
            RGE_Static_Object *object = g_game->world->getObject(entry->m_id);
            if (object != NULL) {
                short armor;
                short unk;
                ((TRIBE_Combat_Object *)object)->getPierceArmor(&armor, &unk);
                if (armor >= 100)
                    entry->m_total = entry->m_total * share;
            }
        }
    }
}

// 0x4da6d0
int UnitAIModule::canPursue(int target)
{
    if (g_game->world->getObject(target) == NULL && target != -1)
        return 0;
    if (m_object->m_unitGroupId != -1) {
        BUnitGroup *group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
        if (group != NULL) {
            if (group->canUnitsActAlone(1) == 0)
                return 0;
            if (group->m_isInFormation == 0)
                return 1;
            return group->canUnitGoForTarget(m_object->m_id, target);
        }
    }
    if (m_order == -1 && m_state != 0 && m_state != 1)
        return 0;
    return 1;
}

// 0x4da770
int UnitAIModule::findClosestAttacker(float *distance)
{
    int closest = -1;
    float closestDistance = 0.0f;
    for (int i = 0; i < m_attackers.m_count; i++) {
        RGE_Static_Object *attacker = m_object->m_owner->m_world->getObject(m_attackers[i]);
        if (attacker != NULL) {
            float d = m_object->distance_to(attacker);
            if (closest == -1 || d < closestDistance) {
                closest = m_attackers[i];
                closestDistance = d;
            }
        }
    }
    if (distance != NULL)
        *distance = closestDistance;
    return closest;
}

// 0x4da840
int UnitAIModule::findNearestObject(int objectClass, int relation, int state, int type, int maxUnk0x54, int *distance)
{
    search(m_object->m_x, m_object->m_y, 1, 0);
    int best = -1;
    float bestDistance = -1.0f;
    int playersSeen[9] = {0};
    for (int list = 0; list <= 4; list++) {
        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
            playersSeen[g_foundObjects[list][i].m_player] = 1;
            if (m_object->m_id == g_foundObjects[list][i].m_id)
                continue;
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(g_foundObjects[list][i].m_id);
            if (object == NULL || object->m_state >= 7)
                continue;
            if (relation == 0) {
                if (list != 2 && list != 1)
                    continue;
            } else if (relation == 2) {
                if (list != 4)
                    continue;
            } else if (relation == 3) {
                if (list != 1)
                    continue;
            } else if (relation == 1) {
                if (list != 3)
                    continue;
            }
            if (objectClass != -1 && object->m_master->m_objectClass != objectClass)
                continue;
            if (type != -1 && object->m_master->m_id != type)
                continue;
            if (state != -1 && object->m_state != state)
                continue;
            if (maxUnk0x54 != -1 && object->m_workerCount >= maxUnk0x54)
                continue;
            if (state == 0 && (object->m_master->m_id == 50 || object->m_master->m_id == 0x4a3)
                && object->m_workerCount > 0)
                continue;
            if (objectClass == 0x3a) {
                if (m_object->m_owner != object->m_owner && object->m_state == 2)
                    continue;
                if (object->getActionTargetX() != -1.0f && object->getActionTypeIfAny() == 0x6b)
                    continue;
                if (m_object->canReachObject(object->m_id, 0, 0, -1, -1, 0) == 0)
                    continue;
            }
            if (m_object->m_master->m_objectClass == 10
                && (object->m_master->m_id == 0x2ef || object->m_master->m_id == 0x2f0
                    || object->m_master->m_id == 0x1b8))
                continue;
            if (best == -1 || (float)g_foundObjects[list][i].m_size < bestDistance) {
                best = g_foundObjects[list][i].m_id;
                bestDistance = (float)g_foundObjects[list][i].m_size;
            }
        }
    }
    g_playersSeenCount = 0;
    for (int player = 1; player < 9; player++) {
        if (playersSeen[player] == 1)
            g_playersSeenCount++;
    }
    if (distance != NULL)
        *distance = (int)bestDistance;
    return best;
}

// 0x4dab80
int UnitAIModule::findResource(int kind, int target, int maxValue, int *distance)
{
    // The passes: 0 around the target with the value, 1 around it without,
    // 2 around the unit with, 3 around it without.
    int pass = 2;
    RGE_Static_Object *origin = m_object;
    RGE_Static_Object *targetObject = m_object->m_owner->m_world->getObject(target);
    if (target != -1 && targetObject != NULL && targetObject->getOwnZone() == m_object->getOwnZone()) {
        pass = 0;
        origin = targetObject;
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
    g_obstructionManager->m_pather->resetBounds();
    while (pass <= 3) {
        if (count >= 100 || tried >= 100)
            break;
        while (tried < 100) {
            UnitManagerEntry *entry = m_object->m_owner->m_visibleResources->findNearest(
                (int)origin->m_x, (int)origin->m_y, (unsigned short)origin->getOwnZone(), kind, seen, count);
            if (entry == NULL)
                break;
            RGE_Static_Object *object = getObject(entry->m_id);
            if (object != NULL) {
                RGE_Static_Object *unit = m_object;
                if (unit == origin && (float)entry->m_size > unit->m_master->m_lineOfSight + 5.0f)
                    break;
                if (targetObject != NULL && targetObject == origin
                    && (float)entry->m_size > targetObject->m_master->m_lineOfSight + 10.0f)
                    break;
                if (unit->m_state >= 2 && (maxValue == -1 || (pass != 0 && pass != 2) || object->m_workerCount < maxValue)) {
                    if (unit->canReachObject(entry->m_id, 0.0f, 0, -1, -1, 0) == 1) {
                        if (distance != NULL)
                            *distance = entry->m_size;
                        return entry->m_id;
                    }
                    g_obstructionManager->m_pather->resetBounds();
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
    return -1;
}

// 0x4dae70
int UnitAIModule::closestUndiscoveredTile(int *x, int *y, int notRecent)
{
    if (m_order == 0x2c1 && m_targetX != -1.0f && m_targetY != -1.0f)
        return 0;
    RGE_Static_Object *object = m_object;
    int best = -1;
    float objectX = object->m_x;
    float objectY = object->m_y;
    int tileX = (int)objectX;
    int tileY = (int)objectY;
    int range = (int)object->m_master->m_lineOfSight + 3;
    int left = (int)(objectX - (float)range);
    int right = (int)((float)range + objectX);
    int top = (int)(objectY - (float)range);
    int bottom = (int)((float)range + objectY);
    if (m_order == 0x2da) {
        left = (int)m_targetX - 7;
        right = (int)m_targetX + 7;
        top = (int)m_targetY - 7;
        bottom = (int)m_targetY + 7;
    }
    RGE_Visible_Map *visible = object->m_owner->m_visibleMap;
    RGE_Map *map = object->m_owner->m_world->m_map;
    if (left < 0)
        left = 0;
    if (right > map->m_width - 1)
        right = map->m_width - 1;
    if (bottom > map->m_height - 1)
        bottom = map->m_height - 1;
    int noise = debug_rand(__FILE__, 3809) % 3;
    unsigned char zone = (unsigned char)m_object->getOwnZone();
    if (top < 0)
        top = 0;
    for (int j = top; j <= bottom; j++) {
        for (int i = left; i <= right; i++) {
            if (getTileVisibility(visible, i, j) != 0 || (unsigned short)m_object->getZone(i, j) != zone
                || m_object->vfunc_78((float)i, (float)j) == 0 || (notRecent != 0 && isRecentPlace(i, j) != 0))
                continue;
            int distance = (j - tileY) * (j - tileY) + (i - tileX) * (i - tileX);
            if (m_targetX != -1.0f)
                distance += (i - (int)m_targetX) * (i - (int)m_targetX) + (j - (int)m_targetY) * (j - (int)m_targetY);
            if (best == -1 || noise + best > distance) {
                *x = i;
                *y = j;
                best = distance;
            }
        }
    }
    if (best == -1)
        return 0;
    TilePoint tile;
    tile.m_x = *x;
    tile.m_y = *y;
    tile.m_z = (int)m_object->m_z;
    return m_object->canReachTile(tile, m_object->m_master->m_lineOfSight - 1.0f, -1, 0, -1, -1, 0);
}

// 0x4db140
template
bool ManagedArray<int>::containsValue(int value);

// 0x4db170
int UnitAIModule::getAttackCategory(int masterId, int objectClass)
{
    switch (objectClass) {
    case 0:
    case 0x17:
    case 0x1a:
    case 0x24:
    case 0x2c:
        if (masterId != 7 && masterId != 6)
            return 3;
        return 4;
    case 2:
    case 0x15:
        return 0xb;
    case 3:
    case 0x1b:
    case 0x27:
    case 0x31:
    case 0x33:
    case 0x34:
    case 0x36:
        return 0;
    case 4:
    case 0x13:
    case 0x3a:
    case 0x3b:
        return 7;
    case 6:
    case 0xc:
    case 0x18:
    case 0x23:
    case 0x2d:
    case 0x2f:
    case 0x32:
    case 0x38:
    case 0x39:
        return 1;
    case 0xd:
    case 0x37:
        if (masterId != 0x23 && masterId != 0x1a6 && masterId != 0x224)
            return 6;
        return 5;
    case 0x11:
    case 0x12:
    case 0x2b:
        return 8;
    case 0x14:
    case 0x3e:
        return 10;
    case 0x16:
    case 0x35:
        return 9;
    case 0x1c:
    case 0x2e:
        return 2;
    default:
        return -1;
    }
}

// 0x4db280
int UnitAIModule::convert(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x25c) {
        if (m_object->convertObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x25c);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4db330
int UnitAIModule::getOrder()
{
    return m_order;
}

// 0x4db340
int UnitAIModule::getCurrentTarget()
{
    return m_currentTarget;
}

// 0x4db350
int UnitAIModule::getCurrentTargetType()
{
    return m_currentTargetType;
}

// 0x4db930
int UnitAIModule::getOwnQueuedTarget()
{
    for (int i = 0; i < m_orderQueueSize; i++) {
        UnitAIOrderEvent *order = &m_orderQueue[i];
        if (order->m_target >= 0 && order->m_player == m_object->m_id)
            return order->m_target;
    }
    return -1;
}

// 0x4db360
int UnitAIModule::defendObject(int target, float range, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
        if (object != NULL) {
            setCurrentAction(0x259);
            setCurrentTargetAt(target, object->m_x, object->m_y, object->m_z);
            m_defendTarget = target;
            m_desiredTargetDistance = range;
            return 1;
        }
    }
    return 0;
}

// 0x4db3f0
int UnitAIModule::defendPlace(float x, float y, float range, int unk)
{
    if (unk == 0 && m_currentAction != -1)
        return 0;
    setCurrentAction(0x259);
    setCurrentTargetAt(-1, x, y, m_object->m_z);
    m_defendTarget = -1;
    m_desiredTargetDistance = range;
    return 1;
}

// 0x4db4e0
int UnitAIModule::enter(int target, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->enterObject(target, unk) == 1) {
            setCurrentAction(0x269);
            setCurrentTargetAt(target, -1.0f, -1.0f, -1.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4db550
int UnitAIModule::evasiveMoveTo(float x, float y, float z, int unk)
{
    if (unk == 0 && m_currentAction != -1)
        return 0;
    // The place kept on the map, and moved by up to 3 tiles each way at
    // random (5 tries at most) until the object accepts it (slot 78).
    if (x < 0.0f)
        x = 0.0f;
    else if (x >= (float)m_object->m_owner->m_world->m_map->m_width)
        x = (float)m_object->m_owner->m_world->m_map->m_width - 1.0f;
    if (y < 0.0f)
        y = 0.0f;
    else if (y >= (float)m_object->m_owner->m_world->m_map->m_height)
        y = (float)m_object->m_owner->m_world->m_map->m_height - 1.0f;
    for (int i = 0; i < 5; i++) {
        if (m_object->vfunc_78(x, y) == 1)
            break;
        if (debug_rand(__FILE__, 4548) % 2)
            x += (float)(debug_rand(__FILE__, 4549) % 4);
        else
            x -= (float)(debug_rand(__FILE__, 4551) % 4);
        if (debug_rand(__FILE__, 4552) % 2)
            y += (float)(debug_rand(__FILE__, 4553) % 4);
        else
            y -= (float)(debug_rand(__FILE__, 4555) % 4);
        if (x < 0.0f)
            x = 0.0f;
        else if (x >= (float)m_object->m_owner->m_world->m_map->m_width)
            x = (float)m_object->m_owner->m_world->m_map->m_width - 1.0f;
        if (y < 0.0f)
            y = 0.0f;
        else if (y >= (float)m_object->m_owner->m_world->m_map->m_height)
            y = (float)m_object->m_owner->m_world->m_map->m_height - 1.0f;
    }
    if (m_object->moveToPlace(x, y, z, 0.0f, unk, 0) == 1) {
        setCurrentAction(0x262);
        setCurrentTargetAt(-1, x, y, z);
        return 1;
    }
    return 0;
}

// 0x4db830
int UnitAIModule::explore(int x, int y, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->exploreToward(x, y, unk) == 1) {
            setCurrentAction(0x25d);
            setCurrentTargetAt(-1, (float)x, (float)y, 1.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4db8b0
int UnitAIModule::vfunc_46(int x, int y, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->exploreToward(x, y, unk) == 1) {
            setCurrentAction(0x26f);
            setCurrentTargetAt(-1, (float)x, (float)y, 1.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4db980
int UnitAIModule::follow(int target, float range, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
        if (object != NULL) {
            setCurrentAction(0x264);
            setCurrentTargetAt(target, object->m_x, object->m_y, object->m_z);
            m_desiredTargetDistance = range;
            if (m_object->distance_squared_to(object) > m_desiredTargetDistance * m_desiredTargetDistance)
                moveToObjectInRange(m_currentTarget, m_desiredTargetDistance, 1);
            return 1;
        }
    }
    return 0;
}

// 0x4dba40
int UnitAIModule::gather(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x261) {
        if (m_object->gatherObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x261);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dbaf0
int UnitAIModule::isPatrolPathLinear()
{
    if (m_patrolPath != NULL && ((unsigned char)((unsigned int)m_patrolPath->m_flags >> 1) & 1) != 0)
        return 1;
    return 0;
}

// 0x4dbb10
int UnitAIModule::hasQueuedOrder(int kind)
{
    for (int i = 0; i < m_orderQueueSize; i++) {
        if (m_orderQueue[i].m_kind == kind)
            return 1;
    }
    return 0;
}

// 0x4dbb50
int UnitAIModule::hasPatrolPath()
{
    return m_patrolPath != NULL;
}

// 0x4dbb60
int UnitAIModule::heal(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x25b) {
        if (m_object->healObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x25b);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dbc10
int UnitAIModule::hunt(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x265) {
        stopActing(1);
        if (m_object->huntObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x265);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dbcc0
int UnitAIModule::isTargetClass(int objectClass)
{
    for (int i = 0; i < m_targetClassCount; i++) {
        if (m_targetClasses[i] == objectClass)
            return 1;
    }
    return 0;
}

// 0x4dbd00
int UnitAIModule::vfunc_9(int objectClass)
{
    if (objectClass == 7 || objectClass == 9 || objectClass == 10 || objectClass == 15 || objectClass == 8
        || objectClass == 0x20)
        return 1;
    return 0;
}

// 0x4dbd40
int UnitAIModule::isRecentPlace(int x, int y)
{
    for (int i = 0; i < m_recentPlaceIndex; i++) {
        if (m_recentPlaces[i].m_x == (float)x && m_recentPlaces[i].m_y == (float)y)
            return 1;
    }
    return 0;
}

// 0x4dbda0
int UnitAIModule::vfunc_40(float x, float y, float z, int anyTile, int unk)
{
    if (unk == 0 && m_currentAction != -1)
        return 0;
    RGE_Static_Object *object = m_object;
    if (x < 0.0f)
        x = 0.0f;
    else if (x >= (float)object->m_owner->m_world->m_map->m_width)
        x = (float)object->m_owner->m_world->m_map->m_width - 1.0f;
    if (y < 0.0f)
        y = 0.0f;
    else if (y >= (float)object->m_owner->m_world->m_map->m_height)
        y = (float)object->m_owner->m_world->m_map->m_height - 1.0f;
    int height = (int)object->m_z;
    TilePoint tile;
    tile.m_x = (int)x;
    tile.m_y = (int)y;
    tile.m_z = height;
    if (object->canReachTile(tile, 0.0f, -1, 0, -1, -1, 0) == 0) {
        // The place cannot be reached: the tiles 2 away around it tried in
        // turn (a square, from its lower left corner); without `anyTile`
        // only those no nearer the unit than the place, the next one
        // skipped after a nearer one.
        RGE_Static_Object *unit = m_object;
        float dx = (float)fabs(x - unit->m_x);
        float dy = (float)fabs(y - unit->m_y);
        float gapX = dx - unit->m_master->m_radiusX;
        float gapY = dy - unit->m_master->m_radiusY;
        if (gapX < 0.0f)
            gapX = 0.0f;
        if (gapY < 0.0f)
            gapY = 0.0f;
        float placeDistance = gapY * gapY + gapX * gapX;
        unsigned int i = 0;
        for (;;) {
            switch (i) {
            case 0:
                tile.m_x -= 2;
                tile.m_y -= 2;
                break;
            case 1:
            case 2:
                tile.m_x += 2;
                break;
            case 3:
            case 4:
                tile.m_y += 2;
                break;
            case 5:
            case 6:
                tile.m_x -= 2;
                break;
            case 7:
                tile.m_y -= 2;
                break;
            }
            if (tile.m_x < 0)
                tile.m_x = 0;
            else if (tile.m_x >= m_object->m_owner->m_world->m_map->m_width)
                tile.m_x = m_object->m_owner->m_world->m_map->m_width - 1;
            if (tile.m_y < 0)
                tile.m_y = 0;
            else if (tile.m_y >= m_object->m_owner->m_world->m_map->m_height)
                tile.m_y = m_object->m_owner->m_world->m_map->m_height - 1;
            if (anyTile == 0) {
                RGE_Static_Object *unit = m_object;
                float tileDx = (float)fabs((float)tile.m_x + 0.5f - unit->m_x);
                float tileDy = (float)fabs((float)tile.m_y + 0.5f - unit->m_y);
                float tileGapX = tileDx - unit->m_master->m_radiusX;
                float tileGapY = tileDy - unit->m_master->m_radiusY;
                if (tileGapX < 0.0f)
                    tileGapX = 0.0f;
                if (tileGapY < 0.0f)
                    tileGapY = 0.0f;
                if (placeDistance > tileGapY * tileGapY + tileGapX * tileGapX) {
                    // TODO(decomp): the tile after a nearer one is skipped
                    // too (the counter goes up twice).
                    i++;
                    goto next;
                }
            }
            if (m_object->canReachTile(tile, 0.0f, -1, 0, -1, -1, 0) == 1)
                break;
        next:
            i++;
            if (i > 7)
                return 0;
        }
    }
    if (m_object->moveToPlace((float)tile.m_x + 0.5f, (float)tile.m_y + 0.5f, z, 0.0f, unk, 0) != 1)
        return 0;
    setCurrentAction(0x262);
    setCurrentTargetAt(-1, x, y, z);
    return 1;
}

// 0x4dc140
int UnitAIModule::getLastTargetType()
{
    return m_lastTargetType;
}

// Where the unit AI's log lines went in a build with debugging output:
// nothing in this one (the line is made and let go).
static inline void unitAIDebugOutput(const String &line)
{
}

// 0x4dc150
// Slot 2, the load: what slot 1 (the save) writes, in its order. The
// queues' events are queued anew (the orders at the end), the attackers
// added once, the patrol path made and read when one was saved, the order
// history emptied and read entry by entry (in the save's order, each put at
// the end). Older saved games: to 10.48 no order history, to 10.5 no
// target category in it (-1) and no last retarget time (0), to 11.04 the
// retarget timer drawn again (1000), to 11.05 no retarget entries, to
// 11.14 no best unit to attack (-1), to 11.44 no +0x198 (0), to 11.94 no
// time since the last search (0).
Result UnitAIModule::load(Stream *stream)
{
    RESULT_CHECK_ELSE(stream->Read(&m_mood, 4));
    RESULT_CHECK(stream->Read(&m_order, 4));
    RESULT_CHECK(stream->Read(&m_orderPriority, 4));
    RESULT_CHECK(stream->Read(&m_currentAction, 4));
    RESULT_CHECK(stream->Read(&m_currentTarget, 4));
    RESULT_CHECK(stream->Read(&m_currentTargetType, 4));
    RESULT_CHECK(stream->Read(&m_targetX, 4));
    RESULT_CHECK(stream->Read(&m_targetY, 4));
    RESULT_CHECK(stream->Read(&m_targetZ, 4));
    RESULT_CHECK(stream->Read(&m_desiredTargetDistance, 4));
    RESULT_CHECK(stream->Read(&m_lastAction, 4));
    RESULT_CHECK(stream->Read(&m_lastOrder, 4));
    RESULT_CHECK(stream->Read(&m_lastTarget, 4));
    RESULT_CHECK(stream->Read(&m_lastTargetType, 4));
    RESULT_CHECK(stream->Read(&m_lastUpdateTime, 4));
    RESULT_CHECK(stream->Read(&m_idleTimer, 4));
    RESULT_CHECK(stream->Read(&m_idleTimeout, 4));
    RESULT_CHECK(stream->Read(&m_adjustedIdleTimeout, 4));
    RESULT_CHECK(stream->Read(&m_secondaryTimer, 4));
    RESULT_CHECK(stream->Read(&m_lookAroundTimer, 4));
    RESULT_CHECK(stream->Read(&m_lookAroundTimeout, 4));
    RESULT_CHECK(stream->Read(&m_defendTarget, 4));
    RESULT_CHECK(stream->Read(&m_defenseBuffer, 4));
    RESULT_CHECK(stream->Read(&m_lastWorldX, 0x10));
    int orderCount;
    RESULT_CHECK(stream->Read(&orderCount, 4));
    for (int i = 0; i < orderCount; i++) {
        UnitAIOrderEvent order;
        RESULT_CHECK(stream->Read(&order, 0x24));
        addOrder(order, 0);
    }
    int notifyCount;
    RESULT_CHECK(stream->Read(&notifyCount, 4));
    for (int i = 0; i < notifyCount; i++) {
        UnitAINotifyEvent notify;
        RESULT_CHECK(stream->Read(&notify, 0x18));
        addNotify(notify);
    }
    int attackerCount;
    RESULT_CHECK(stream->Read(&attackerCount, 4));
    for (int i = 0; i < attackerCount; i++) {
        int attacker;
        RESULT_CHECK(stream->Read(&attacker, 4));
        m_attackers.add(attacker);
    }
    RESULT_CHECK(stream->Read(&m_stopAfterTargetKilled, 1));
    RESULT_CHECK(stream->Read(&m_state, 1));
    RESULT_CHECK(stream->Read(&m_stateX, 4));
    RESULT_CHECK(stream->Read(&m_stateY, 4));
    RESULT_CHECK(stream->Read(&m_timeSinceEnemySighting, 4));
    RESULT_CHECK(stream->Read(&m_alertMode, 1));
    RESULT_CHECK(stream->Read(&m_alertModeObject, 4));
    int hasPath = 0;
    RESULT_CHECK(stream->Read(&hasPath, 4));
    if (hasPath == 1) {
        m_patrolPath = new UnitPath(-1);
        if (m_patrolPath != NULL)
            RESULT_CHECK(m_patrolPath->load(stream));
    }
    RESULT_CHECK(stream->Read(&m_patrolWaypoint, 4));
    clearOrderHistory();
    if (g_readVersion >= 10.48f) {
        int historyCount;
        RESULT_CHECK(stream->Read(&historyCount, 4));
        for (int i = 0; i < historyCount; i++) {
            UnitAIOrderHistoryEntry *entry = new UnitAIOrderHistoryEntry;
            if (entry != NULL) {
                RESULT_CHECK(stream->Read(&entry->m_order, 4));
                RESULT_CHECK(stream->Read(&entry->m_action, 4));
                RESULT_CHECK(stream->Read(&entry->m_time, 4));
                RESULT_CHECK(stream->Read(&entry->m_x, 0xc));
                RESULT_CHECK(stream->Read(&entry->m_targetId, 4));
                if (g_readVersion >= 10.5f) {
                    RESULT_CHECK(stream->Read(&entry->m_targetCategory, 4));
                } else
                    entry->m_targetCategory = -1;
                RESULT_CHECK(stream->Read(&entry->m_targetX, 0xc));
                appendOrderHistory(entry);
            }
        }
    }
    if (g_readVersion >= 10.5f) {
        RESULT_CHECK(stream->Read(&m_lastRetargetTime, 4));
    } else
        m_lastRetargetTime = 0;
    if (g_readVersion >= 11.04f) {
        RESULT_CHECK(stream->Read(&m_randomizedRetargetTimer, 4));
    } else
        setRandomizedRetargetTimer(1000);
    if (g_readVersion >= 11.05f) {
        int entryCount;
        RESULT_CHECK(stream->Read(&entryCount, 4));
        for (int i = 0; i < entryCount; i++) {
            int target;
            unsigned int timeout;
            RESULT_CHECK(stream->Read(&target, 4));
            RESULT_CHECK(stream->Read(&timeout, 4));
            addRetargetEntry(target, timeout);
        }
    }
    if (g_readVersion >= 11.14f) {
        RESULT_CHECK(stream->Read(&m_bestUnitToAttack, 4));
    } else
        m_bestUnitToAttack = -1;
    if (g_readVersion >= 11.44f) {
        RESULT_CHECK(stream->Read(&m_formationType, 1));
    } else
        m_formationType = 0;
    if (g_readVersion >= 11.94f) {
        RESULT_CHECK(stream->Read(&m_timeSinceLastSearch, 4));
    } else
        m_timeSinceLastSearch = 0;
    return Result("", 0);
}

// 0x4dd4f0
// (exact with the text a named String: 0.901 as a
// temporary in the call.)
// The line is formatted (vsprintf, 1 KB) and handed to its object's slot
// 92 (empty in this build); the "%s\n" text made of it after is let go
// unused (what read it is not in this build).
void UnitAIModule::logDebug(const char *format, ...)
{
    if (m_object != NULL) {
        char text[1024];
        va_list arguments;
        va_start(arguments, format);
        vsprintf(text, format, arguments);
        m_object->logUnitAIDebug(text);
        String line("%s\n", text);
        unitAIDebugOutput(line);
    }
}

// 0x4dd600
void UnitAIModule::lookAround()
{
    search(m_object->m_x, m_object->m_y, 1, 0);
    int seed = debug_rand(__FILE__, 5202);
    g_syncLogger->FUN_0076dca0(0, "ai::lookAround", __FILE__, 5203);
    int id = m_object->m_id;
    int player = m_object->m_owner->m_index;
    BaseWorld *world = m_object->m_owner->m_world;
    for (int i = 0; i < g_foundObjectCounts[0]; i++) {
        RGE_Static_Object *object = world->getObject(g_foundObjects[0][i].m_id);
        if (object != NULL && object->m_master->m_objectClass != 0xf)
            m_object->m_owner->notify(id, player, 0x20d, object->m_id, 0, 0);
    }
    int last = m_object->m_owner->isComputer() ? 2 : 3;
    for (int list = 4; list >= last; list--) {
        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
            RGE_Static_Object *object = world->getObject(g_foundObjects[list][i].m_id);
            if (object != NULL && object->m_state <= 2)
                m_object->m_owner->notify(id, player, 0x20d, object->m_id, 0, 0);
        }
    }
    g_syncLogger->FUN_0076dca0(1, "ai::lookAround", __FILE__, 5255);
    debug_srand(__FILE__, 5256, seed);
    m_lookAroundTimer = 0;
    m_lookAroundTimeout = debug_rand(__FILE__, 5261) % 1000 + 4000;
}

// 0x4dd7d0
RGE_Static_Object *UnitAIModule::getObject(int id)
{
    if (m_object != NULL && m_object->m_owner != NULL && m_object->m_owner->m_world != NULL)
        return m_object->m_owner->m_world->getObject(id);
    return NULL;
}

// 0x4dd800
// Same 0.920 (two attempts): the calls, their arguments, the tests and the
// stores are the executable's in order; the rest is frame slots (`this`
// and the counter swapped) and where the loop's join keeps the best.
// 0.963 with `best` declared before the search
// (declup; constant-initialised, no earlier use of the name).
int UnitAIModule::findMostDangerousEnemy(float *damage)
{
    int best = -1;
    search(m_object->m_x, m_object->m_y, 1, 0);
    float bestDamage = 0.0f;
    for (int i = 0; i < g_foundObjectCounts[4]; i++) {
        RGE_Static_Object *object = getObject(g_foundObjects[4][i].m_id);
        if (object == NULL)
            continue;
        RGE_Master_Combat_Object *master = (RGE_Master_Combat_Object *)object->m_master;
        float hurt = m_object->calculateDamage(master->m_attackCount, master->m_attacks, m_object->getAttackFactor(object),
                                        object->m_owner, object);
        if (best == -1 || hurt > bestDamage) {
            best = g_foundObjects[4][i].m_id;
            bestDamage = hurt;
        }
    }
    if (damage != NULL)
        *damage = bestDamage;
    return best;
}

// 0x4dd900
int UnitAIModule::moveToObject(int target, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->moveToObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x262);
            setCurrentTargetAt(target, object != NULL ? object->m_x : 0.0f, object != NULL ? object->m_y : 0.0f,
                               object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dd9a0
int UnitAIModule::moveToObjectInRange(int target, float range, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->moveToObjectWithin(target, range, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x262);
            setCurrentTargetAt(target, object != NULL ? object->m_x : 0.0f, object != NULL ? object->m_y : 0.0f,
                               object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dda50
int UnitAIModule::moveToPlace(float x, float y, float z, float range, int restart, int walk)
{
    if (restart != 0 || m_currentAction == -1) {
        if (m_object->moveToPlace(x, y, z, range, restart, walk) == 1) {
            setCurrentAction(0x262);
            setCurrentTargetAt(-1, x, y, z);
            return 1;
        }
    }
    return 0;
}

// 0x4ddb00
int UnitAIModule::queueNotify(int from, int to, int type, int param1, int param2, int param3)
{
    if (m_object->m_state != 2)
        return 0;
    if (type == 699) {
        if (!m_attackers.contains(from))
            return 0;
    } else if (type == 0x1fb) {
        if (param1 != m_currentAction)
            return 0;
    } else if (type == 0x1fa && param1 == 0x262 && m_currentAction != 0x262 && m_currentAction != 0x268) {
        return 1;
    }
    return addNotify(from, to, type, param1, param2, param3);
}

// 0x4ddbb0
int UnitAIModule::notifyPlayer(int from, int to, int type, int param1, int param2, int param3)
{
    m_object->m_owner->notify(from, to, type, param1, param2, param3);
    return 1;
}

// 0x4ddbe0
void UnitAIModule::notifyPlayerOfEvent(UnitAINotifyEvent *notify)
{
    notifyPlayer(notify->m_from, notify->m_to, notify->m_type, notify->m_param1, notify->m_param2, notify->m_param3);
}

// 0x4ddc00
void UnitAIModule::notifyGroupOfDamage(UnitAINotifyEvent *notify)
{
    if (m_object->m_unitGroupId != -1) {
        BUnitGroup *group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
        if (group != NULL) {
            switch (notify->m_type) {
            case 500:
            case 0x20f:
                group->onUnitDamaged(m_object->m_id, 0, notify->m_from, 0, 0);
            }
        }
    }
}

// 0x4ddc60
int UnitAIModule::order(int player, int kind, int target, int targetPlayer, float x, float y, float z, float range,
                        int isImmediate, int atFront, int priority)
{
    if (m_object->m_state > 2)
        return 0;
    if (isImmediate == 0) {
        addOrder(player, kind, target, targetPlayer, x, y, z, range, atFront, priority);
        return 1;
    }
    if (atFront == 1)
        addOrder(m_object->m_id, m_order, m_currentTarget, -1, m_targetX, m_targetY, m_targetZ,
                 m_desiredTargetDistance, 1, m_orderPriority);
    addOrder(player, kind, target, targetPlayer, x, y, z, range, 1, priority);
    if (kind != 0x2d9) {
        clearTarget();
        stopActing(1);
    }
    clearNotifies(0);
    processOrder(m_orderQueue, 0);
    return 1;
}

// 0x4ddd80
UnitAIOrderEvent *UnitAIModule::getQueuedOrder(int index)
{
    if (index >= 0 && index < m_orderQueueSize && m_orderQueue != NULL)
        return &m_orderQueue[index];
    return NULL;
}

// 0x4dddb0
int UnitAIModule::getOrderQueueSize()
{
    return m_orderQueueSize;
}

// 0x4dddc0
WorldPlayerBase *UnitAIModule::getPlayer()
{
    return m_object->m_owner;
}

// 0x4dddd0
int UnitAIModule::processIdle(int mayResumeOrder)
{
    if (mayResumeOrder == 1 && resumeLastOrder() == 8)
        return 6;
    if (m_state == 3) {
        search(m_object->m_x, m_object->m_y, 1, 0);
        return 5;
    }
    int best = bestUnitToAttack(m_object->getPositionVector(), 0.0f, 1, 1, NULL, 0, 1, 0);
    if (best != -1 && attack(best, 1) == 1) {
        m_isAutoAttack = 1;
        return 6;
    }
    return 5;
}

// 0x4dde90
int UnitAIModule::maintainOrder()
{
    int order = m_order;
    if (order == -1)
        order = m_currentAction != -1 ? m_currentAction + 100 : -1;
    switch (order) {
    // Defending: kept within its range of the target it defends (or of
    // its place), else on the target's attacker.
    case 0x2bd: {
        RGE_Static_Object *defended = NULL;
        if (m_defendTarget != -1) {
            defended = getObject(m_defendTarget);
            if (defended == NULL || !m_object->m_owner->isAllyOf(defended->m_owner))
                goto giveUp;
            if (m_targetX == -1.0f) {
                m_targetX = defended->m_x;
                m_targetY = defended->m_y;
            }
            if (defended->m_state > 2 && defended->m_owner->m_index != 0)
                goto giveUp;
        }
        if (m_currentAction == 600 || (m_currentAction == 0x262 && m_object->getActionTargetId() == m_defendTarget))
            break;
        float distance;
        if (m_defendTarget != -1) {
            m_targetX = defended->m_x;
            m_targetY = defended->m_y;
            m_targetZ = defended->m_z;
            distance = m_object->distance_squared_to(defended);
        } else {
            distance = m_object->distance_squared_to_place(m_targetX, m_targetY, m_object->m_z);
        }
        float range = m_desiredTargetDistance;
        if (distance > (range + 1.0f) * (range + 1.0f)) {
            if (m_defendTarget != -1) {
                if (m_object->canReachObject(m_defendTarget, range, 0, -1, -1, 0) == 1)
                    moveToObjectInRange(m_defendTarget, m_desiredTargetDistance, 1);
                return 10;
            }
            TilePoint tile;
            tile.m_x = (int)m_targetX;
            tile.m_y = (int)m_targetY;
            tile.m_z = -1;
            if (m_object->canReachTile(tile, range, -1, 0, -1, -1, 0) == 1)
                moveToPlace(m_targetX, m_targetY, m_targetZ, m_desiredTargetDistance, 1, 0);
            return 10;
        }
        if (defended != NULL && defended->getUnitAI() != NULL) {
            int attacker = defended->getUnitAI()->findClosestAttacker(NULL);
            if (attacker != -1) {
                attack(attacker, 1);
                return 10;
            }
            if (processIdle(0) == 6)
                return 10;
        }
        break;
    }
    // Following: after its target while it is seen, once it has moved
    // more than a tile.
    case 0x2c8: {
        RGE_Static_Object *target = getObject(m_currentTarget);
        if (target == NULL || target->m_state > 2)
            goto giveUp;
        float targetX = target->m_x;
        if (getTileVisibility(m_object->m_owner->m_visibleMap, (int)targetX, (int)target->m_y) != 0xf)
            goto giveUp;
        float dx = targetX - m_targetX;
        float dy = target->m_y - m_targetY;
        if (dx < -1.0 || dx > 1.0 || dy < -1.0 || dy > 1.0) {
            float distance;
            if (m_currentTarget != -1) {
                m_targetX = targetX;
                m_targetY = target->m_y;
                m_targetZ = target->m_z;
                distance = m_object->distance_squared_to(target);
            } else {
                distance = m_object->distance_squared_to_place(m_targetX, m_targetY, m_object->m_z);
            }
            float range = m_desiredTargetDistance;
            if (distance > range * range) {
                if (m_currentTarget != -1) {
                    moveToObjectInRange(m_currentTarget, range, 1);
                    return 10;
                }
                moveToPlace(m_targetX, m_targetY, m_targetZ, range, 1, 0);
                return 10;
            }
        }
        break;
    }
    }

    // Stance 1 keeps the unit near its patrol path or its place, stance 2
    // closer still.
    if (m_state == 1 && m_order != 0x2c7 && m_currentAction != 0x263 && m_order != 0x2dd
        && m_currentAction != 0x279) {
        RGE_Static_Object *object = m_object;
        if (hasPatrolPath() == 1) {
            if (!(m_patrolPath->distanceToPath(object->getPositionVector()) > 5.0f))
                return 9;
            stopActing(1);
            clearTarget();
            returnToPatrolPath();
            return 10;
        }
        if (object->distance_squared_to_place(m_stateX, m_stateY, object->m_z) > 5.0f * 5.0f) {
            stopActing(1);
            clearTarget();
            returnToPlace();
        }
    }
    if (m_state == 2 && m_order != 0x2c7 && m_currentAction != 0x263 && m_order != 0x2dd
        && m_currentAction != 0x279) {
        RGE_Static_Object *object = m_object;
        if (hasPatrolPath() == 1) {
            if (m_patrolPath->distanceToPath(object->getPositionVector()) > 0.5f) {
                stopActing(1);
                clearTarget();
                returnToPatrolPath();
                return 10;
            }
        } else if (object->distance_squared_to_place(m_stateX, m_stateY, object->m_z) > 0.25f) {
            stopActing(1);
            clearTarget();
            returnToPlace();
            return 10;
        }
    }

    // A unit its group holds is stopped.
    if (m_object->m_unitGroupId != -1) {
        BUnitGroup *group = g_game->world.get()->getUnitGroup(m_object->m_unitGroupId);
        if (group != NULL && group->m_isInFormation == 1 && group->canUnitsActAlone(0) == 1
            && group->canUnitGoForTarget(m_object->m_id, -1) == 0 && m_currentAction != 0x25b) {
            stopActing(1);
            clearTarget();
            return 10;
        }
    }

    // Now and then a better target: for an attack order, or a target that
    // is a building or siege.
    {
        unsigned int time = m_object->m_owner->m_world->m_worldTime;
        if (time - m_lastRetargetTime >= m_randomizedRetargetTimer) {
            m_lastRetargetTime = time;
            setRandomizedRetargetTimer(1000);
            if (m_object->getMaxRange() > 3.0f && m_order == 700 && m_object->m_owner->isComputer() == 0)
                return 9;
            char structureTarget = 0;
            if (m_currentTarget != -1) {
                RGE_Static_Object *target = getObject(m_currentTarget);
                if (target != NULL) {
                    if (target->m_owner->m_index == 0)
                        return 9;
                    short targetClass = target->m_master->m_objectClass;
                    if (targetClass == 3 || targetClass == 0x1b || targetClass == 0x34 || targetClass == 0x27
                        || targetClass == 0x31) {
                        if (m_order == 700 && m_object->m_owner->isComputer() == 0)
                            return 9;
                        structureTarget = 1;
                    }
                    if (target->m_master->m_objectClass == 0x33 || target->m_master->m_objectClass == 0x36) {
                        if (m_order == 700 && m_object->m_owner->isComputer() == 0)
                            return 9;
                        structureTarget = 1;
                    }
                }
            }
            if ((m_order == 700 || structureTarget) && m_object->hasActionOfType(9) == 1) {
                RGE_Static_Object *target = m_currentTarget == -1 ? NULL : getObject(m_currentTarget);
                char standing = 0;
                int stance = m_object->getActionState();
                if (stance == 6 || stance == 7) {
                    standing = 1;
                    if (structureTarget != 1)
                        return 9;
                }
                int best;
                if (target != NULL) {
                    search(target->m_x, target->m_y, 1, 0);
                    best = bestUnitToAttack(target->getPositionVector(), 8.0f, 0, 1, NULL, 0, structureTarget,
                                            standing);
                } else {
                    search(m_object->m_x, m_object->m_y, 1, 0);
                    best = bestUnitToAttack(m_object->getPositionVector(), 0.0f, 0, 1, NULL, 0, 1, 0);
                }
                if (best != -1 && best != m_currentTarget && attack(best, 1) == 1)
                    return 10;
            }
        }
    }
    return 9;

giveUp:
    m_defendTarget = -1;
    clearTarget();
    stopActing(1);
    setOrder(-1, 0);
    return 9;
}

// 0x4de730
// Same 0.936 (0.955 without the file's later functions: its
// locals move down a slot, nothing else changes): the calls, tests and
// stores follow the executable's; the compiler here gives the locals other frame slots (the executable keeps the
// notification in the attacker's slot) and merges identical tails the
// executable keeps apart (two `clearTarget(); stopActing(0)` of 0x1fa, and
// 0x1fa's `setCurrentAction(-1)` with that of 0x1f9 and 0x1fb). Checked:
// the two flags already lie under the other locals as the executable's
// (-0x11, -0x12 there, lever s does not apply); the executable gives the
// attacker's id (its address taken) a slot of its own at -0xc where this
// build shares one, also when it is declared at the top.
int UnitAIModule::processNotify(UnitAINotifyEvent *notify, unsigned int time)
{
    // The unit's group holds it when it does not let it go idle on its own
    // or its +0xf4 is 1.
    int groupHolds = 0;
    BUnitGroup *group = NULL;
    if (m_object->m_unitGroupId != -1) {
        group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
        if (group != NULL && (group->canUnitsActAlone(0) == 0 || group->m_isInFormation == 1))
            groupHolds = 1;
    }
    RGE_Static_Object *target = NULL;
    if (m_currentTarget > -1)
        target = m_object->m_owner->m_world->getObject(m_currentTarget);

    switch (notify->m_type) {
    // Damage: the attacker counted, the unit dead (its hit points left at
    // 0) or attacking back when its attacker is the best target.
    case 500:
    case 0x20f: {
        bool known = m_attackers.containsValue(notify->m_from);
        notifyPlayerOfEvent(notify);
        notifyGroupOfDamage(notify);
        m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x201, notify->m_from, 0, 0);
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        if (notify->m_param2 <= 0) {
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x209, notify->m_from, 0, 0);
            clearNotifies(time);
            return 4;
        }
        RGE_Static_Object *attacker = getObject(notify->m_from);
        if (attacker == NULL || m_object->m_owner->isAllyOf(attacker->m_owner) == 1)
            break;
        if (!known && m_object->m_owner->isComputer() == 0 && m_currentTarget != notify->m_from && groupHolds == 0)
            askForHelp(notify->m_from);
        if (m_currentAction == 600 && m_currentTarget == notify->m_from)
            break;
        if (m_order != -1 && m_order != 0x2c7 && m_order != 0x2dd && m_object->m_owner->isComputer() == 0)
            break;
        if (group != NULL && m_object->m_owner->isComputer() == 0 && group->canUnitsActAlone(1) == 0)
            break;
        if (m_object->m_owner->isComputer() == 1 && m_order == 0x2c1 && attacker->m_owner->m_index != 0)
            break;

        // The best unit to attack is asked once a turn, with the attacker
        // as the one candidate.
        int attackerId = notify->m_from;
        if (m_bestUnitToAttack == -1) {
            RGE_Static_Object *from = target;
            if (from == NULL)
                from = m_object;
            m_bestUnitToAttack = bestUnitToAttack(from->getPositionVector(), 0.0f, 0, 0, &attackerId, 1, 1, 0);
        }
        if (m_bestUnitToAttack == -1 && m_currentTarget == -1 && m_order == -1 && m_currentAction == -1) {
            float speed = m_object->getSpeed();
            if (speed < 1e-07f)
                break;
            if (runAwayFromAttackers(1, -1) == 1)
                return 3;
            break;
        }
        if (m_bestUnitToAttack != notify->m_from)
            break;

        int canReach = m_object->canReachObject(notify->m_from, m_object->getMaxRange(), 0, -1, -1, 0);
        if (target == NULL) {
            if (canReach == 1) {
                if (m_order == 0x2c7 || m_order == 0x2dd)
                    savePatrolPath();
                if (attack(notify->m_from, 1) == 1) {
                    setOrder(-1, 0);
                    return 3;
                }
                return 3;
            }
            if (m_currentAction == 0x262)
                return 3;
            runAwayFromAttackers(1, -1);
            return 3;
        }
        if (canReach == 0)
            break;
        // A target that is a building (classes 3, 0x1b and 0x34): a human
        // player's unit turns on its attacker.
        short targetClass = target->m_master->m_objectClass;
        if ((targetClass == 3 || targetClass == 0x1b || targetClass == 0x34) && m_object->m_owner->isComputer() == 0) {
            if (m_order == 0x2c7 || m_order == 0x2dd)
                savePatrolPath();
            if (attack(notify->m_from, 1) == 1) {
                setOrder(-1, 0);
                return 3;
            }
            return 3;
        }
        if (m_object->m_owner->isComputer() != 1 || target->m_master->m_id == 0x114
            || (target->m_master->m_objectClass == 0x34 && attacker->m_master->m_objectClass == 0x34)
            || attacker->m_master->m_masterType == 0x3c
            || (attacker->m_master->m_objectClass == 0x34 && m_object->m_master->m_objectClass != 0xd
                && m_object->m_master->m_objectClass != 0x36 && m_object->m_master->m_objectClass != 0x16))
            break;

        // A computer's unit turns on its attacker when its target cannot
        // hurt it, or takes longer to kill (its hit points over the unit's
        // damage on it, 25000 for none) than the attacker or the attacker
        // acts on it, while its target does not.
        bool targetActs = target->getUnitAI() != NULL && target->getUnitAI()->canConvert(m_object->m_id, 1) != 0;
        if (target->getTotalAttack() == 0.0f || m_object->getDamageFrom(target) == 0.0f) {
            if (!targetActs && canReach == 1) {
                if (m_order == 0x2c7 || m_order == 0x2dd)
                    savePatrolPath();
                if (attack(notify->m_from, 1) == 1)
                    setOrder(-1, 0);
            }
        }
        float damage = target->getDamageFrom(m_object);
        float targetTime;
        if (damage > 0.0f)
            targetTime = target->m_hitPoints / damage;
        else
            targetTime = 25000.0f;
        bool attackerActs =
            attacker->getUnitAI() != NULL && attacker->getUnitAI()->canConvert(m_object->m_id, 1) != 0;
        damage = attacker->getDamageFrom(m_object);
        float attackerTime;
        if (damage > 0.0f)
            attackerTime = attacker->m_hitPoints / damage;
        else
            attackerTime = 25000.0f;
        if (!targetActs && (targetTime > attackerTime || attackerActs) && canReach == 1) {
            if (m_order == 0x2c7 || m_order == 0x2dd)
                savePatrolPath();
            if (attack(notify->m_from, 1) == 1)
                setOrder(-1, 0);
        }
        break;
    }

    case 0x1f6:
    case 0x1f7:
    case 0x1f8:
    case 0x1fc:
    case 0x1fd:
    case 0x1ff:
    case 0x200:
    case 0x203:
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
        break;

    // An action is over (the action in the first value).
    case 0x1fa:
        if (m_order == -1) {
            if (group != NULL && group->m_currentCommand != -1) {
                m_stateX = m_object->m_x;
                m_stateY = m_object->m_y;
            }
            if (m_currentAction == notify->m_param1) {
                clearTarget();
                stopActing(1);
                break;
            }
        } else {
            m_stateX = m_object->m_x;
            m_stateY = m_object->m_y;
            if (m_order == 700 && notify->m_param1 == 600) {
                int result = processIdle(0);
                if (result == 6)
                    return 13;
                if (result == 5) {
                    clearTarget();
                    stopActing(0);
                }
                break;
            }
            if (m_currentAction == notify->m_param1 && m_currentAction + 100 == m_order) {
                clearTarget();
                stopActing(1);
                break;
            }
            if (m_order == 0x2d4) {
                if (notify->m_param1 == 0x262) {
                    clearTarget();
                    stopActing(0);
                    break;
                }
            } else if (m_order == 0x2bd && notify->m_param1 == 0x262) {
                setCurrentAction(-1);
                break;
            }
        }
        if (notify->m_param1 == 600) {
            clearTarget();
            stopActing(1);
        }
        break;

    // An action failed.
    case 0x1f9:
        if (m_order == 0x2da)
            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x211, 0, 0, 0);
        if (m_order != -1 || (group != NULL && group->m_currentCommand != -1)) {
            m_stateX = m_object->m_x;
            m_stateY = m_object->m_y;
        }
        if ((m_order == 700 || m_currentAction == 600) && notify->m_param1 == 600) {
            int result = processIdle(0);
            if (result == 5) {
                if (m_object->m_owner->isComputer() == 0) {
                    clearTarget();
                    stopActing(1);
                    break;
                }
                if (moveToPlace(m_targetX, m_targetY, m_targetZ, m_desiredTargetDistance + 2.0f, 1, 0) == 0) {
                    clearTarget();
                    stopActing(1);
                    break;
                }
                setOrder(-1, 1);
                m_orderPriority = -1;
            } else if (result == 6) {
                return 13;
            }
            break;
        }
        if (m_order == -1) {
            if (m_currentAction == notify->m_param1) {
                clearTarget();
                stopActing(1);
                notifyPlayerOfEvent(notify);
                break;
            }
        } else if (m_currentAction + 100 == m_order) {
            clearTarget();
            stopActing(1);
            notifyPlayerOfEvent(notify);
            break;
        } else if (m_order == 0x2d4) {
            if (notify->m_param1 == 0x262) {
                clearTarget();
                stopActing(0);
                notifyPlayerOfEvent(notify);
                break;
            }
        } else if (m_order == 0x2bd && notify->m_param1 == 0x262) {
            setCurrentAction(-1);
            break;
        }
        if (notify->m_param1 == 600) {
            clearTarget();
            stopActing(1);
        }
        break;

    // An action no longer holds.
    case 0x1fb:
        if (m_order == 700 && notify->m_param1 == 600) {
            if (processIdle(0) == 5) {
                if (m_object->m_owner->isComputer() == 0) {
                    clearTarget();
                    stopActing(1);
                    break;
                }
                if (moveToPlace(m_targetX, m_targetY, m_targetZ, m_desiredTargetDistance + 2.0f, 1, 0) == 0) {
                    clearTarget();
                    stopActing(1);
                    break;
                }
                setOrder(-1, 1);
                m_orderPriority = -1;
            }
            break;
        }
        if (m_order == -1) {
            if (m_currentAction == notify->m_param1) {
                clearTarget();
                stopActing(1);
                notifyPlayerOfEvent(notify);
                break;
            }
        } else if (m_currentAction + 100 == m_order) {
            clearTarget();
            stopActing(1);
            notifyPlayerOfEvent(notify);
            break;
        } else if (m_order == 0x2d4) {
            if (notify->m_param1 == 0x262) {
                clearTarget();
                stopActing(0);
                notifyPlayerOfEvent(notify);
                break;
            }
        } else if (m_order == 0x2bd && notify->m_param1 == 0x262) {
            setCurrentAction(-1);
            break;
        }
        if (notify->m_param1 == 600) {
            clearTarget();
            stopActing(1);
        }
        break;

    // An action asks for its next target: an explorer goes on to the
    // closest tile not explored, a gatherer to another object of its
    // target's class.
    case 0x202: {
        int action = m_currentAction;
        if (action == 0x25d || action == 0x26f || action == 0x276) {
            int x;
            int y;
            if (closestUndiscoveredTile(&x, &y, 1) == 1) {
                addRecentPlace(x, y);
                float targetX = m_targetX;
                float targetY = m_targetY;
                if (explore(x, y, 1) == 0) {
                    clearTarget();
                    stopActing(1);
                    notifyPlayerOfEvent(notify);
                }
                m_currentAction = action;
                if (action == 0x276) {
                    m_targetX = targetX;
                    m_targetY = targetY;
                }
                return 3;
            }
            if (m_order == 0x2da) {
                m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x211, 0, 0, 0);
                m_stateX = m_object->m_x;
                m_stateY = m_object->m_y;
            }
        } else if (action == 0x261) {
            int targetClass = m_currentTargetType;
            if (targetClass == -1)
                targetClass = m_lastTargetType;
            int kind = getResourceKind(targetClass);
            int found;
            if (kind != -1)
                found = findResource(kind, notify->m_param3, -1, 0);
            else
                found = findNearestObject(targetClass, -1, -1, -1, -1, 0);
            if (found != -1 && gather(found, 1) == 1)
                return 3;
        } else {
            break;
        }
    }
    // fall through
    default:
        clearTarget();
        stopActing(1);
        notifyPlayerOfEvent(notify);
        break;

    case 0x20b:
        m_object->stopAllActions();
        clearTarget();
        stopActing(1);
        clearNotifies(time);
        m_orderQueueSize = 0;
        break;

    case 0x1fe:
        m_object->stopAllActions();
        clearTarget();
        stopActing(1);
        break;

    // Another object attacks it.
    case 600:
        m_attackers.add(notify->m_from);
        m_object->setUnderAttack(1);
        break;

    // Another object no longer acts on it.
    case 0x2bb: {
        int from = notify->m_from;
        if (m_attackers.containsValue(from))
            m_attackers.removeValue(from);
        break;
    }
    }
    return 2;
}

// 0x4df310
int UnitAIModule::processOrder(UnitAIOrderEvent *order, int index)
{
    int result = 0;
    int attackInstead = 0;
    switch (order->m_kind) {
    case 0x2c2:
        clearTarget();
        stopActing(1);
        result = 1;
        break;
    case 0x2c6:
    case 0x2d4:
        result = moveToPlace(order->m_x, order->m_y, order->m_z, order->m_range, 1, 0);
        break;
    case 700:
        result = attack(order->m_target, 1);
        break;
    case 0x2d9:
        result = vfunc_23(order->m_target);
        break;
    case 0x2bd:
        if (m_object->m_master->m_id == 0x80)
            break;
        if (order->m_target != -1)
            result = defendObject(order->m_target, order->m_range, 1);
        else
            result = defendPlace(order->m_x, order->m_y, order->m_range, 1);
        break;
    case 0x2ce:
        result = repair(order->m_target, 1);
        break;
    case 0x2d1:
        result = unload(1, order->m_x, order->m_y);
        break;
    case 800:
        result = unloadOverWall(1, order->m_x, order->m_y);
        break;
    case 0x2d2:
        result = vfunc_45(order->m_target, (int)order->m_x, (int)order->m_y, 1);
        break;
    case 0x2d3:
        result = vfunc_46((int)order->m_x, (int)order->m_y, 1);
        break;
    case 0x2c1:
        result = explore((int)order->m_x, (int)order->m_y, 1);
        break;
    case 0x2da:
        result = explore((int)order->m_x, (int)order->m_y, 1);
        setCurrentAction(0x276);
        break;
    case 0x2be:
        result = build(order->m_target, 1);
        break;
    case 0x2c8:
        result = follow(order->m_target, order->m_range, 1);
        break;
    case 0x2cd:
        result = enter(order->m_target, 1);
        break;
    case 0x2ca:
        result = transport(order->m_x, order->m_y, order->m_z, 1);
        break;
    case 0x2bf:
        result = heal(order->m_target, 1);
        break;
    case 0x2c0:
        result = convert(order->m_target, 1);
        break;
    case 0x2d8:
        result = 1;
        m_currentAction = 0x274;
        setOrder(0x2d8, 0);
        break;
    case 0x2c5:
        result = gather(order->m_target, 1);
        break;
    case 0x2c9:
        result = hunt(order->m_target, 1);
        break;
    // An attack move: siege (classes 0x33 and 0x36) attacks its target
    // instead, as an attack order.
    case 0x2dd:
        if (order->m_target != -1
            && (m_object->m_master->m_objectClass == 0x33 || m_object->m_master->m_objectClass == 0x36)) {
            result = attack(order->m_target, 1);
            attackInstead = 1;
        } else {
            result = moveToPlace(order->m_x, order->m_y, order->m_z, order->m_range, 1, 0);
        }
        break;
    case 0x2c7:
        result = 0;
        break;
    case 0x2c3:
        result = runAwayFromAttackers(1, -1);
        break;
    }
    if (result == 1) {
        int kind = order->m_kind;
        if (kind == 0x2c2) {
            setOrder(-1, 0);
            m_orderPriority = -1;
        } else {
            if (kind == 0x2d9) {
                setOrder(700, 0);
            } else if (kind == 700 && m_object->m_master->m_id == 0x7d) {
                setOrder(-1, 0);
                m_currentTarget = -1;
            } else if (attackInstead != 0) {
                setOrder(700, 0);
            } else {
                setOrder(kind, 0);
            }
            m_orderPriority = order->m_priority;
        }
    }
    removeOrder(index);
    return result == 1;
}

// 0x4df750
int UnitAIModule::resumeLastOrder()
{
    if (canResumeOrder(m_lastOrder) == 1) {
        int target = findNearestObject(m_lastTargetType, -1, -1, -1, -1, 0);
        if (target != -1) {
            int result;
            switch (m_lastOrder) {
            case 0x2c5:
                result = gather(target, 0);
                break;
            case 0x2c9:
                result = hunt(target, 0);
                break;
            default:
                return 7;
            }
            if (result == 1)
                return 8;
        }
    }
    return 7;
}

// 0x4df7c0
void UnitAIModule::clearNotifies(unsigned int time)
{
    for (int i = 0; i < m_notifyQueueSize; i++) {
        UnitAINotifyEvent *notify = &m_notifyQueue[i];
        if (notify->m_type == 0x1fa
            && (notify->m_param1 != 0x262 || m_currentAction == 0x262 || m_currentAction == 0x268)
            && m_order == -1 && m_currentAction == notify->m_param1) {
            clearTarget();
            stopActing(1);
            break;
        }
    }
    m_lastUpdateTime = time;
    m_notifyQueueSize = 0;
}

// 0x4df850
template
bool ManagedArray<int>::removeValue(int value);

// 0x4df8b0
void UnitAIModule::clearOrderHistory()
{
    UnitAIOrderHistoryEntry *entry = m_orderHistory.m_next;
    while (entry != &m_orderHistory) {
        UnitAIOrderHistoryEntry *next = entry->m_next;
        delete entry;
        entry = next;
    }
    m_orderHistory.m_next = &m_orderHistory;
    m_orderHistory.m_previous = &m_orderHistory;
    m_orderHistorySize = 0;
}

// 0x4df8f0
void UnitAIModule::clearTarget()
{
    if (m_currentTarget != -1) {
        m_lastTarget = m_currentTarget;
        m_lastTargetType = m_currentTargetType;
        m_currentTarget = -1;
        m_currentTargetType = -1;
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
    }
}

// 0x4df930
UnitAIOrderHistoryEntry *UnitAIModule::takeOldestOrderHistory()
{
    UnitAIOrderHistoryEntry *entry = m_orderHistory.m_previous;
    if (entry == &m_orderHistory)
        return NULL;
    entry->m_previous->m_next = entry->m_next;
    entry->m_next->m_previous = entry->m_previous;
    entry->m_next = entry;
    entry->m_previous = entry;
    m_orderHistorySize--;
    return entry;
}

// 0x4df970
int UnitAIModule::removeOrder(int index)
{
    if (index >= 0 && index < m_orderQueueSize && m_orderQueue != NULL) {
        // TODO(decomp): the range (+0x20) is not moved down with the rest:
        // the order after keeps the range of the one taken out.
        for (int i = index; i < m_orderQueueSize - 1; i++) {
            m_orderQueue[i].m_player = m_orderQueue[i + 1].m_player;
            m_orderQueue[i].m_kind = m_orderQueue[i + 1].m_kind;
            m_orderQueue[i].m_priority = m_orderQueue[i + 1].m_priority;
            m_orderQueue[i].m_target = m_orderQueue[i + 1].m_target;
            m_orderQueue[i].m_targetPlayer = m_orderQueue[i + 1].m_targetPlayer;
            m_orderQueue[i].m_x = m_orderQueue[i + 1].m_x;
            m_orderQueue[i].m_y = m_orderQueue[i + 1].m_y;
            m_orderQueue[i].m_z = m_orderQueue[i + 1].m_z;
        }
        m_orderQueueSize--;
        return 1;
    }
    return 0;
}

// 0x4dfa30
int UnitAIModule::repair(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x26a) {
        if (m_object->repairObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x26a);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4dfae0
void UnitAITargetStatistics::reset()
{
    m_minMovingTimeToKill = FLT_MAX;
    m_minMovingDistance = FLT_MAX;
    m_minTimeToKill = FLT_MAX;
    m_minDistance = FLT_MAX;
    m_maxMovingTimeToKill = -1.0f;
    m_maxMovingDistance = -1.0f;
    m_maxTimeToKill = -1.0f;
    m_maxDistance = -1.0f;
    m_inRangeCount = 0;
    m_threatCount = 0;
    m_movingCount = 0;
    m_otherCount = 0;
    for (int i = 0; i < 12; i++)
        m_categoryCounts[i] = 0;
    m_closestMovingDistance = FLT_MAX;
    m_closestMovingId = -1;
    m_count = 0;
}

// 0x4dfb60
void UnitAIOrderHistoryEntry::reset()
{
    m_order = -1;
    m_action = -1;
    m_time = 0;
    m_x = 0.0f;
    m_y = 0.0f;
    m_z = 0.0f;
    m_targetId = -1;
    m_targetCategory = -1;
    m_targetX = 0.0f;
    m_targetY = 0.0f;
    m_targetZ = 0.0f;
    m_previous = this;
    m_next = this;
}

// 0x4dfbc0
int UnitAIModule::returnToPatrolPath()
{
    if (m_patrolPath == NULL)
        return 0;
    m_object->clearWaypoints();
    for (int i = 0; i < m_patrolPath->m_pointCount; i++)
        m_object->addWaypoint(m_patrolPath->getPoint(i)->x, m_patrolPath->getPoint(i)->z, m_patrolPath->getPoint(i)->y);
    int last = m_patrolPath->m_pointCount - 1;
    m_object->moveToPlace(m_patrolPath->getPoint(last)->x, m_patrolPath->getPoint(last)->z,
                       m_patrolPath->getPoint(last)->y, 0.0f, 1, 0);
    unsigned char flag = (unsigned int)m_patrolPath->m_flags >> 5 & 1;
    setOrder(flag ? 0x2dd : 0x2c7, 0);
    m_currentAction = flag ? 0x279 : 0x263;
    m_secondaryTimer = 2000;
    return 1;
}

// 0x4dfd30
int UnitAIModule::returnToPlace()
{
    RGE_Static_Object *object = m_object;
    float x = m_stateX;
    float y = m_stateY;
    float dx = (float)fabs(x - object->m_x);
    float dy = (float)fabs(y - object->m_y);
    float gapX = dx - object->m_master->m_radiusX;
    if (gapX < 0.0f)
        gapX = 0.0f;
    float gapY = dy - object->m_master->m_radiusY;
    if (gapY < 0.0f)
        gapY = 0.0f;
    if (!(1.0f >= gapY * gapY + gapX * gapX)) {
        if (m_object->moveToPlace(m_stateX, m_stateY, m_object->m_z, 1.0f, 1, 0) == 1) {
            setCurrentAction(0x262);
            return 1;
        }
    }
    return 0;
}

// 0x4dfe30
int UnitAIModule::runAwayFromAttackers(int evenIfBusy, int attacker)
{
    if ((m_state == 2 || m_state == 3) && m_object->m_owner->m_index != 0)
        return 0;
    if (evenIfBusy == 0 && m_currentAction != -1)
        return 0;
    // The way to the attackers: the sum of their offsets from the unit
    // (the first one of class 0x16 kept, a herdable's attacker).
    bool attackedBy16 = false;
    int firstOf16 = -1;
    float sumX = 0.0f;
    float sumY = 0.0f;
    for (int i = 0; i < m_attackers.m_count; i++) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(m_attackers[i]);
        if (object != NULL) {
            sumX += object->m_x - m_object->m_x;
            sumY += object->m_y - m_object->m_y;
            if (object->m_master->m_objectClass == 0x16) {
                attackedBy16 = true;
                if (firstOf16 == -1)
                    firstOf16 = object->m_id;
            }
        }
    }
    if (m_attackers.m_count == 0 && attacker != m_object->m_id) {
        RGE_Static_Object *object = m_object->m_owner->m_world->getObject(attacker);
        if (object != NULL) {
            sumX += object->m_x - m_object->m_x;
            sumY += object->m_y - m_object->m_y;
        }
    }
    // A computer's unit that moves, of none of these classes, run from
    // class 0x16 with no attacker given: the idle units of its player's
    // list that move and are not of the classes below run too, from the
    // first of them.
    short objectClass = m_object->m_master->m_objectClass;
    if (m_object->m_owner->isComputer() == 1 && m_object->getSpeed() > 0.0f && objectClass != 0x15
        && objectClass != 2 && objectClass != 0x14 && objectClass != 0x16 && objectClass != 0x35
        && objectClass != 3 && objectClass != 0x34 && objectClass != 0x1b && objectClass != 0x27
        && objectClass != 0x36 && attackedBy16 == true && attacker == -1) {
        search(m_object->m_x, m_object->m_y, 1, 0);
        for (int i = 0; i < g_foundObjectCounts[1]; i++) {
            int id = g_foundObjects[1][i].m_id;
            if (m_object->m_id == id)
                continue;
            RGE_Static_Object *object = getObject(id);
            if (object == NULL)
                continue;
            short otherClass = object->m_master->m_objectClass;
            if (object->getUnitAI() == NULL || object->m_state > 2 || object->getSpeed() < 0.0000001f
                || otherClass == 3 || otherClass == 0x34 || otherClass == 0x1b || otherClass == 0x27
                || otherClass == 0x36)
                continue;
            if (object->getUnitAI()->getCurrentAction() == -1 && !object->hasAction())
                object->getUnitAI()->runAwayFromAttackers(1, firstOf16);
        }
    }
    // Twice its speed away (10 for a computer's class 0x14), straight from
    // the attackers, a way drawn at random when they are all on it.
    float distance = m_object->getSpeed() * 2.0f;
    if (m_object->m_owner->isComputer() == 1 && m_object->m_master->m_objectClass == 0x14)
        distance = 10.0f;
    float length = (float)sqrt(sumY * sumY + sumX * sumX);
    if (length < 0.0000001f) {
        sumX = (float)debug_rand(__FILE__, 4834) * 2.0f / 32767.0f - 1.0f;
        sumY = (float)debug_rand(__FILE__, 4835) * 2.0f / 32767.0f - 1.0f;
        length = (float)sqrt(sumY * sumY + sumX * sumX);
    }
    float x = m_object->m_x - sumX / length * distance;
    float y = m_object->m_y - sumY / length * distance;
    // A player's unit of state 1 (defensive) out of a group keeps within 5
    // tiles of its place.
    if (m_object->m_owner->m_index != 0 && m_state == 1 && m_object->m_unitGroupId == -1
        && (float)sqrt((m_stateY - y) * (m_stateY - y) + (m_stateX - x) * (m_stateX - x)) > 5.0f) {
        x = m_stateX - sumX / length * 5.0f;
        y = m_stateY - sumY / length * 5.0f;
    }
    return evasiveMoveTo(x, y, m_object->m_z, 1);
}

// 0x4e0380
// Slot 1, the save: its mood, its order, action and target with the
// target's place and distance, the last order's (action first), the
// timers, the defended target, the defence buffer, the last place (16
// bytes), the order queue (its size, 0x24 bytes an event) and the notify
// queue (0x18 bytes an event), the attackers (their count and ids), the
// state's bytes and places, the alert mode, whether it has a patrol path
// (then the path's save), the waypoint, the order history (its size, then
// each entry's order, action, time, place, target, category and target's
// place), the retarget times, the retarget entries (their count, two words
// each), the best unit to attack, +0x198 and the time since the last
// search.
Result UnitAIModule::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_mood, 4));
    RESULT_CHECK(stream->Write(&m_order, 4));
    RESULT_CHECK(stream->Write(&m_orderPriority, 4));
    RESULT_CHECK(stream->Write(&m_currentAction, 4));
    RESULT_CHECK(stream->Write(&m_currentTarget, 4));
    RESULT_CHECK(stream->Write(&m_currentTargetType, 4));
    RESULT_CHECK(stream->Write(&m_targetX, 4));
    RESULT_CHECK(stream->Write(&m_targetY, 4));
    RESULT_CHECK(stream->Write(&m_targetZ, 4));
    RESULT_CHECK(stream->Write(&m_desiredTargetDistance, 4));
    RESULT_CHECK(stream->Write(&m_lastAction, 4));
    RESULT_CHECK(stream->Write(&m_lastOrder, 4));
    RESULT_CHECK(stream->Write(&m_lastTarget, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetType, 4));
    RESULT_CHECK(stream->Write(&m_lastUpdateTime, 4));
    RESULT_CHECK(stream->Write(&m_idleTimer, 4));
    RESULT_CHECK(stream->Write(&m_idleTimeout, 4));
    RESULT_CHECK(stream->Write(&m_adjustedIdleTimeout, 4));
    RESULT_CHECK(stream->Write(&m_secondaryTimer, 4));
    RESULT_CHECK(stream->Write(&m_lookAroundTimer, 4));
    RESULT_CHECK(stream->Write(&m_lookAroundTimeout, 4));
    RESULT_CHECK(stream->Write(&m_defendTarget, 4));
    RESULT_CHECK(stream->Write(&m_defenseBuffer, 4));
    RESULT_CHECK(stream->Write(&m_lastWorldX, 0x10));
    RESULT_CHECK(stream->Write(&m_orderQueueSize, 4));
    for (int i = 0; i < m_orderQueueSize; i++)
        RESULT_CHECK(stream->Write(&m_orderQueue[i], 0x24));
    RESULT_CHECK(stream->Write(&m_notifyQueueSize, 4));
    for (int i = 0; i < m_notifyQueueSize; i++)
        RESULT_CHECK(stream->Write(&m_notifyQueue[i], 0x18));
    int value = m_attackers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_attackers.m_count; i++) {
        value = m_attackers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(stream->Write(&m_stopAfterTargetKilled, 1));
    RESULT_CHECK(stream->Write(&m_state, 1));
    RESULT_CHECK(stream->Write(&m_stateX, 4));
    RESULT_CHECK(stream->Write(&m_stateY, 4));
    RESULT_CHECK(stream->Write(&m_timeSinceEnemySighting, 4));
    RESULT_CHECK(stream->Write(&m_alertMode, 1));
    RESULT_CHECK(stream->Write(&m_alertModeObject, 4));
    int hasPath = m_patrolPath != NULL;
    RESULT_CHECK(stream->Write(&hasPath, 4));
    if (m_patrolPath != NULL)
        RESULT_CHECK(m_patrolPath->save(stream));
    RESULT_CHECK(stream->Write(&m_patrolWaypoint, 4));
    RESULT_CHECK(stream->Write(&m_orderHistorySize, 4));
    for (UnitAIOrderHistoryEntry *entry = m_orderHistory.m_next; entry != &m_orderHistory; entry = entry->m_next) {
        RESULT_CHECK(stream->Write(&entry->m_order, 4));
        RESULT_CHECK(stream->Write(&entry->m_action, 4));
        RESULT_CHECK(stream->Write(&entry->m_time, 4));
        RESULT_CHECK(stream->Write(&entry->m_x, 0xc));
        RESULT_CHECK(stream->Write(&entry->m_targetId, 4));
        RESULT_CHECK(stream->Write(&entry->m_targetCategory, 4));
        RESULT_CHECK(stream->Write(&entry->m_targetX, 0xc));
    }
    RESULT_CHECK(stream->Write(&m_lastRetargetTime, 4));
    RESULT_CHECK(stream->Write(&m_randomizedRetargetTimer, 4));
    RESULT_CHECK(stream->Write(&m_retargetEntryCount, 4));
    for (int i = 0; i < m_retargetEntryCount; i++) {
        RESULT_CHECK(stream->Write(&m_retargetEntries[i].m_targetId, 4));
        RESULT_CHECK(stream->Write(&m_retargetEntries[i].m_timeout, 4));
    }
    RESULT_CHECK(stream->Write(&m_bestUnitToAttack, 4));
    RESULT_CHECK(stream->Write(&m_formationType, 1));
    RESULT_CHECK(stream->Write(&m_timeSinceLastSearch, 4));
    return Result("", 0);
}

// 0x4e1670
int UnitAIModule::savePatrolPath()
{
    m_patrolPath = m_object->copyPatrolPath(&m_patrolWaypoint);
    return m_patrolPath != NULL;
}

// 0x4e16a0
// Same 0.976: the compiler here loads the search's arguments in another
// order; the calls, tests and stores are the executable's.
void UnitAIModule::search(float x, float y, char notifySighting, char log)
{
    int seed = debug_rand(__FILE__, 1950);
    g_syncLogger->FUN_0076dca0(0, "ai::search", __FILE__, 1952);
    if (g_searchedThisUpdate == 1) {
        if (log)
            logDebug("  Already searched this update, skipping second time.");
    } else {
        g_searchedThisUpdate = 1;
        if (m_targetClasses == NULL) {
            if (log)
                logDebug("  This unit doesn't care about any objects.");
        } else {
            RGE_Static_Object *defended = NULL;
            if (m_order == 0x2bd && m_defendTarget != -1 && (defended = getObject(m_defendTarget)) != NULL
                && defended->getUnitAI() != NULL) {
                if (log)
                    logDebug("  I have a defend order, using objects from defend target=%d.", m_defendTarget);
                g_searchFoundCount = g_unitManager->findObjects((int)defended->m_x, (int)defended->m_y,
                                                          (int)defended->m_master->m_lineOfSight,
                                                          defended->m_owner->m_index, m_targetClasses,
                                                          m_targetClassCount, m_object->m_owner->m_unitDiplomacy);
                if (log)
                    logDebug("  Found %d objects.", g_searchFoundCount);
            } else {
                int searchRadius = (int)m_object->getSearchRadius();
                int losDistance = (int)m_object->m_master->m_lineOfSight + 1;
                g_searchFoundCount = g_unitManager->findObjects((int)x, (int)y,
                                                          searchRadius < losDistance ? losDistance : searchRadius,
                                                          m_object->m_owner->m_index,
                                                          m_targetClasses, m_targetClassCount,
                                                          m_object->m_owner->m_unitDiplomacy);
                if (g_foundObjectCounts[4] > 0) {
                    m_alertMode = 1;
                    if (notifySighting == 1) {
                        if (m_timeSinceEnemySighting > 10.0f)
                            m_object->m_owner->notify(m_object->m_id, m_object->m_id, 0x210, 0, 0, 0);
                        m_timeSinceEnemySighting = 0.0f;
                    }
                } else {
                    m_alertMode = 0;
                }
                if (log) {
                    logDebug("  Found %d objects with a losDistance=%d.", g_searchFoundCount, losDistance);
                    for (int list = 0; list <= 4; list++) {
                        switch (list) {
                        case 0:
                            logDebug("%d GAIA units:", g_foundObjectCounts[0]);
                            break;
                        case 1:
                            logDebug("%d SELF units:", g_foundObjectCounts[1]);
                            break;
                        case 2:
                            logDebug("%d FRIEND units:", g_foundObjectCounts[2]);
                            break;
                        case 3:
                            logDebug("%d NEUTRAL units:", g_foundObjectCounts[3]);
                            break;
                        case 4:
                            logDebug("%d ENEMY units:", g_foundObjectCounts[4]);
                            break;
                        }
                        for (int i = 0; i < g_foundObjectCounts[list]; i++) {
                            RGE_Static_Object *object =
                                g_game->world.get()->getObject(g_foundObjects[list][i].m_id);
                            if (object == NULL)
                                logDebug("    Unit #%d is bogus.", g_foundObjects[list][i].m_id);
                            else
                                logDebug("    Unit #%d (%s).", object->m_id, object->m_master->m_name.cString());
                        }
                    }
                }
            }
        }
    }
    g_syncLogger->FUN_0076dca0(1, "ai::search", __FILE__, 2074);
    debug_srand(__FILE__, 2075, seed);
}

// 0x4e19e0
int UnitAIModule::vfunc_45(int target, int x, int y, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->attackObject(target, unk) == 1) {
            setCurrentAction(0x26e);
            setCurrentTargetAt(target, (float)x, (float)y, 1.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4e1a60
void UnitAIModule::setAdjustedIdleTimeout()
{
    m_adjustedIdleTimeout = debug_rand(__FILE__, 5152) % (m_idleTimeout / 2) + m_idleTimeout * 3 / 4;
}

// 0x4e1aa0
void UnitAIModule::setCurrentAction(int action)
{
    m_lastAction = m_currentAction;
    m_currentAction = action;
}

// 0x4e1ac0
void UnitAIModule::setOrder(int order, int keepLast)
{
    if (m_order == 0x2c7 && order != 0x2c7) {
        if (m_adjustedIdleTimeout == 10000)
            setAdjustedIdleTimeout();
        if ((int)m_secondaryTimer > 2000)
            m_secondaryTimer = 2000;
    }
    if (keepLast != 0)
        m_lastOrder = m_order;
    m_order = order;
}

// 0x4e1b20
void UnitAIModule::setCurrentTarget(int target, int targetClass, float x, float y, float z)
{
    m_lastTarget = m_currentTarget;
    m_lastTargetType = m_currentTargetType;
    m_currentTarget = target;
    m_currentTargetType = targetClass;
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
}

// 0x4e1b60
void UnitAIModule::setCurrentTargetAt(int target, float x, float y, float z)
{
    m_lastTarget = m_currentTarget;
    m_lastTargetType = m_currentTargetType;
    m_currentTarget = target;
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
    if (object != NULL)
        m_currentTargetType = object->m_master->m_objectClass;
}

// 0x4e1bc0
void UnitAIModule::setRandomizedRetargetTimer(unsigned int time)
{
    if (time < 1000)
        time = 1000;
    m_randomizedRetargetTimer = debug_rand(__FILE__, 5168) % (time / 2) + time * 3 / 4;
}

// 0x4e1c10
void UnitAIModule::setState(unsigned char state)
{
    m_state = state;
    m_stateX = m_object->m_x;
    m_stateY = m_object->m_y;
    if (state == 3 && (m_order == 700 || m_currentAction == 600)) {
        stopActing(1);
        clearTarget();
    }
}

// 0x4e1c60
void UnitAIModule::clearNotifiesAfterOrder()
{
    clearNotifies(0);
}

// 0x4e1c70
void UnitAITargetStatistics::sort(RGE_Static_Object *attacker, char movingFirst, int unused)
{
    unsigned int used[4] = {};
    int sorted = 0;
    if (movingFirst == 1 && m_movingCount > 0) {
        int *order = m_order;
        do {
            int best = -1;
            float bestTotal = 0.0f;
            for (int i = 0; i < m_count; i++) {
                if ((used[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_moves != 0
                    && (m_entries[i].m_total > bestTotal || best == -1)) {
                    best = i;
                    bestTotal = m_entries[i].m_total;
                }
            }
            if (best == -1)
                break;
            *order++ = best;
            used[best / 32] |= 1 << (best & 31);
            sorted++;
        } while (sorted < m_movingCount);
    }
    // A computer's attacker: those that do not move but have a speed.
    if (attacker->m_owner->isComputer() == 1 && sorted < m_count) {
        int *order = &m_order[sorted];
        do {
            int best = -1;
            float bestTotal = 0.0f;
            for (int i = 0; i < m_count; i++) {
                if ((used[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_moves != 1
                    && !(g_game->world->getObject(m_entries[i].m_id)->getMaxRange() < 1e-07f)
                    && (m_entries[i].m_total > bestTotal || best == -1)) {
                    best = i;
                    bestTotal = m_entries[i].m_total;
                }
            }
            if (best == -1)
                break;
            *order++ = best;
            used[best / 32] |= 1 << (best & 31);
            sorted++;
        } while (sorted < m_count);
    }
    // Then those that do not move but of class 0x31, then of class 0x31.
    if (sorted < m_count) {
        int *order = &m_order[sorted];
        do {
            int best = -1;
            float bestTotal = 0.0f;
            for (int i = 0; i < m_count; i++) {
                if ((used[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_moves != 1
                    && g_game->world->getObject(m_entries[i].m_id)->m_master->m_objectClass != 0x31
                    && (m_entries[i].m_total > bestTotal || best == -1)) {
                    best = i;
                    bestTotal = m_entries[i].m_total;
                }
            }
            if (best == -1)
                break;
            *order++ = best;
            used[best / 32] |= 1 << (best & 31);
            sorted++;
        } while (sorted < m_count);
        if (sorted < m_count) {
            int *order = &m_order[sorted];
            do {
                int best = -1;
                float bestTotal = 0.0f;
                for (int i = 0; i < m_count; i++) {
                    if ((used[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_moves != 1
                        && g_game->world->getObject(m_entries[i].m_id)->m_master->m_objectClass == 0x31
                        && (m_entries[i].m_total > bestTotal || best == -1)) {
                        best = i;
                        bestTotal = m_entries[i].m_total;
                    }
                }
                if (best == -1)
                    break;
                *order++ = best;
                used[best / 32] |= 1 << (best & 31);
                sorted++;
            } while (sorted < m_count);
        }
    }
    if (movingFirst == 0 && sorted < m_movingCount) {
        int *order = &m_order[sorted];
        do {
            int best = -1;
            float bestTotal = 0.0f;
            for (int i = 0; i < m_count; i++) {
                if ((used[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_moves != 0
                    && (m_entries[i].m_total > bestTotal || best == -1)) {
                    best = i;
                    bestTotal = m_entries[i].m_total;
                }
            }
            if (best == -1)
                break;
            *order++ = best;
            used[best / 32] |= 1 << (best & 31);
            sorted++;
        } while (sorted < m_movingCount);
    }
}

// 0x4e20e0
const char *UnitAIModule::getStateName(int state)
{
    switch (state) {
    case 0:
        return "Aggressive";
    case 1:
        return "Defend";
    case 2:
        return "StandGround";
    case 3:
        return "NoAttack";
    default:
        return "Unknown";
    }
}

// 0x4e2130
int UnitAIModule::stopActing(int keepOrder)
{
    m_lastAction = m_currentAction;
    if (keepOrder == 0 || m_currentAction + 100 == m_order || m_order == 0x2c7 || m_order == 0x2dd) {
        setOrder(-1, 1);
        m_orderPriority = -1;
        if (m_object->m_master->m_objectClass != 0x12) {
            m_stateX = m_object->m_x;
            m_stateY = m_object->m_y;
        }
    }
    m_object->stopAllActions();
    m_currentAction = -1;
    m_stopAfterTargetKilled = 0;
    return 1;
}

// 0x4e21b0
int UnitAIModule::trade(int target, int unk)
{
    if (unk != 0 || m_currentAction != 0x267) {
        if (m_object->tradeWithObject(target, unk) == 1) {
            RGE_Static_Object *object = m_object->m_owner->m_world->getObject(target);
            setCurrentAction(0x267);
            setCurrentTarget(target, object != NULL ? object->m_master->m_objectClass : -1, object != NULL ? object->m_x : 0.0f,
                             object != NULL ? object->m_y : 0.0f, object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4e2260
int UnitAIModule::transport(float x, float y, float z, int unk)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->transportTo(x, y, z, unk) == 1) {
            setCurrentAction(0x266);
            setCurrentTargetAt(-1, x, y, z);
            return 1;
        }
    }
    return 0;
}

// 0x4e22f0
void UnitAIModule::findNearbyObjects(int player, int *ids, int *count, int room)
{
    BaseWorld *world = m_object->m_owner->m_world;
    if (ids == NULL)
        return;
    int had = *count;
    if (had >= room)
        return;
    search(m_object->m_x, m_object->m_y, 1, 0);
    if (player == 0) {
        for (int i = 0; i < g_foundObjectCounts[0]; i++) {
            RGE_Static_Object *object = world->getObject(g_foundObjects[0][i].m_id);
            if (object != NULL && object->m_state <= 2 && object->m_master->m_objectClass == 10) {
                if (had > 0) {
                    int j;
                    for (j = 0; j < *count; j++) {
                        if (ids[j] == g_foundObjects[0][i].m_id)
                            break;
                    }
                    if (j < *count)
                        continue;
                }
                ids[*count] = g_foundObjects[0][i].m_id;
                (*count)++;
                if (*count >= room)
                    return;
            }
        }
    }
    else {
        for (int list = 4; list > 1; list--) {
            for (int i = 0; i < g_foundObjectCounts[list]; i++) {
                RGE_Static_Object *object = world->getObject(g_foundObjects[list][i].m_id);
                if (object != NULL && object->m_state <= 2
                    && (player == -1 || object->m_owner->m_index == player)
                    && (list != 3 || canAttackNeutralClass(object->m_master->m_objectClass) != 0)) {
                    if (had > 0) {
                        int j;
                        for (j = 0; j < *count; j++) {
                            if (ids[j] == g_foundObjects[list][i].m_id)
                                break;
                        }
                        if (j < *count)
                            continue;
                    }
                    ids[*count] = g_foundObjects[list][i].m_id;
                    (*count)++;
                    if (*count >= room)
                        return;
                }
            }
        }
    }
}

// 0x4e24f0
int UnitAIModule::unload(int unk, float x, float y)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->unloadAt(unk, x, y, m_object->m_z) == 1) {
            RGE_Static_Object *object = m_object;
            setCurrentAction(0x26d);
            setCurrentTarget(m_object->m_id, object != NULL ? object->m_master->m_objectClass : -1,
                             object != NULL ? object->m_x : 0.0f, object != NULL ? object->m_y : 0.0f,
                             object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4e25b0
int UnitAIModule::unloadOverWall(int unk, float x, float y)
{
    if (unk != 0 || m_currentAction == -1) {
        if (m_object->transportOverWall(unk, x, y, m_object->m_z) == 1) {
            RGE_Static_Object *object = m_object;
            // TODO(decomp): the original's doing: 700 is an order number, not an action's
            // (600 up); the executable pushes 0x2bc to 0x4e1aa0 (0x4e2601).
            setCurrentAction(700);
            setCurrentTarget(m_object->m_id, object != NULL ? object->m_master->m_objectClass : -1,
                             object != NULL ? object->m_x : 0.0f, object != NULL ? object->m_y : 0.0f,
                             object != NULL ? object->m_z : 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x4e2670
void UnitAITargetStatistics::add(RGE_Static_Object *attacker, RGE_Static_Object *target, float distance, int category)
{
    if (attacker == NULL || attacker->getUnitAI() == NULL || target == NULL || target->getUnitAI() == NULL
        || m_count >= 128)
        return;
    // TODO(decomp): the name (9 letters at most) is passed as the format.
    String name(target->m_master->m_name.cString());
    int extra = name.Length() - 9;
    if (extra > 0)
        name.ChopRight(extra);
    sprintf_s(m_entries[m_count].m_name, 10, name.cString());
    m_entries[m_count].m_id = target->m_id;
    m_entries[m_count].m_distance = distance;
    if (category != -1)
        m_categoryCounts[category]++;
    if (target->m_id != attacker->getUnitAI()->getCurrentTarget())
        m_otherCount++;
    if (target->getSpeed() > 0.0f) {
        m_entries[m_count].m_moves = 1;
        if (distance < m_closestMovingDistance) {
            m_closestMovingDistance = distance;
            m_closestMovingId = target->m_id;
        }
        m_movingCount++;
    } else {
        m_entries[m_count].m_moves = 0;
    }
    if (target->getTotalAttack() > 0.0f || target->getUnitAI()->canConvert(attacker->m_id, 1) == 1)
        m_threatCount++;
    if (distance <= attacker->getMaxRange())
        m_inRangeCount++;
    if (distance < m_minDistance)
        m_minDistance = distance;
    if (distance > m_maxDistance)
        m_maxDistance = distance;
    // The time to kill: its hit points over the damage (5 when there is
    // none but it acts on the attacker, else the largest float), over the
    // attacker's slot 72.
    float damage = target->getDamageFrom(attacker);
    if (!(1e-07f >= damage)) {
        m_entries[m_count].m_timeToKill = target->m_hitPoints / damage / attacker->getReloadTime();
    } else if (attacker->getUnitAI()->canConvert(target->m_id, 0) == 1) {
        m_entries[m_count].m_timeToKill = 5.0f;
    } else {
        m_entries[m_count].m_timeToKill = FLT_MAX;
    }
    if (m_entries[m_count].m_timeToKill < m_minTimeToKill)
        m_minTimeToKill = m_entries[m_count].m_timeToKill;
    if (m_entries[m_count].m_timeToKill > m_maxTimeToKill)
        m_maxTimeToKill = m_entries[m_count].m_timeToKill;
    if (attacker->getUnitAI()->getCurrentTarget() == target->m_id)
        m_entries[m_count].m_currentTargetScore = 5.0f;
    else
        m_entries[m_count].m_currentTargetScore = 0.0f;
    if (target->getSpeed() > 0.0f) {
        if (distance < m_minMovingDistance)
            m_minMovingDistance = distance;
        if (distance > m_maxMovingDistance)
            m_maxMovingDistance = distance;
        if (m_entries[m_count].m_timeToKill < m_minMovingTimeToKill)
            m_minMovingTimeToKill = m_entries[m_count].m_timeToKill;
        if (m_entries[m_count].m_timeToKill > m_maxMovingTimeToKill)
            m_maxMovingTimeToKill = m_entries[m_count].m_timeToKill;
    }
    m_count++;
}

// 0x4e29f0
int UnitAIModule::update(unsigned int time)
{
    DAT_00adaa6c = 0;
    g_searchedThisUpdate = 0;
    g_searchFoundCount = 0;
    g_playersSeenCount = 0;
    m_timeSinceLastSearch += time;
    m_timeSinceEnemySighting += m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
    m_bestUnitToAttack = -1;
    if (m_object->m_state > 2)
        return 0;

    expireRetargetEntries();
    int hasAction = m_object->hasAction();

    if (m_currentTarget != -1) {
        RGE_Static_Object *target = getObject(m_currentTarget);
        if (target == NULL) {
            m_currentTarget = -1;
            if (m_currentAction == 600) {
                clearTarget();
                stopActing(1);
                m_idleTimer = m_idleTimeout;
            }
        } else {
            // A target that died: an attack looks for another target, or
            // goes on to the target's place; anything else stops.
            if (m_object->m_state == 2 && target->m_state > 2 && target->m_type != 80
                && needsLiveTarget(m_currentAction) == 1
                && (target->m_master->m_objectClass != 0xf
                    || (m_object->m_master->m_id != 0x24c && m_object->m_master->m_id != 0x2a)
                    || target->m_state > 5)) {
                m_stopAfterTargetKilled = 0;
                if (m_currentAction == 600) {
                    if (processIdle(0) == 5) {
                        if (moveToPlace(m_targetX, m_targetY, m_targetZ, m_object->getMaxRange(), 1, 0) == 0) {
                            clearTarget();
                            stopActing(1);
                        } else {
                            setOrder(-1, 1);
                            m_orderPriority = -1;
                        }
                    } else {
                        setOrder(-1, 1);
                        m_orderPriority = -1;
                    }
                } else {
                    clearTarget();
                    stopActing(1);
                }
            }
            if (m_object->m_owner->isComputer() == 1 && m_orderPriority != -1 && m_orderPriority < 100 && m_order == 0x262) {
                float distance = m_object->distance_to(target);
                int priority = (int)(100.0f / distance);
                if (priority > 99)
                    priority = 99;
                m_orderPriority = priority;
            }
        }
    }

    // The first attacker that is gone, dead or after something else is
    // forgotten; with none left the object is no longer under attack.
    if (m_attackers.m_count == 0 && m_object->isUnderAttack()) {
        m_object->setUnderAttack(0);
    } else {
        for (int i = 0; i < m_attackers.m_count; i++) {
            RGE_Static_Object *attacker = getObject(m_attackers[i]);
            if (attacker == NULL || attacker->getUnitAI() == NULL || attacker->m_state > 2
                || attacker->getUnitAI()->getCurrentTarget() != m_object->m_id) {
                m_attackers.removeValue(m_attackers[i]);
                break;
            }
        }
    }

    m_lastWorldX = m_object->m_x;
    m_lastWorldY = m_object->m_y;
    m_lastWorldZ = m_object->m_z;
    BUnitGroup *group = NULL;
    if (m_object->m_unitGroupId != -1)
        group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
    if (m_order != -1 || (group != NULL && (group->m_currentCommand != -1 || group->m_isInFormation == 1))) {
        m_stateX = m_object->m_x;
        m_stateY = m_object->m_y;
    }

    m_idleTimer += time;
    m_lookAroundTimer += time;
    if (m_secondaryTimer <= time)
        m_secondaryTimer = 0;
    else
        m_secondaryTimer -= time;

    int result = 2;
    for (int i = 0; i < m_notifyQueueSize; i++) {
        result = processNotify(&m_notifyQueue[i], time);
        if (result == 4) {
            clearNotifies(time);
            return 0;
        }
        if (result == 3 || result == 13)
            break;
    }
    clearNotifies(time);

    // Without an action of the object's own the action and the order it
    // remembers are over.
    if (!hasAction) {
        switch (m_currentAction) {
        case 600:
        case 0x261:
        case 0x262:
        case 0x265:
        case 0x269:
        case 0x26b:
        case 0x26c:
            m_currentAction = -1;
        }
    }
    if (m_order != -1 && !hasAction) {
        switch (m_order) {
        case 0x269:
        case 700:
        case 0x2c5:
        case 0x2c6:
        case 0x2c9:
        case 0x2cf:
        case 0x2d0:
        case 0x2dd:
            clearTarget();
            setOrder(-1, 0);
        }
    }
    if (m_object->m_state > 2)
        return 0;

    if (m_currentAction == -1 && result != 13 && !hasAction) {
        for (int i = 0; i < m_orderQueueSize; i++) {
            if (processOrder(&m_orderQueue[i], i) == 1)
                break;
        }
    }
    maintainOrder();

    if ((hasAction != 1 || m_object->m_master->m_objectClass != 0x14) && m_idleTimer > m_adjustedIdleTimeout && m_currentAction == -1
        && (m_currentTarget == -1 || m_object->m_owner->m_index == 0)
        && (group == NULL || group->canUnitsActAlone(0) == 1)) {
        m_idleTimer = 0;
        processIdle(1);
    } else if (m_currentAction == 0x263 || m_order == 0x2c7 || m_currentAction == 0x279 || m_order == 0x2dd
               || (group != NULL && group->FUN_007ddcf0() == 1)) {
        if (m_secondaryTimer <= 0) {
            m_secondaryTimer = 2000;
            if (m_adjustedIdleTimeout == 10000)
                setAdjustedIdleTimeout();
            processIdle(1);
        }
    } else if (m_object->m_master->m_objectClass == 3 && (m_currentAction == 0x26b || m_currentAction == 0x26c)) {
        if (m_idleTimer > m_adjustedIdleTimeout) {
            m_idleTimer = 0;
            processIdle(1);
        }
    } else if ((m_currentAction != -1 || m_currentTarget != -1) && m_object->m_owner->m_index > 0) {
        m_idleTimer = 0;
    }

    if (m_object->m_owner->isComputer() == 1 && m_lookAroundTimer > m_lookAroundTimeout)
        lookAround();
    return 1;
}

// 0x4e3090
void UnitAIModule::expireRetargetEntries()
{
    int i = 0;
    while (i < m_retargetEntryCount) {
        if (m_retargetEntries[i].m_timeout > (unsigned int)g_game->world.get()->m_worldTime) {
            i++;
        } else {
            for (int j = i; j < m_retargetEntryCount - 1; j++)
                m_retargetEntries[j] = m_retargetEntries[j + 1];
            m_retargetEntryCount--;
        }
    }
}

// 0x4e3110
unsigned char UnitAIModule::getTileVisibility(RGE_Visible_Map *visible, int x, int y)
{
    unsigned int bits = g_unifiedVisMapRows[y][x];
    WorldPlayerBase *player = m_object->m_owner;
    if ((player->m_visibleBits & bits & 0x1ff01ff) != 0)
        return 0xf;
    return (player->m_exploredBits & bits & 0x1ff01ff) != 0 ? 0x80 : 0;
}

// 0x4e3160
int UnitAIModule::findWeakestEnemy(float *hitPoints)
{
    search(m_object->m_x, m_object->m_y, 1, 0);
    int best = -1;
    float bestHitPoints = 0.0f;
    for (int i = 0; i < g_foundObjectCounts[4]; i++) {
        RGE_Static_Object *object = getObject(g_foundObjects[4][i].m_id);
        if (object != NULL && (best == -1 || bestHitPoints > object->m_hitPoints)) {
            bestHitPoints = object->m_hitPoints;
            best = g_foundObjects[4][i].m_id;
        }
    }
    if (hitPoints != NULL)
        *hitPoints = bestHitPoints;
    return best;
}

// 0x4e3210
void UnitAIModule::clearPatrolPath()
{
    if (m_patrolPath != NULL) {
        delete m_patrolPath;
        m_patrolPath = NULL;
    }
    m_patrolWaypoint = 0;
}


// Slot 49: shared body 0x4773c0, the linker's one body for functions of two
// arguments that return 0 (scored with aiexpert.cpp's).
int UnitAIModule::canConvert(int object, int unk)
{
    return 0;
}
