// taitacmd.cpp: the game's tactical AI, its groups and its targets
// (taitacmd.h). Partly reconstructed: the target's constructor, the group's
// constructor and destructor, the module's constructor of a new game, its
// destructor, the main AI's setter, what the main AI runs every pass
// (maintain), the update of its player's turn (slot 12) and the steps of
// the turn it runs last (runSteps; not the steps themselves), the groups'
// members added and found, the targets' counts, the gatherers that may help
// a hunt; the groups' names, places and tasks (task, 0x527970), step 7
// (startGroups), step 8 (updateGroups; not the groups' own updates), the
// groups' update of each pass (0x529590) with their members and targets
// taken out and their task given up, step
// 10 (the forward builders), step 16 (the monks' groups), the buildings'
// values as targets, the units fast enough for a group, whether it holds
// a ruin or every relic (the facts hold-koh-ruin and hold-relics); the
// nearest group to a place, and step 8's runs of the explore groups and of
// the states 6, 18, 19 and 20; the save (slot 15) and the groups'
// saves; the module's load constructor and the groups' loads. Not
// reconstructed yet: nothing of this file; taitacmd2.cpp holds
// the rest. Written since: the notification 0x68's clearing of a
// building's place.
//
// Original path: game/ai/taitacmd.cpp (source anchor); taitacmd2.cpp
// follows at about 0x52bc70. The instance of strcpy_s for 256 characters
// (0x488530) is the library's, kept out of line (in this build too).
//
// Not written here (the compiler's):
//   0x5210b0               TacticalAIGroup's deleting destructor
//   0x5210e0               the module's deleting destructor
//   0x52aef0               std::vector's growth (4-byte elements)
//   0x52b030               std::vector's array changed
//   0x52b090               std::vector's room reserved

#include "game/ai/taitacmd.h"

#include "ucs2utf8.h"
#include "keptoutofline.h"

#include "Decomp/Placeholders.h"

#include <math.h>
#include <string.h>

#include <unordered_map>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/dlc/dlccampaign.h"
#include "game/game.h"
#include "game/world.h"
#include "actn_obj.h"
#include "command.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "game/ai/aibaseitem.h"
#include "game/ai/taimdmd.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "map.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tcommand.h"
#include "tmasterobject.h"
#include "engine/serialize/stream.h"

// A bit of a group's flags (+0x1f0) by its number: the executable shifts
// the word and tests its low bit, which an inline taking the number gives
// (lever cf).
static inline bool groupFlag(unsigned int flags, int bit)
{
    return (flags >> bit & 1) != 0;
}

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

// What a group's load reads and drops from a save before 10.86 (240
// bytes; at 0xaeed78).
static int s_oldGroupWords[60];
// The targets of a group's members, gathered by its update (five at
// most; at 0xaeee68).
static int s_groupTargets[5];
// The rams and the infantry of a group loadIntoRams gathers (at 0xaeee7c
// and 0xaeeea8).
static int s_groupRams[10];
static int s_groupInfantry[60];

// 0x43a3d0 (the linker's one empty body of one argument)
void TribeTacticalAIModule::buildingFinished(RGE_Static_Object *)
{
}

// 0x4c87e0 (the linker's one copy of this and AIAction's destructor)
void TacticalAIList::clear()
{
    m_targets.m_count = 0;
}

// 0x51c5d0
TacticalAITarget::TacticalAITarget()
    : unk_0x0(0), unk_0x4(-1), unk_0x8(0), unk_0xc(0), unk_0x10(0), unk_0x14(-1), unk_0x118(0), m_next(this),
      m_previous(this)
{
    CopyText(m_name, "No Target");
    unk_0x118 = 0;
}

// 0x51c640
TacticalAIGroup::TacticalAIGroup()
{
    m_id = -1;
    m_isUnderWay = 0;
    m_type = -1;
    unk_0x4c = -1;
    m_memberCount = 0;
    m_wantedMemberCount = 0;
    m_state = 0;
    m_targetId = -1;
    m_targetMasterId = -1;
    unk_0x174 = 0;
    m_transportGroupId = -1;
    m_transportGroupType = -1;
    m_lastBusyTime = 0;
    m_waitTurns = 0;
    m_targetCount = 0;
    unk_0x1dc = -1;
    m_lastMemberAddTime = 0;
    m_middleX = 0;
    m_middleZ = 0;
    m_middleY = 0;
    m_flags = 0;
    m_wanderX = 0;
    m_wanderZ = 0;
    m_wanderY = 0;
    m_wanderStartTime = 0;
    m_retreatMemberCount = -1;
    m_targetX = -1.0f;
    m_targetY = -1.0f;
    m_targetZ = -1.0f;
    m_placeX = -1.0f;
    m_placeY = -1.0f;
    m_placeZ = -1.0f;
    for (int i = 0; i < 60; i++) {
        m_members[i] = -1;
        m_memberBusyTimes[i] = 0;
    }
    for (int i = 0; i < 20; i++)
        m_targets[i] = -1;
    m_flags = 0;
    m_flags = 32;
}

// The module's load: a list of ids read back as save writes it (its count,
// then each id), each added unless it is there already.
#define LOAD_ID_LIST(list)                                  \
    {                                                       \
        *result = stream->Read(&count, 4);                  \
        if (result->failure)                                \
            return;                                         \
        for (int i = 0; i < count; i++) {                   \
            *result = stream->Read(&value, 4);              \
            if (result->failure)                            \
                return;                                     \
            (list).addUnique(value);                        \
        }                                                   \
    }

// 0x51c830
// In ehstates.py the states match in order (141); slotmap's
// three `split` slots are the frame's layout (the stream's two copies at
// other offsets), not a variable reused; first divergence: scheduling.
// A saved game's: what save (slot 15) writes, read back in its order. Older
// saves: the gatherers' table holds 100 entries before 11.99 (the others
// cleared), 50 from 7.19 and before 11.63, of 16 bytes before 7.17 and 20
// before 7.19; the lists +0x134 from 2.3, +0x1ac from 1.4, +0x1c0 from
// 10.96; four words after the resources' orders and after +0x5c dropped
// before 11.02; and the words after the groups each from the version that
// added them (cleared before). Same 0.839, understood: the reads, their
// sizes, order and version tests, the stores and the lists' adds match the
// executable's; the gap is where the compiler stops expanding a result's
// assignment and destruction and calls them out of line
// (0x45bac0, 0x42b880, 0x42bab0: its inlining budget runs out at other points here),
// its keeping the members' addresses from the initialisation in frame
// slots for the reads, and the frame's slots (two attempts: the dropped
// words' buffer and the count's declarations moved; layout only). With the
// old block of +0x238c cleared by an out-of-line memset it scores 0.923,
// but the executable expands that memset. The two old entries'
// buffers at the function's scope (the executable's frame is 16 bytes
// larger): 0.783. Lever es: the executable expands the
// assignment at the reads to +0x2104 and calls it out of line (0x45bac0)
// from +0x2108 on; this build expands it at three more reads (+0x2108 to
// +0x2110), and at two reads of the lists before it expands ~shared_ptr
// where the executable calls it (0x42b880). Through a pointer to the member
// (s_assignResult) from any read from +0x2108 on, this compiler still
// expands it there (it reads the constant pointer through and has budget
// left): 0.839 either way, not kept.
// Causes from the first divergence on: (1) the members'
// construction: the executable skips state 0x12 (+0x2180's array, inside
// its class) and sets +0x21c4, +0x21c8, +0x21ec and +0x21f0 after state
// 0x13 through the module's own address slots: they are the module's
// members, not +0x2180's (taitacmd.h; the new game's 0x5205f0 stores them
// module-relative too), fixed: 0.843, order 0.698; (2) the
// town's place (+0x253c) built as one object, its address kept: a Vector3
// (the code read it as one already), fixed; (3) the result's test through
// the result's +0xc where this build keeps &failure, register choice, and
// (4) the budget's expand/call choices of lever es (above), both left.
// Each of the 52 plain checks written success-if,
// failure-else (LOAD_CHECK_ELSE's form) one at a time: no change (0.843).
TribeTacticalAIModule::TribeTacticalAIModule(int player, Result *result, Stream *stream)
    : TacticalAIModule(0, player), unk_0xf0(0), m_mainAI(NULL), unk_0x2104(0), m_attackRequested(0), m_step(0),
      m_hasStartedWonder(0), m_hasWonder(0), m_nextVillagerToTask(-1), m_nextGroupToStart(-1),
      m_nextGroupToUpdate(-1), unk_0x2368(0), unk_0x236c(0), m_lastBuildTime(0), unk_0x2374(0), unk_0x2378(0), unk_0x237c(0),
      m_lastHelpRequestTime(0), unk_0x2384(0), unk_0x2388(0), m_lastStepTime(-1), m_meanStepTime(-1), m_stepTimeCount(0), m_stepTimeSum(0),
      m_townUnderAttack(0), m_lastClearLandingTime(0), m_lastClearBuildingPlaceTime(0), m_placementPlayer(-1)
{
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad374);
    if (result->failure)
        return;
    for (int i = 0; i < 0x5a; i++)
        m_placementSearch[i] = 0;
    m_groups.m_next = &m_groups;
    m_groups.m_previous = &m_groups;
    int count;
    int value;
    LOAD_ID_LIST(m_villagers);
    LOAD_ID_LIST(m_explorers);
    *result = stream->Read(&m_gathererCount, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_wantedGathererCount, 4);
    if (result->failure)
        return;
    int entries = g_readVersion >= 11.99f ? 250 : 100;
    if (g_readVersion < 11.99f) {
        for (int i = 100; i < 250; i++) {
            m_gathererEntries[i].m_id = -1;
            m_gathererEntries[i].m_resource = -1;
            m_gathererEntries[i].m_quota = -1;
            m_gathererEntries[i].m_gatheredAmount = -1;
            m_gathererEntries[i].m_targetId = -1;
            m_gathererEntries[i].m_taskTime = -1;
        }
    }
    if (g_readVersion >= 11.63f) {
        *result = stream->Read(m_gathererEntries, entries * 0x18);
        if (result->failure)
            return;
    } else if (g_readVersion >= 7.19f) {
        *result = stream->Read(m_gathererEntries, 0x4b0);
        if (result->failure)
            return;
        for (int i = 50; i < 250; i++) {
            m_gathererEntries[i].m_id = -1;
            m_gathererEntries[i].m_resource = -1;
            m_gathererEntries[i].m_quota = -1;
            m_gathererEntries[i].m_gatheredAmount = -1;
            m_gathererEntries[i].m_targetId = -1;
            m_gathererEntries[i].m_taskTime = -1;
        }
    } else if (g_readVersion >= 7.17f) {
        for (int i = 0; i < entries; i++) {
            int old[5];
            *result = stream->Read(old, 0x14);
            if (result->failure)
                return;
            m_gathererEntries[i].m_id = old[0];
            m_gathererEntries[i].m_resource = old[1];
            m_gathererEntries[i].m_quota = old[2];
            m_gathererEntries[i].m_gatheredAmount = old[3];
            m_gathererEntries[i].m_targetId = old[4];
            m_gathererEntries[i].m_taskTime = 0;
        }
    } else {
        for (int i = 0; i < entries; i++) {
            int old[4];
            *result = stream->Read(old, 0x10);
            if (result->failure)
                return;
            m_gathererEntries[i].m_id = old[0];
            m_gathererEntries[i].m_resource = old[1];
            m_gathererEntries[i].m_quota = old[2];
            m_gathererEntries[i].m_gatheredAmount = old[3];
            m_gathererEntries[i].m_targetId = -1;
            m_gathererEntries[i].m_taskTime = 0;
        }
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    LOAD_ID_LIST(m_soldiers);
    if (g_readVersion >= 2.3f)
        LOAD_ID_LIST(unk_0x134);
    LOAD_ID_LIST(m_boats);
    LOAD_ID_LIST(m_warships);
    LOAD_ID_LIST(m_fishingBoats);
    LOAD_ID_LIST(m_tradeBoats);
    LOAD_ID_LIST(m_transports);
    if (g_readVersion >= 1.4f)
        LOAD_ID_LIST(unk_0x1ac);
    if (g_readVersion >= 10.96f)
        LOAD_ID_LIST(m_tradeCarts);
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < count; i++) {
        *result = stream->Read(&m_strategicNumbers[i], 4);
        if (result->failure)
            return;
    }
    for (int i = count; i < 300; i++)
        m_strategicNumbers[i] = -1;
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    LOAD_ID_LIST(m_targetPlayers);
    LOAD_ID_LIST(m_sparedPlayers);
    LOAD_ID_LIST(m_freeUnits);
    LOAD_ID_LIST(m_sentUnits);
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    for (int i = 0; i < 4; i++) {
        *result = stream->Read(&m_gatherPlan.m_gatherers[i], 4);
        if (result->failure)
            return;
    }
    for (int i = 0; i < 4; i++) {
        *result = stream->Read(&m_gatherPlan.m_wantedGatherers[i], 4);
        if (result->failure)
            return;
    }
    for (int i = 0; i < 4; i++) {
        *result = stream->Read(&m_gatherPlan.m_resourceOrder[i], 4);
        if (result->failure)
            return;
    }
    if (g_readVersion < 11.02f) {
        for (int i = 0; i < 4; i++) {
            *result = stream->Read(&value, 4);
            if (result->failure)
                return;
        }
    }
    for (int i = 0; i < 4; i++) {
        *result = stream->Read(&unk_0x21cc[i], 4);
        if (result->failure)
            return;
    }
    for (int i = 0; i < 4; i++) {
        *result = stream->Read(&unk_0x21dc[i], 4);
        if (result->failure)
            return;
    }
    if (g_readVersion < 11.02f) {
        for (int i = 0; i < 4; i++) {
            *result = stream->Read(&value, 4);
            if (result->failure)
                return;
        }
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    *result = stream->Read(&m_nextGroupId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_groupCount, 4);
    if (result->failure)
        return;
    for (int i = 0; i < m_groupCount; i++) {
        TacticalAIGroup *group = newGroup(0);
        if (group != NULL) {
            *result = group->load(stream);
            if (result->failure)
                return;
        }
    }
    *result = stream->Read(&unk_0x2100, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 2.4f) {
        *result = stream->Read(&unk_0x2104, 4);
        if (result->failure)
            return;
    }
    *result = stream->Read(&unk_0x2108, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x210c, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_lastAttackGrowthTime, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x2114, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x2118, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 2.2f) {
        *result = stream->Read(&m_attackRequested, 4);
        if (result->failure)
            return;
    }
    *result = stream->Read(&m_step, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 6.1f) {
        *result = stream->Read(&m_hasStartedWonder, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_hasWonder, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.2f && g_readVersion < 10.93f) {
        // What saves from 6.2 to before 10.93 hold after +0x21c8
        // and its +0x6c and +0x70 (0x158 bytes), read and dropped.
        int unused[0x56];
        *result = stream->Read(unused, 0x158);
        if (result->failure)
            return;
    }
    for (int i = 0; i < 0x5a; i++)
        m_placementSearch[i] = 0;
    m_placementSearch[67] = 0;
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    if (g_readVersion >= 6.3f) {
        *result = stream->Read(&m_nextVillagerToTask, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.4f) {
        *result = stream->Read(&m_nextGroupToStart, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_nextGroupToUpdate, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.9f) {
        *result = stream->Read(&unk_0x2368, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x236c, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.95f) {
        *result = stream->Read(&m_lastBuildTime, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x2374, 4);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x2378, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 7.18f) {
        *result = stream->Read(&unk_0x237c, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.96f) {
        *result = stream->Read(&unk_0x2384, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.98f) {
        *result = stream->Read(&m_lastHelpRequestTime, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 6.993f) {
        *result = stream->Read(&unk_0x2388, 4);
        if (result->failure)
            return;
    }
    *result = readMarker(stream, "AiMarker1", 12.34f, DAT_00aad370);
    if (result->failure)
        return;
    // The 44 bytes from +0x238c run through +0x23b4, which is then cleared
    // whatever was read (twice for an old save).
    if (g_readVersion >= 7.04f) {
        *result = stream->Read(unk_0x238c, 0x2c);
        if (result->failure)
            return;
    } else {
        memset(unk_0x238c, 0, sizeof(unk_0x238c));
        unk_0x23b4 = 0;
    }
    unk_0x23b4 = 0;
    if (g_readVersion >= 7.15f) {
        *result = stream->Read(m_attacksBy, 0x24);
        if (result->failure)
            return;
    } else {
        m_attacksBy[0] = 0;
        m_attacksBy[1] = 0;
        m_attacksBy[2] = 0;
        m_attacksBy[3] = 0;
        m_attacksBy[4] = 0;
        m_attacksBy[5] = 0;
        m_attacksBy[6] = 0;
        m_attacksBy[7] = 0;
        m_attacksBy[8] = 0;
    }
    m_attackedObjects.m_count = 0;
    m_attackedThisTurn.m_count = 0;
    if (g_readVersion >= 10.97f) {
        *result = stream->Read(&m_townUnderAttack, 4);
        if (result->failure)
            return;
    } else {
        m_townUnderAttack = 0;
    }
    if (g_readVersion >= 10.99f) {
        *result = stream->Read(&m_town, 0xc);
        if (result->failure)
            return;
    } else {
        m_town.x = 0;
        m_town.y = 0;
        m_town.z = 0;
    }
    if (g_readVersion > 11.11f) {
        *result = stream->Read(&m_townDefencePart, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_townDefenceIndex, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_townDefenceSentCount, 4);
        if (result->failure)
            return;
    } else {
        m_townDefencePart = 0;
        m_townDefenceIndex = 0;
        m_townDefenceSentCount = 0;
    }
    if (g_readVersion > 11.12f) {
        *result = stream->Read(&m_lastRecallTime, 4);
        if (result->failure)
            return;
    } else {
        m_lastRecallTime = 0;
    }
    if (g_readVersion > 11.14f) {
        *result = stream->Read(&m_lastMaintainTime, 4);
        if (result->failure)
            return;
    } else {
        m_lastMaintainTime = 0;
    }
    if (g_readVersion >= 12.5f) {
        *result = stream->Read(&m_placementPlayer, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_placementObject, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_placementDistance, 4);
        if (result->failure)
            return;
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad378);
}

#undef LOAD_ID_LIST

// 0x5205f0
// 0.983 with +0x21c4 to +0x21f0 the module's members and
// the town's place a Vector3 its constructor clears (the body's three
// stores dropped: the executable stores each word once).
TribeTacticalAIModule::TribeTacticalAIModule(int unused, int player)
    : TacticalAIModule(unused, player), unk_0xf0(0), m_mainAI(NULL), m_gathererCount(0), m_wantedGathererCount(0), m_nextGroupId(0),
      m_groupCount(0), unk_0x2100(0), unk_0x2104(0), unk_0x2108(0), unk_0x210c(0), m_lastAttackGrowthTime(0), unk_0x2114(0),
      unk_0x2118(0), m_attackRequested(0), m_step(0), m_hasStartedWonder(0), m_hasWonder(0), m_nextVillagerToTask(-1), m_nextGroupToStart(-1), m_nextGroupToUpdate(-1), unk_0x2368(0), unk_0x236c(0), m_lastBuildTime(0),
      unk_0x2374(0), unk_0x2378(0), unk_0x237c(0), m_lastHelpRequestTime(0), unk_0x2384(0), unk_0x2388(0), m_lastStepTime(-1),
      m_meanStepTime(-1), m_stepTimeCount(0), m_stepTimeSum(0), m_townUnderAttack(0)
{
    m_townDefencePart = 0;
    m_townDefenceIndex = 0;
    m_lastRecallTime = 0;
    m_lastMaintainTime = 0;
    m_lastClearLandingTime = 0;
    m_lastClearBuildingPlaceTime = 0;
    m_placementPlayer = 1;
    m_placementObject = -1;
    m_placementDistance = 0;
    for (int i = 0; i < 0x5a; i++)
        m_placementSearch[i] = 0;
    m_gatherPlan.m_resourceOrder[0] = 0;
    for (int i = 0; i < 4; i++) {
        m_gatherPlan.m_wantedGatherers[i] = 0;
        m_gatherPlan.m_gatherers[i] = 0;
        unk_0x21cc[i] = 0;
        unk_0x21dc[i] = 0;
    }
    m_gatherPlan.m_resourceOrder[1] = 1;
    m_gatherPlan.m_resourceOrder[2] = 2;
    m_gatherPlan.m_resourceOrder[3] = 3;
    for (int i = 0; i < 300; i++)
        m_strategicNumbers[i] = -1;
    m_strategicNumbers[259] = 100;
    ref_ptr<DlcCampaignScenario> rules = g_game->world->getScenarioRules();
    if (rules.pointer != NULL) {
        std::unordered_map<DlcCampaignGroupValue, int> &values = rules.pointer->m_campaign->m_group->m_intValues.m_values;
        std::unordered_map<DlcCampaignGroupValue, int>::iterator value = values.find(static_cast<DlcCampaignGroupValue>(0));
        if (value != values.end())
            m_strategicNumbers[256] = value->second;
    }
    m_attacksBy[0] = 0;
    m_attacksBy[1] = 0;
    m_attacksBy[2] = 0;
    m_attacksBy[3] = 0;
    m_attacksBy[4] = 0;
    m_attacksBy[5] = 0;
    m_attacksBy[6] = 0;
    m_attacksBy[7] = 0;
    m_attacksBy[8] = 0;
    for (int i = 0; i < 250; i++) {
        m_gathererEntries[i].m_id = -1;
        m_gathererEntries[i].m_resource = -1;
        m_gathererEntries[i].m_quota = -1;
        m_gathererEntries[i].m_gatheredAmount = -1;
        m_gathererEntries[i].m_targetId = -1;
    }
    m_groups.m_next = &m_groups;
    m_groups.m_previous = &m_groups;
    m_placementSearch[67] = 0;
    unk_0x23b4 = 0;
    m_targets.m_next = &m_targets;
    m_targets.m_previous = &m_targets;
    m_attackedObjects.m_count = 0;
    m_attackedThisTurn.m_count = 0;
}

// 0x520ec0, 0x5210b0 (deleting)
TacticalAIGroup::~TacticalAIGroup() noexcept
{
}

// 0x520f10, 0x5210e0 (deleting)
TribeTacticalAIModule::~TribeTacticalAIModule()
{
    removeGroups(-1);
    clearTargets();
}

// 0x521110
void TribeTacticalAIModule::addObject(RGE_Static_Object *object)
{
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 4) {
        m_villagers.addUnique(object->m_id);
        return;
    }
    bool soldier = objectClass == 0 || objectClass == 24 || objectClass == 6 || objectClass == 25 ||
                   objectClass == 26 || objectClass == 12 || objectClass == 35 || objectClass == 23 ||
                   objectClass == 36 || objectClass == 28 || objectClass == 18 || objectClass == 13 ||
                   objectClass == 44 || objectClass == 46 || objectClass == 45 || objectClass == 47 ||
                   objectClass == 50 || objectClass == 51 || objectClass == 54 || objectClass == 55 ||
                   objectClass == 57 || objectClass == 56 || objectClass == 43 ||
                   ((object->m_master->m_id == 814 || object->m_master->m_id == 897) &&
                    g_game->getGameOptions().pointer->mGameMode != 5);
    if (soldier) {
        m_soldiers.add(object->m_id);
        return;
    }
    objectClass = object->m_master->m_objectClass;
    if (objectClass == 19) {
        m_tradeCarts.add(object->m_id);
        return;
    }
    if (objectClass == 2 || objectClass == 20 || objectClass == 22 || objectClass == 21 || objectClass == 53) {
        m_boats.add(object->m_id);
        if (object->m_master->m_objectClass == 2)
            m_tradeBoats.add(object->m_id);
        if (object->m_master->m_objectClass == 20)
            m_transports.add(object->m_id);
        if (object->m_master->m_objectClass == 22 || object->m_master->m_objectClass == 53)
            m_warships.add(object->m_id);
        if (object->m_master->m_objectClass == 21)
            m_fishingBoats.add(object->m_id);
        return;
    }
    if (objectClass != 3 || m_strategicNumbers[239] > 0)
        return;
    short master = object->m_master->m_id;
    if (master == 109) {
        RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
        if (townCentre != object && townCentre != NULL)
            return;
    } else {
        if (master != 87 && master != 12 && master != 82 && master != 104 && master != 49 && master != 101)
            return;
        RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
        if (townCentre == NULL)
            return;
        float range = (float)m_strategicNumbers[74];
        if (!(object->distance_squared_to(townCentre) < range * range))
            return;
    }
    // The place is copied whole (the executable copies twelve bytes): the
    // original's member is likely a struct of three floats without a
    // constructor (the constructor clears them one by one in its body).
    m_town = object->getPositionVector();
}

// 0x5214c0
int TacticalAIGroup::addTarget(int id)
{
    if (m_targetCount < 19) {
        m_targets[m_targetCount] = id;
        m_targetCount++;
        return 1;
    }
    return 0;
}

// 0x5214f0
int TacticalAIGroup::addMember(int id)
{
    if (m_memberCount >= 60)
        return 0;
    m_members[m_memberCount] = id;
    m_memberCount++;
    m_lastMemberAddTime = g_game->world->m_worldTime;
    return 1;
}

// 0x521540
void TacticalAIList::countTarget(int id)
{
    TacticalAITargetCount *target = findTarget(id);
    if (target == NULL) {
        TacticalAITargetCount added;
        added.m_id = id;
        added.m_count = 1;
        m_targets.addUnique(added);
    } else {
        target->m_count++;
    }
}

// 0x5215b0
// 0.980 (1.0 without it): since findNearestGroup (0x52b5a0) is defined
// in this file the compiler keeps one frame slot fewer (4 bytes); the
// calls, tests and stores are unchanged.
void TribeTacticalAIModule::runForwardBuilders()
{
    int builders = 0;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type == 107)
            builders += group->m_memberCount;
    }
    if (builders < m_strategicNumbers[226]) {
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            return;
        group->m_type = 107;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_state = 1;
        group->m_isUnderWay = 0;
        for (int i = 0; i < m_villagers.m_count; i++) {
            if (i >= m_strategicNumbers[226] - builders)
                break;
            group->addMember(m_villagers[i]);
            m_explorers.remove(m_villagers[i]);
        }
        group->m_wantedMemberCount = group->m_memberCount;
    }

    TribeInformationPoint place;
    place.x = 1;
    place.y = 1;
    if (findNearestGroup(104, 1, -1, &place, (unsigned int)-1) == NULL
        && findNearestGroup(104, 0, -1, &place, (unsigned int)-1) == NULL)
        return;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if (group->m_type != 107)
            continue;
        int state = group->m_state;
        if (state == 0 || state == 1) {
            RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
            RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (leader != NULL && townCentre != NULL && townCentre->getOwnZone() != leader->getOwnZone())
                continue;
            int kind = 1;
            int byTransport = 0;
            unsigned int time = g_game->world.get()->m_worldTime;
            TribeInformationEntry34 *target =
                m_mainAI->m_informationAI.findGroupTarget(m_targetPlayers[0], group, time, &kind, 1, 1, &byTransport);
            if (target != NULL && kind != 1 && byTransport != 0) {
                group->task(this, m_mainAI, 12, 0);
                group->m_state = 11;
                group->m_targetId = target->m_id;
                group->m_targetMasterId = -1;
                group->m_isUnderWay = 1;
                group->m_targetX = (float)target->m_tile.x;
                group->m_targetY = (float)target->m_tile.y;
                group->m_targetZ = (float)target->m_tile.z;
            }
        } else {
            switch (state) {
            case 11:
                runBoardingGroup(group);
                break;
            case 13:
                runLoadingGroup(group);
                break;
            case 14:
                runLandingGroup(group);
                break;
            }
        }
    }
}

// 0x521930
// The world is the main AI's second copy of its player's (m_player2,
// +0x9008, the same player as m_worldPlayer), as the executable reads it
// here and in startRelicCarrierGroup (argsrcscan.py).
void TribeTacticalAIModule::startRelicGroup()
{
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *monk = m_mainAI->m_player2->m_world->getObject(m_soldiers[i]);
        if (monk == NULL || monk->getUnitAI() == NULL || monk->m_master->m_objectClass != 18)
            continue;
        if (monk->m_master->m_id == 775 || !isFreeVillager(monk->m_id) || getGroupOf(monk->m_id) != NULL)
            continue;
        int id = monk->m_id;
        if (id == -1)
            return;
        TribeInformationEntry34 *relic = m_mainAI->m_informationAI.findRelic(id);
        if (relic == NULL)
            return;
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            return;
        group->m_type = 108;
        group->m_wantedMemberCount = 1;
        group->m_targetId = relic->m_id;
        group->m_targetMasterId = relic->m_masterId;
        group->m_state = 1;
        group->m_isUnderWay = 0;
        group->addMember(id);
        return;
    }
}

// 0x521a40
void TribeTacticalAIModule::startRelicCarrierGroup()
{
    for (int i = 0; i < m_soldiers.m_count; i++) {
        RGE_Static_Object *unit = m_mainAI->m_player2->m_world->getObject(m_soldiers[i]);
        if (unit == NULL || unit->getUnitAI() == NULL || unit->m_master->m_objectClass != 43)
            continue;
        if (!isFreeVillager(unit->m_id) || getGroupOf(unit->m_id) != NULL)
            continue;
        int id = unit->m_id;
        if (id == -1)
            return;
        TacticalAIGroup *group = newGroup(1);
        if (group == NULL)
            return;
        group->m_type = 108;
        group->m_wantedMemberCount = 1;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_state = 19;
        group->m_isUnderWay = 1;
        group->addMember(id);
        return;
    }
}

// 0x521b30
int TribeTacticalAIModule::moveAside(int id, float left, float top, float right, float bottom)
{
    if (isDoingAction(id, -1) != 1)
        return 0;
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object == NULL)
        return 0;
    float bestX = -1.0f;
    float bestY = -1.0f;
    float bestDistance = -1.0f;
    float x = -1.0f;
    float y = -1.0f;
    for (int i = 0; i < 8; i++) {
        switch (i) {
        case 0:
            x = left - 2.0f;
            y = top - 2.0f;
            break;
        case 1:
        case 5:
            x = (left + right) / 2.0f;
            break;
        case 2:
            x = right + 2.0f;
            break;
        case 3:
        case 7:
            y = (top + bottom) / 2.0f;
            break;
        case 4:
            y = bottom + 2.0f;
            break;
        case 6:
            x = left - 2.0f;
            break;
        }
        if (object->vfunc_78(x, y) != 0) {
            float distance = object->distance_to_place(x, y, object->m_z);
            if (bestDistance == -1.0f || distance < bestDistance) {
                bestX = x;
                bestY = y;
                bestDistance = distance;
            }
        }
    }
    if (bestDistance != -1.0f) {
        sendToPlace(id, bestX, bestY, 1.0f, 100);
        return 1;
    }
    return 0;
}

// 0x521d50
int TacticalAIGroup::hasMember(int id)
{
    for (int i = 0; i < m_memberCount; i++) {
        if (m_members[i] == id)
            return 1;
    }
    return 0;
}

// 0x521d90
// 0.962: the steps, tests, calls and stores are the executable's in its
// order; the rest is frame slots and registers (two attempts; layout only).
int TribeTacticalAIModule::runSteps()
{
    unsigned int budget = m_mainAI->m_worldPlayer->m_world->getAITimeLeft();
    unsigned int start = m_mainAI->m_worldPlayer->m_world->getTime();
    unsigned int now = start;
    if (budget != 0) {
        do {
            // TODO(decomp): the step's start is the world's time left
            // (0x540e60), not a time: what the step took (+0x23dc) is the
            // time less the budget, as the executable has it.
            unsigned int stepStart = m_mainAI->m_worldPlayer->m_world->getAITimeLeft();
            int next = 1;
            switch (m_step) {
            case 0:
                planGroups();
                break;
            case 1:
                if (m_villagers.m_count > 0)
                    planVillagers();
                break;
            case 2:
                if ((unsigned int)g_game->world.get()->m_worldTime > 5000) {
                    taskVillagers(start, budget);
                    if (m_nextVillagerToTask != -1)
                        next = 0;
                }
                break;
            case 3:
                if (m_boats.m_count > 0)
                    planBoatGroups();
                break;
            case 4:
                if (m_boats.m_count > 0)
                    fillBoatGroups();
                break;
            case 5:
                if (m_boats.m_count > 0)
                    runBoatGroups();
                break;
            case 6:
                if (m_boats.m_count > 0 || m_soldiers.m_count > 0 || m_tradeCarts.m_count > 0)
                    fillGroups();
                break;
            case 7:
                if (m_boats.m_count > 0 || m_soldiers.m_count > 0 || m_tradeCarts.m_count > 0) {
                    startGroups(start, budget);
                    if (m_nextGroupToStart != -1)
                        next = 0;
                }
                break;
            case 8:
                if (m_boats.m_count > 0 || m_soldiers.m_count > 0 || m_tradeCarts.m_count > 0) {
                    updateGroups(start, budget);
                    if (m_nextGroupToUpdate != -1)
                        next = 0;
                }
                break;
            case 9:
                if (m_townDefencePart == 0) {
                    m_townDefencePart = 1;
                    m_townDefenceIndex = 0;
                    m_townDefenceSentCount = 0;
                    startTownDefence();
                }
                if (!runTownDefence(start, budget))
                    next = 0;
                else
                    m_townDefencePart = 0;
                break;
            case 10:
                runForwardBuilders();
                break;
            case 11:
                // A building of its own repaired (after 90 seconds, or
                // earlier as 0x52f0e0 allows): the first that has fewer
                // repairers than the build AI allows for its master (a
                // wonder, 276, any number; a wall while fewer than two
                // walls are), while fewer than the strategic number 4 are
                // repaired.
                if ((unsigned int)g_game->world.get()->m_worldTime >= 90000 || exploredEnough() != 0) {
                    int walls;
                    int repaired = countBuilders(&walls, -1);
                    int most = m_strategicNumbers[4];
                    int count = m_mainAI->m_informationAI.m_playerBuildings.m_count;
                    for (int i = 0; i < count && repaired < most; i++) {
                        RGE_Static_Object *building = m_mainAI->m_worldPlayer->m_world->getObject(
                            m_mainAI->m_informationAI.m_playerBuildings[i]);
                        if (building == NULL || building->m_state != 0)
                            continue;
                        int repairers = countBuilders(&walls, building->m_master->m_id);
                        short objectClass = building->m_master->m_objectClass;
                        if (repairers != 0 && building->m_master->m_id != 276
                            && (repairers >= m_mainAI->m_buildAI.m_builderCounts[building->m_master->m_id]
                                || (objectClass == 27 && walls >= 2)))
                            continue;
                        TribeInformationPoint place;
                        place.x = (int)building->m_x;
                        place.y = (int)building->m_y;
                        int repairer = findRepairer(&place);
                        if (repairer != -1 && sendRepairer(repairer, building) == 1) {
                            m_lastBuildTime = m_mainAI->m_worldPlayer->m_world->m_worldTime;
                            if (objectClass == 27)
                                walls++;
                            break;
                        }
                    }
                }
                break;
            case 12:
                if (((unsigned int)g_game->world.get()->m_worldTime >= 90000 || exploredEnough() != 0)
                    && (m_mainAI->countObjectsWithAction(602) < m_strategicNumbers[4] || m_hasStartedWonder != 0
                        || m_hasWonder != 0)) {
                    RGE_Static_Object *building;
                    if ((m_hasWonder == 1 && (building = m_mainAI->findMostDamaged(3, 276, 1)) != NULL)
                        || (building = m_mainAI->findMostDamaged(3, 82, 0)) != NULL
                        || (building = m_mainAI->findMostDamaged(3, 104, 0)) != NULL) {
                        if (building->m_state == 2
                            && m_mainAI->findObject(-1, -1, -1, 618, -1, building->m_id, -1, -1, -1, -1) == NULL) {
                            TribeInformationPoint place;
                            place.x = (int)building->m_x;
                            place.y = (int)building->m_y;
                            int repairer = findRepairer(&place);
                            if (repairer != -1)
                                sendToBuilding(repairer, building);
                        }
                    }
                }
                break;
            case 13:
                if (((unsigned int)g_game->world.get()->m_worldTime >= 90000 || exploredEnough() != 0)
                    && (m_mainAI->countObjectsWithAction(602) < m_strategicNumbers[4] || m_hasStartedWonder != 0
                        || m_hasWonder != 0)) {
                    BuildItem *item = m_mainAI->m_buildAI.getNextItem(0);
                    if (item != NULL && buildWith(-1, item, NULL, start) == 1)
                        m_lastBuildTime = m_mainAI->m_worldPlayer->m_world->m_worldTime;
                }
                break;
            case 14:
                if (m_placementSearch[67] == 1) {
                    BaseItem *placement = m_mainAI->m_constructionAI.findPlace(
                        (BuildItem *)m_placementSearch[73], m_placementSearch[66], m_placementSearch, start, 0);
                    if (placement != NULL) {
                        if (buildWith(m_placementSearch[66], (BuildItem *)m_placementSearch[73], placement, start)
                            == 1)
                            m_lastBuildTime = m_mainAI->m_worldPlayer->m_world->m_worldTime;
                    } else {
                        m_placementDistance += Min(10, Max(-10, m_strategicNumbers[269]));
                    }
                    if (m_placementSearch[67] == 1)
                        next = 0;
                }
                break;
            case 15:
                checkUnits();
                switchBoatResources();
                releaseGarrisons();
                break;
            case 16:
                startRelicGroup();
                startRelicCarrierGroup();
                break;
            case 17:
                if (m_strategicNumbers[232] == 1)
                    recallToTown();
                break;
            case 18:
                m_mainAI->m_informationAI.updateWallProgress();
                break;
            case 19:
                // The last step: the time taken spent, and the turn passed
                // on to the next computer player.
                m_mainAI->m_worldPlayer->m_world->spendAITime(m_mainAI->m_worldPlayer->m_world->getTime() - start);
                m_stepTimeCount++;
                unsigned int took = now - stepStart;
                m_lastStepTime = took;
                m_stepTimeSum += took;
                if (m_stepTimeCount >= 20) {
                    m_meanStepTime = m_stepTimeSum / m_stepTimeCount;
                    m_stepTimeSum = 0;
                    m_stepTimeCount = 0;
                }
                m_step = 0;
                m_mainAI->m_worldPlayer->m_world->passAITurn();
                return next;
            }
            now = m_mainAI->m_worldPlayer->m_world->getTime();
            m_stepTimeCount++;
            unsigned int took = now - stepStart;
            m_lastStepTime = took;
            m_stepTimeSum += took;
            if (m_stepTimeCount >= 20) {
                m_meanStepTime = m_stepTimeSum / 20;
                m_stepTimeSum = 0;
                m_stepTimeCount = 0;
            }
            if (next != 0)
                m_step++;
        } while (now - start < budget);
    }
    m_mainAI->m_worldPlayer->m_world->spendAITime(m_mainAI->m_worldPlayer->m_world->getTime() - start);
    return 1;
}

// Whether a game mode is played on a random map (inline: the copy of the
// mode it is handed is let go before the rest of the test is evaluated).
static inline int isRandomMapMode(ref_ptr<const GameMode> mode)
{
    return mode.pointer->m_randomMap;
}

// 0x5225c0
// 0.966: the calls, tests and stores are the executable's in its order;
// the executable shares one store of +0x114 between two branches, and
// tracks the copy of the game mode in its flags of temporaries (bit 4)
// where the compiler here does not (layout and exception state only).
// The villagers sent to explore (+0x10c's +0x8) and to gather (+0x1df8):
// with fewer than three one or the other (strategic numbers 3 and 5 cap
// them); else the number 0's percent of them, rounded up, within the
// number 18 with those 0x530c60 counts and the number 3; with enough of
// the map explored (the number 32) and the enemy known by more than the
// number 145 of its objects, at most the number 35; past the number 179
// explored, half of them; none while +0x2384 is 1; half the villagers on a
// map of type 0x4b (a random map's) before a town centre (109, 621) is
// there.
void TribeTacticalAIModule::planVillagers()
{
    int explored = (int)(m_mainAI->m_worldPlayer->m_visibleMap->explored_share() * 100.0f);
    int enemyObjects;
    if (m_targetPlayers.m_count > 0)
        enemyObjects = m_mainAI->m_informationAI.countObjects(-1, m_targetPlayers[0]);
    else
        enemyObjects = 0;
    int count = m_villagers.m_count;
    if (count >= 3) {
        m_explorers.unk_0x8 = (int)ceil((float)m_strategicNumbers[0] * (float)count / 100.0f);
        int others = countLandExploreMembers();
        if (m_explorers.unk_0x8 + others > m_strategicNumbers[18])
            m_explorers.unk_0x8 = m_strategicNumbers[18] - others;
        if (m_strategicNumbers[3] != -1 && m_explorers.unk_0x8 > m_strategicNumbers[3])
            m_explorers.unk_0x8 = m_strategicNumbers[3];
        if (explored >= m_strategicNumbers[32] && enemyObjects > m_strategicNumbers[145]) {
            if (m_explorers.unk_0x8 > m_strategicNumbers[35])
                m_explorers.unk_0x8 = m_strategicNumbers[35];
        } else if (explored >= m_strategicNumbers[179]) {
            int half = m_explorers.unk_0x8 / 2;
            m_explorers.unk_0x8 = half > 0 ? half : 0;
        }
        if (unk_0x2384 == 1)
            m_explorers.unk_0x8 = 0;
        bool nomad = isRandomMapMode(g_gameModes[g_game->getGameOptions().pointer->mGameMode]) == 1
                     && g_game->getGameOptions().pointer->getMapType() == 0x4b
                     && m_mainAI->m_worldPlayer->m_masterCounts[109] == 0
                     && m_mainAI->m_worldPlayer->m_masterCounts[621] == 0;
        if (nomad) {
            int half = m_villagers.m_count / 2;
            m_explorers.unk_0x8 = half <= 0 ? 0 : half;
        }
        m_wantedGathererCount = m_villagers.m_count - m_explorers.unk_0x8;
        if (m_strategicNumbers[5] != -1 && m_wantedGathererCount > m_strategicNumbers[5])
            m_wantedGathererCount = m_strategicNumbers[5];
    } else if (count == 1) {
        m_wantedGathererCount = 0;
        m_explorers.unk_0x8 = count;
    } else {
        m_wantedGathererCount = 1;
        int gatherers = 1;
        if (m_strategicNumbers[5] != -1 && m_strategicNumbers[5] < gatherers) {
            m_wantedGathererCount = m_strategicNumbers[5];
            gatherers = m_strategicNumbers[5];
        }
        m_explorers.unk_0x8 = count - gatherers;
        if (m_strategicNumbers[3] != -1 && m_explorers.unk_0x8 > m_strategicNumbers[3])
            m_explorers.unk_0x8 = m_strategicNumbers[3];
    }
    FUN_0044a090();
    updateGathererShares();
}

// 0x522900
void TribeTacticalAIModule::maintain()
{
    int time = g_game->world.get()->m_worldTime;
    if ((unsigned int)(time - m_lastMaintainTime) > 10000) {
        m_lastMaintainTime = time;
        RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
        m_townUnderAttack = 0;
        for (int i = 0; i < m_attackedObjects.m_count; i++) {
            RGE_Static_Object *object = g_game->world.get()->getObject(m_attackedObjects[i]);
            if (object == NULL || !object->isUnderAttack()) {
                m_attackedObjects.remove(m_attackedObjects[i]);
                i--;
            } else if (m_townUnderAttack == 0 && townCentre != NULL
                       && (float)(m_strategicNumbers[74] + 4) > townCentre->distance_to(object)) {
                m_townUnderAttack = 1;
            }
        }
    }
    // TODO(decomp): after letting a group go the walk moves on from the
    // group that followed it, so that one is not updated this pass.
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups; group = group->m_next) {
        if (group->update(this) == 0) {
            group->m_previous->m_next = group->m_next;
            group->m_next->m_previous = group->m_previous;
            TacticalAIGroup *next = group->m_next;
            delete group;
            m_groupCount--;
            group = next;
        }
    }
}

// 0x522af0
// Exact (the entry found kept in a local and the loop
// left with break, one return).
TacticalAITargetCount *TacticalAIList::findTarget(int id)
{
    TacticalAITargetCount *found = NULL;
    for (int i = 0; i < m_targets.m_count; i++) {
        if (m_targets[i].m_id == id) {
            found = &m_targets[i];
            break;
        }
    }
    return found;
}

// 0x522b60 (same 0.981, the count used a one-element array, lever ag: the calls, their arguments and the stores match in
// order; the executable keeps the count used in the first parameter's
// slot and the gathered counts in other registers; two attempts, a layout
// only)
int TacticalAIGroup::loadIntoRams(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI)
{
    int infantry = 0;
    int rams = 0;
    int sent = 0;
    for (int i = 0; i < m_memberCount; i++) {
        RGE_Static_Object *member = mainAI->getObject(m_members[i]);
        if (member == NULL)
            continue;
        switch (member->m_master->m_id) {
        case 0x19:
        case 0x29:
        case 0x4a:
        case 0x4b:
        case 0x4d:
        case 0x5d:
        case 0x123:
        case 0x166:
        case 0x167:
        case 0x1b8:
        case 0x1d9:
        case 0x216:
        case 0x22a:
        case 0x22b:
        case 0x230:
        case 0x237:
        case 0x2b4:
        case 0x2b6:
        case 0x2d5:
        case 0x2d6:
        case 0x2ef:
        case 0x2f0:
            if (tacticalAI->isFreeVillager(member->m_id) == true && infantry < 60)
                s_groupInfantry[infantry++] = member->m_id;
            break;
        case 0x23:
        case 0x1a6:
        case 0x224:
            if (rams < 10)
                s_groupRams[rams++] = member->m_id;
            break;
        }
    }
    if (rams == 0 || infantry == 0)
        return 0;
    int used[1] = {0};
    for (int i = 0; i < rams && used[0] < infantry; i++) {
        RGE_Static_Object *ram = mainAI->getObject(s_groupRams[i]);
        if (ram == NULL)
            continue;
        int room = (ram->m_master->m_id == 0x224) * 2 + 4;
        if (ram->getCarriedCount() > 0) {
            // TODO(decomp): asked a second time, the answer not used (what
            // the source did with it was compiled away).
            ram->getCarriedCount();
            continue;
        }
        int count = infantry - used[0];
        if (room + used[0] <= infantry)
            count = room;
        int player = mainAI->m_worldPlayer->m_index;
        g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(player), &s_groupInfantry[used[0]], count,
                                              s_groupRams[i], player, ram->m_x, ram->m_y);
        sent += count;
        used[0] += count;
    }
    return sent;
}

// 0x522f40
bool TacticalAIGroup::testFlag(int bit)
{
    return ((&m_flags)[bit / 32] & (1 << (bit & 31))) != 0;
}

// 0x522f70
// hold-koh-ruin: whether the player, or a player allied with it both
// ways, holds a ruin (its attribute 14 above 0).
int TribeTacticalAIModule::isHoldingRuins()
{
    BaseWorld *world = m_mainAI->m_worldPlayer->m_world;
    for (unsigned int i = 1; i < world->m_players.size(); i++) {
        if ((unsigned int)m_mainAI->m_worldPlayer->m_index == i
            || (world->m_players[i]->isAllyOf(m_mainAI->m_worldPlayer)
                && m_mainAI->m_worldPlayer->isAlly(WorldPlayerIndexIncludingGaia(i)))) {
            if (world->m_players[i]->m_attributes[14] > 0.0f)
                return 1;
        }
    }
    return 0;
}

// 0x523020
// hold-relics: whether the player and the players allied with it both
// ways hold every relic of the world (their attribute 7 against the
// world's +0x214; 0 for a world without one).
int TribeTacticalAIModule::isHoldingAllRelics()
{
    World *world = (World *)m_mainAI->m_worldPlayer->m_world;
    if (world->m_artifactCount != 0) {
        int held = 0;
        for (unsigned int i = 1; i < world->m_players.size(); i++) {
            if ((unsigned int)m_mainAI->m_worldPlayer->m_index == i
                || (world->m_players[i]->isAllyOf(m_mainAI->m_worldPlayer)
                    && m_mainAI->m_worldPlayer->isAlly(WorldPlayerIndexIncludingGaia(i))))
                held += (int)world->m_players[i]->m_attributes[7];
        }
        if (held == world->m_artifactCount)
            return 1;
    }
    return 0;
}

// 0x5231a0
int TacticalAIGroup::getMember(int index)
{
    int counted = -1;
    for (int i = 0; i < m_memberCount; i++) {
        if (counted >= index + 1)
            return -1;
        if (m_members[i] != -1)
            counted++;
        if (counted == index)
            return m_members[i];
    }
    return -1;
}

// 0x523100
int TacticalAIGroup::getTarget(unsigned int index)
{
    if (index <= 19)
        return m_targets[index];
    return -1;
}

// 0x523120
const char *TacticalAIGroup::getTypeName()
{
    switch (m_type) {
    case 100:
        return "LandAttack";
    case 101:
        return "LandExplore";
    case 102:
        return "BoatAttack";
    case 103:
        return "BoatExplore";
    case 104:
        return "BoatTransport";
    case 105:
        return "BoatFish";
    case 106:
        return "BoatTrade";
    case 107:
        return "ForwardBuilder";
    case 108:
        return "Monk";
    case 109:
        return "LandTrade";
    default:
        return "Unknown";
    }
}

// 0x523200
// Whether every member of the group is near its place: within strategic
// number 23 of it for a group of kind 108, 41 for the others.
int TacticalAIGroup::isAtPlace(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI)
{
    if (m_type != 104) {
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = mainAI->getObject(m_members[i]);
            if (member == NULL)
                continue;
            float distance = member->distance_to_place(m_placeX, m_placeY, m_placeZ) - 1.0f;
            if (distance < 0.0f)
                distance = 0.0f;
            float limit;
            if (m_type == 108)
                limit = (float)tacticalAI->getStrategicNumber(23);
            else
                limit = (float)tacticalAI->getStrategicNumber(41);
            if (distance > limit)
                return 0;
        }
    }
    return 1;
}

// 0x5232d0
// The group's part of a saved game read back (what save writes; the
// module's load reads each group in turn). Older saves: before 11.91 the
// number of member places is 40 and not saved; before 10.62 there are 25;
// before 10.86 each member is followed by a word and other words and
// places are read and dropped; +0x184 from 6.94, the targets from 7.13,
// +0x1e0 from 7.2, the middle from 10.86, +0x1f0 from 10.87, the words at
// +0x1f4 and the place at +0x2e4 from 10.92, +0x2f8 from 11.68, the path
// from 11.18 (its +0x28 cleared before). Same 0.981: frame slots only.
Result TacticalAIGroup::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_id, 4));
    RESULT_CHECK(stream->Read(&m_isUnderWay, 4));
    int count = 40;
    if (g_readVersion >= 11.91f)
        RESULT_CHECK(stream->Read(&count, 4));
    int unused;
    int i = 0;
    if (g_readVersion >= 10.62f) {
        for (; i < count; i++) {
            RESULT_CHECK(stream->Read(&m_members[i], 4));
            if (g_readVersion < 10.86f)
                RESULT_CHECK(stream->Read(&unused, 4));
        }
        for (int j = count; j < 60; j++)
            m_members[j] = -1;
    } else {
        for (; i < 25; i++) {
            RESULT_CHECK(stream->Read(&m_members[i], 4));
            if (g_readVersion < 10.86f)
                RESULT_CHECK(stream->Read(&unused, 4));
        }
        for (int j = i; j < 60; j++)
            m_members[j] = -1;
    }
    RESULT_CHECK(stream->Read(&m_memberCount, 4));
    RESULT_CHECK(stream->Read(&m_wantedMemberCount, 4));
    // Three words of old saves read into the members' counter, done with.
    if (g_readVersion < 10.86f) {
        RESULT_CHECK(stream->Read(&i, 4));
        RESULT_CHECK(stream->Read(&i, 4));
        RESULT_CHECK(stream->Read(&i, 4));
    }
    if (g_readVersion < 10.86f) {
        float unusedPlace[4];
        RESULT_CHECK(stream->Read(unusedPlace, 0x10));
    }
    RESULT_CHECK(stream->Read(&m_state, 4));
    RESULT_CHECK(stream->Read(&m_targetId, 4));
    RESULT_CHECK(stream->Read(&m_targetMasterId, 4));
    RESULT_CHECK(stream->Read(&m_targetX, 0x10));
    RESULT_CHECK(stream->Read(&m_placeX, 0x10));
    if (g_readVersion < 10.86f) {
        float unusedPlace[4];
        RESULT_CHECK(stream->Read(unusedPlace, 0x10));
    }
    RESULT_CHECK(stream->Read(&unk_0x174, 4));
    if (g_readVersion < 10.86f)
        RESULT_CHECK(stream->Read(&unused, 4));
    RESULT_CHECK(stream->Read(&m_transportGroupId, 4));
    RESULT_CHECK(stream->Read(&m_transportGroupType, 4));
    RESULT_CHECK(stream->Read(&m_type, 4));
    RESULT_CHECK(stream->Read(&unk_0x4c, 4));
    RESULT_CHECK(stream->Read(&m_lastBusyTime, 4));
    if (g_readVersion < 10.86f) {
        // TODO(decomp): a byte read with a size of 4, twice, as the
        // executable does (the three bytes after it are overwritten).
        char unusedFlag;
        RESULT_CHECK(stream->Read(&unusedFlag, 4));
        RESULT_CHECK(stream->Read(&unusedFlag, 4));
        RESULT_CHECK(stream->Read(s_oldGroupWords, 0xf0));
        RESULT_CHECK(stream->Read(&unused, 4));
    }
    if (g_readVersion >= 6.94f)
        RESULT_CHECK(stream->Read(&m_waitTurns, 1))
    else
        m_waitTurns = 0;
    if (g_readVersion >= 7.13f) {
        RESULT_CHECK(stream->Read(&m_targetCount, 4));
        RESULT_CHECK(stream->Read(m_targets, 0x50));
        RESULT_CHECK(stream->Read(&unk_0x1dc, 4));
        if (g_readVersion < 10.86f)
            RESULT_CHECK(stream->Read(&unused, 4));
    }
    if (g_readVersion >= 7.14f && g_readVersion < 10.86f)
        RESULT_CHECK(stream->Read(&unused, 4));
    if (g_readVersion >= 7.2f)
        RESULT_CHECK(stream->Read(&m_lastMemberAddTime, 4));
    if (g_readVersion >= 10.86f) {
        RESULT_CHECK(stream->Read(&m_middleX, 0xc));
    } else {
        m_middleX = 0;
        m_middleZ = 0;
        m_middleY = 0;
    }
    if (g_readVersion >= 10.87f)
        RESULT_CHECK(stream->Read(&m_flags, 4))
    else
        m_flags = 0;
    if (g_readVersion >= 10.92f) {
        RESULT_CHECK(stream->Read(m_memberBusyTimes, count * 4));
        RESULT_CHECK(stream->Read(&m_wanderX, 0xc));
        RESULT_CHECK(stream->Read(&m_wanderStartTime, 4));
    } else {
        for (int j = 0; j < 60; j++)
            m_memberBusyTimes[j] = 0;
        m_wanderX = 0;
        m_wanderZ = 0;
        m_wanderY = 0;
        m_wanderStartTime = 0;
    }
    m_targetSearchIndex = 0;
    if (g_readVersion >= 11.68f)
        RESULT_CHECK(stream->Read(&m_retreatMemberCount, 4))
    else
        m_retreatMemberCount = -1;
    if (g_readVersion >= 11.18f)
        RESULT_CHECK(m_path.load(stream))
    else
        m_path.m_pointCount = 0;
    return Result("", 0);
}

// 0x524300
int TacticalAIList::targetCount(int id)
{
    TacticalAITargetCount *target = findTarget(id);
    if (target != NULL)
        return target->m_count;
    return 0;
}

// 0x524320
// The object is not checked for NULL before its master is read.
void TribeTacticalAIModule::removeObject(int id)
{
    removeWorker(id);
    if (m_villagers.contains(id))
        m_villagers.removeValue(id);
    else if (m_soldiers.contains(id))
        m_soldiers.removeValue(id);
    else if (m_tradeCarts.contains(id))
        m_tradeCarts.removeValue(id);
    else if (m_boats.containsValue(id)) {
        m_boats.removeValue(id);
        if (m_warships.containsValue(id))
            m_warships.removeValue(id);
        else if (m_fishingBoats.containsValue(id))
            m_fishingBoats.removeValue(id);
        else if (m_tradeBoats.containsValue(id))
            m_tradeBoats.removeValue(id);
        else if (m_transports.containsValue(id))
            m_transports.removeValue(id);
    }
    removeFromGroup(id);
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (m_placementSearch[73] != 0
        && (((BaseItem *)m_placementSearch[73])->getObjectId() == id
            || (object->m_master->m_masterType == 80
                && ((TRIBE_Building_Object *)object)->m_uniqueBuildId
                       == ((BaseItem *)m_placementSearch[73])->getUniqueBuildId()))) {
        for (int i = 0; i < 0x5a; i++)
            m_placementSearch[i] = 0;
    }
}

// 0x524490
void TacticalAIGroup::removeTarget(int id)
{
    int i;
    for (i = 0; i < m_targetCount; i++) {
        if (m_targets[i] == id)
            break;
    }
    if (i >= m_targetCount)
        return;
    for (; i < m_targetCount - 1; i++)
        m_targets[i] = m_targets[i + 1];
    m_targets[i] = -1;
    m_targetCount--;
}

// 0x524500
int TacticalAIGroup::splitOffUnboarded(TribeTacticalAIModule *tacticalAI)
{
    if (tacticalAI == NULL)
        return 0;
    int ashore = 0;
    for (int i = 0; i < m_memberCount; i++) {
        RGE_Static_Object *member = g_game->world->getObject(m_members[i]);
        if (member != NULL && member->m_carrier == NULL)
            ashore++;
    }
    if (ashore == 0)
        return 1;
    if (ashore < 3) {
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = g_game->world->getObject(m_members[i]);
            if (member != NULL && member->m_carrier == NULL) {
                removeMemberAt(i);
                i--;
            }
        }
        return 1;
    }
    TacticalAIGroup *group = tacticalAI->newGroup(1);
    for (int i = 0; i < m_memberCount; i++) {
        RGE_Static_Object *member = g_game->world->getObject(m_members[i]);
        if (member != NULL && member->m_carrier == NULL) {
            removeMemberAt(i);
            tacticalAI->stopUnit(member->m_id, 100);
            if (group != NULL)
                group->addMember(member->m_id);
            i--;
        }
    }
    if (group == NULL)
        return 1;
    if (group->m_memberCount > 0) {
        group->m_type = m_type;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_state = 1;
        group->m_isUnderWay = 0;
        group->m_flags = m_flags;
        group->m_wantedMemberCount = group->m_memberCount;
        return 1;
    }
    tacticalAI->removeGroup(group->m_id);
    return 1;
}

// 0x5246c0
int TacticalAIGroup::removeMember(int id)
{
    int count = m_memberCount;
    for (int i = 0; i < count; i++) {
        if (m_members[i] == id) {
            for (; i < m_memberCount - 1; i++)
                m_members[i] = m_members[i + 1];
            m_members[i] = -1;
            m_memberCount--;
            return 1;
        }
    }
    return 0;
}

// 0x524730
int TacticalAIGroup::removeMemberAt(unsigned int index)
{
    if (index <= 59) {
        for (; (int)index < m_memberCount - 1; index++)
            m_members[index] = m_members[index + 1];
        m_members[index] = -1;
        m_memberCount--;
        return 1;
    }
    return 0;
}

// 0x524790
template
bool ManagedArray<TacticalAITargetCount>::resize(int size);

// 0x524820
// +0x40, +0x44, the number of member places (60) and the members, +0x140
// to +0x150, the places at +0x154 and +0x164 (16 bytes each), +0x174 to
// +0x17c, +0x48, +0x4c, +0x180, +0x184 (a byte), the targets' count and the
// twenty targets, +0x1dc, +0x1e0, the middle (+0x1e4, 12 bytes), +0x1f0,
// the 60 words at +0x1f4, the place at +0x2e4 (12 bytes), +0x2f0, +0x2f8
// (+0x2f4 is not written), then its path's.
Result TacticalAIGroup::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_id, 4));
    RESULT_CHECK(stream->Write(&m_isUnderWay, 4));
    int count = 60;
    RESULT_CHECK(stream->Write(&count, 4));
    for (int i = 0; i < 60; i++)
        RESULT_CHECK(stream->Write(&m_members[i], 4));
    RESULT_CHECK(stream->Write(&m_memberCount, 4));
    RESULT_CHECK(stream->Write(&m_wantedMemberCount, 4));
    RESULT_CHECK(stream->Write(&m_state, 4));
    RESULT_CHECK(stream->Write(&m_targetId, 4));
    RESULT_CHECK(stream->Write(&m_targetMasterId, 4));
    RESULT_CHECK(stream->Write(&m_targetX, 0x10));
    RESULT_CHECK(stream->Write(&m_placeX, 0x10));
    RESULT_CHECK(stream->Write(&unk_0x174, 4));
    RESULT_CHECK(stream->Write(&m_transportGroupId, 4));
    RESULT_CHECK(stream->Write(&m_transportGroupType, 4));
    RESULT_CHECK(stream->Write(&m_type, 4));
    RESULT_CHECK(stream->Write(&unk_0x4c, 4));
    RESULT_CHECK(stream->Write(&m_lastBusyTime, 4));
    RESULT_CHECK(stream->Write(&m_waitTurns, 1));
    RESULT_CHECK(stream->Write(&m_targetCount, 4));
    RESULT_CHECK(stream->Write(m_targets, sizeof(m_targets)));
    RESULT_CHECK(stream->Write(&unk_0x1dc, 4));
    RESULT_CHECK(stream->Write(&m_lastMemberAddTime, 4));
    RESULT_CHECK(stream->Write(&m_middleX, 0xc));
    RESULT_CHECK(stream->Write(&m_flags, 4));
    RESULT_CHECK(stream->Write(m_memberBusyTimes, sizeof(m_memberBusyTimes)));
    RESULT_CHECK(stream->Write(&m_wanderX, 0xc));
    RESULT_CHECK(stream->Write(&m_wanderStartTime, 4));
    RESULT_CHECK(stream->Write(&m_retreatMemberCount, 4));
    RESULT_CHECK(m_path.save(stream));
    return Result("", 0);
}

// 0x5251d0
// 0.964 with the first marker only; the others and the last one's written-out check do not move it or drop it: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: a marker; the lists at +0xf8 and +0x10c (each its
// count and values), +0x1df4, +0x1df8, the table at +0x684 (6000 bytes); a
// marker, the lists at +0x120 to +0x1c0; a marker, the number of strategic
// numbers (300) and the numbers; a marker, the lists at +0x211c to +0x2158
// (not +0x216c); a marker, the gatherer counts of the list at +0x2180
// (+0x24, +0x34, +0x14, +0x4c, +0x5c, four words each one at a time); a
// marker, +0x20f8, +0x20fc, each group, +0x2100 to +0x2118, the list's
// +0x44, +0x48, +0x6c and +0x70; a marker, +0x235c to +0x2388 (+0x2384
// before +0x2380); a marker, 44 bytes from +0x238c (through +0x23b4), the
// attacks by each player, +0x2538, the town's place (12 bytes), +0x2548 to
// +0x2558, +0x2564 to +0x256c; a marker. Understood (lever el:
// the first list's count read once; and
// the last marker's check written out at the function's scope, not in the
// macro's block, gives the executable's success path), understood: the
// writes, their sizes and order match the executable's; the gap is where
// the compiler expands a result's destruction and where it calls it out of
// line (0x42bab0), the merged failure paths and the frame's slots.
Result TribeTacticalAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad374));
    int value = m_villagers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0, iCount = m_villagers.m_count; i < iCount; i++) {
        value = m_villagers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_explorers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_explorers.m_count; i++) {
        value = m_explorers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(stream->Write(&m_gathererCount, 4));
    RESULT_CHECK(stream->Write(&m_wantedGathererCount, 4));
    RESULT_CHECK(stream->Write(m_gathererEntries, 6000));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    value = m_soldiers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_soldiers.m_count; i++) {
        value = m_soldiers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = unk_0x134.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < unk_0x134.m_count; i++) {
        value = unk_0x134[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_boats.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_boats.m_count; i++) {
        value = m_boats[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_warships.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_warships.m_count; i++) {
        value = m_warships[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_fishingBoats.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_fishingBoats.m_count; i++) {
        value = m_fishingBoats[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_tradeBoats.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_tradeBoats.m_count; i++) {
        value = m_tradeBoats[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_transports.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_transports.m_count; i++) {
        value = m_transports[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = unk_0x1ac.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < unk_0x1ac.m_count; i++) {
        value = unk_0x1ac[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_tradeCarts.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_tradeCarts.m_count; i++) {
        value = m_tradeCarts[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    value = 300;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < value; i++)
        RESULT_CHECK(stream->Write(&m_strategicNumbers[i], 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    value = m_targetPlayers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_targetPlayers.m_count; i++) {
        value = m_targetPlayers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_sparedPlayers.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_sparedPlayers.m_count; i++) {
        value = m_sparedPlayers[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_freeUnits.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_freeUnits.m_count; i++) {
        value = m_freeUnits[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_sentUnits.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_sentUnits.m_count; i++) {
        value = m_sentUnits[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    for (int i = 0; i < 4; i++)
        RESULT_CHECK(stream->Write(&m_gatherPlan.m_gatherers[i], 4));
    for (int i = 0; i < 4; i++)
        RESULT_CHECK(stream->Write(&m_gatherPlan.m_wantedGatherers[i], 4));
    for (int i = 0; i < 4; i++)
        RESULT_CHECK(stream->Write(&m_gatherPlan.m_resourceOrder[i], 4));
    for (int i = 0; i < 4; i++)
        RESULT_CHECK(stream->Write(&unk_0x21cc[i], 4));
    for (int i = 0; i < 4; i++)
        RESULT_CHECK(stream->Write(&unk_0x21dc[i], 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    RESULT_CHECK(stream->Write(&m_nextGroupId, 4));
    RESULT_CHECK(stream->Write(&m_groupCount, 4));
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next)
        RESULT_CHECK(group->save(stream));
    RESULT_CHECK(stream->Write(&unk_0x2100, 4));
    RESULT_CHECK(stream->Write(&unk_0x2104, 4));
    RESULT_CHECK(stream->Write(&unk_0x2108, 4));
    RESULT_CHECK(stream->Write(&unk_0x210c, 4));
    RESULT_CHECK(stream->Write(&m_lastAttackGrowthTime, 4));
    RESULT_CHECK(stream->Write(&unk_0x2114, 4));
    RESULT_CHECK(stream->Write(&unk_0x2118, 4));
    RESULT_CHECK(stream->Write(&m_attackRequested, 4));
    RESULT_CHECK(stream->Write(&m_step, 4));
    RESULT_CHECK(stream->Write(&m_hasStartedWonder, 4));
    RESULT_CHECK(stream->Write(&m_hasWonder, 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    RESULT_CHECK(stream->Write(&m_nextVillagerToTask, 4));
    RESULT_CHECK(stream->Write(&m_nextGroupToStart, 4));
    RESULT_CHECK(stream->Write(&m_nextGroupToUpdate, 4));
    RESULT_CHECK(stream->Write(&unk_0x2368, 4));
    RESULT_CHECK(stream->Write(&unk_0x236c, 4));
    RESULT_CHECK(stream->Write(&m_lastBuildTime, 4));
    RESULT_CHECK(stream->Write(&unk_0x2374, 4));
    RESULT_CHECK(stream->Write(&unk_0x2378, 4));
    RESULT_CHECK(stream->Write(&unk_0x237c, 4));
    RESULT_CHECK(stream->Write(&unk_0x2384, 4));
    RESULT_CHECK(stream->Write(&m_lastHelpRequestTime, 4));
    RESULT_CHECK(stream->Write(&unk_0x2388, 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad370));
    RESULT_CHECK(stream->Write(unk_0x238c, 0x2c));
    RESULT_CHECK(stream->Write(m_attacksBy, sizeof(m_attacksBy)));
    RESULT_CHECK(stream->Write(&m_townUnderAttack, 4));
    RESULT_CHECK(stream->Write(&m_town, 0xc));
    RESULT_CHECK(stream->Write(&m_townDefencePart, 4));
    RESULT_CHECK(stream->Write(&m_townDefenceIndex, 4));
    RESULT_CHECK(stream->Write(&m_townDefenceSentCount, 4));
    RESULT_CHECK(stream->Write(&m_lastRecallTime, 4));
    RESULT_CHECK(stream->Write(&m_lastMaintainTime, 4));
    RESULT_CHECK(stream->Write(&m_placementPlayer, 4));
    RESULT_CHECK(stream->Write(&m_placementObject, 4));
    RESULT_CHECK(stream->Write(&m_placementDistance, 4));
    const Result checked = writeMarker(stream, "AiMarker3", DAT_00aad378);
    if (checked.failure)
        return checked;
    checked.inspected = true;
    return Result("", 0);
}

// 0x5278d0
void TacticalAIGroup::resetTask(char keepPlace)
{
    m_isUnderWay = 0;
    m_state = 1;
    m_targetId = -1;
    m_targetMasterId = -1;
    m_targetX = -1.0f;
    m_targetY = -1.0f;
    m_targetZ = -1.0f;
    m_targetCount = 0;
    if (keepPlace == 1) {
        // TODO(decomp): the members' middle's y (+0x1ec) goes into the
        // place's second word and its second (+0x1e8) into the third, as
        // the executable has it.
        float x = m_middleX;
        float y = m_middleY;
        float z = m_middleZ;
        m_placeX = x;
        m_placeY = y;
        m_placeZ = z;
    }
}

// 0x527960
void TribeTacticalAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x527970
// 0.905 (the patrol path's first
// corner and its point count one-element arrays, lever ag): the cases, calls, their arguments, the random draws (lines 1028
// and 1029) and the stores are the executable's in its order; what differs
// is the frame (its slots, one more here) and the returns of tasks 0, 1,
// 16, 7 and 12, which the executable ends with epilogues of their own
// where this compiler jumps to one (layout only). The executable
// pushes recordAttack's two players as whole words where this build loads
// their bytes; recordAttack taking int players (cast at their uses) or the
// casts dropped here both scored lower (0.903, recordAttack 1.0 -> 0.959;
// loadLearnInfo pushes byte fields as they are, so the parameters are bytes).
// Declup out: the patrol's point count declared at the top, out of its case's block (same 0.905).
int TacticalAIGroup::task(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI, int taskType,
                          int force)
{
    int points[1] = {256};
    if (taskType != 7 && taskType != 12)
        m_waitTurns = 0;
    switch (taskType) {
    case 0:
    case 1:
        for (int i = 0; i < m_memberCount; i++) {
            if (mainAI->getObject(m_members[i]) != NULL)
                tacticalAI->stopUnit(m_members[i], 100);
        }
        m_isUnderWay = 0;
        return 1;
    case 16:
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = mainAI->getObject(m_members[i]);
            if (member == NULL)
                continue;
            RGE_Static_Object *target = mainAI->getObject(m_targetId);
            if (target == NULL)
                continue;
            RGE_Action *action = ((RGE_Action_Object *)member)->m_actions->getAction();
            if (action != NULL && action->m_actionType == 3)
                continue;
            mainAI->m_worldPlayer->vfunc_45(member, target, target->m_x, target->m_y);
        }
        return 1;
    case 7:
    case 12:
        if (m_waitTurns < 0xff)
            m_waitTurns++;
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = mainAI->getObject(m_members[i]);
            if (member == NULL)
                continue;
            if (force == 0 && member->getUnitAI()->getCurrentAction() != -1
                && member->getUnitAI()->getCurrentAction() != 0x266)
                continue;
            float range;
            if (taskType == 12)
                range = 1.0f;
            else
                range = (float)tacticalAI->getStrategicNumber(41);
            float distance = member->distance_to_place(m_placeX, m_placeY, m_placeZ) - 1.0f;
            if (range > distance) {
                if (member->getUnitAI()->getOrder() != -1)
                    tacticalAI->stopUnit(m_members[i], 100);
            } else {
                tacticalAI->moveUnit(m_members[i], -1, m_placeX, m_placeY, m_placeZ, range,
                                     tacticalAI->priorityFor(distance));
            }
        }
        return 1;
    case 18: {
        TribeInformationPoint place;
        place.x = (int)m_wanderX - 20 + debug_rand(__FILE__, 1028) % 40;
        place.y = (int)m_wanderY - 20 + debug_rand(__FILE__, 1029) % 40;
        mainAI->m_informationAI.clampToMap(&place);
        g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(mainAI->m_worldPlayer->m_index), m_members,
                                              m_memberCount, -1, -1, (float)place.x, (float)place.y);
        return 1;
    }
    case 6:
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = mainAI->getObject(m_members[i]);
            if (member == NULL)
                continue;
            if (force == 0 && !tacticalAI->isFreeVillager(member->m_id))
                // TODO(decomp): the action is asked for and not used (a
                // log compiled out?).
                member->getUnitAI()->getCurrentAction();
            else
                tacticalAI->sendExplorer(m_members[i], 0);
        }
        break;
    case 2: {
        m_isUnderWay = 1;
        RGE_Static_Object *target = mainAI->getObject(m_targetId);
        if (target == NULL)
            return 1;
        // The enemy seen around the target counted.
        TribeInformationPoint from[1];
        from[0].y = (int)m_targetY - 7;
        from[0].x = (int)m_targetX - 7;
        mainAI->m_informationAI.clampToMap(from);
        TribeInformationPoint to;
        to.x = (int)m_targetX + 7;
        to.y = (int)m_targetY + 7;
        mainAI->m_informationAI.clampToMap(&to);
        mainAI->m_informationAI.recordAttack(0, from[0].x, from[0].y, to.x, to.y,
                                             (unsigned char)mainAI->m_worldPlayer->m_index,
                                             (unsigned char)target->m_owner->m_index, -1,
                                             (unsigned char)target->m_master->m_objectClass,
                                             mainAI->m_worldPlayer->m_world->m_worldTime, -1);
        if (m_path.m_pointCount > 2) {
            // Along its patrol path first.
            if (m_path.m_pointCount < points[0])
                points[0] = m_path.m_pointCount;
            short xs[256];
            short ys[256];
            for (int i = 0; i < points[0]; i++) {
                xs[i] = (short)(int)m_path.getPoint(i)->x;
                ys[i] = (short)(int)m_path.getPoint(i)->z;
            }
            g_game->world->m_commands->sendGroupMultiWaypoints(m_members, (short)m_memberCount, (short)points[0], xs, ys,
                                                             WorldPlayerIndexIncludingGaia(mainAI->m_worldPlayer->m_index));
        }
        m_path.m_pointCount = 0;
        g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(mainAI->m_worldPlayer->m_index), m_members,
                                              m_memberCount, target->m_id, target->m_owner->m_index, target->m_x,
                                              target->m_y);
        return 1;
    }
    case 8:
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = mainAI->getObject(m_members[i]);
            if (member == NULL)
                continue;
            if (force == 0 && !tacticalAI->isFreeVillager(member->m_id))
                // TODO(decomp): as task 6.
                member->getUnitAI()->getCurrentAction();
            else
                tacticalAI->sendUnitToTarget(m_members[i], m_targetId, m_targetX, m_targetY);
        }
        break;
    case 9: {
        RGE_Static_Object *target = mainAI->getObject(m_targetId);
        if (target != NULL)
            g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(mainAI->m_worldPlayer->m_index),
                                                  m_members, m_memberCount, target->m_id, target->m_owner->m_index,
                                                  target->m_x, target->m_y);
        break;
    }
    case 19: {
        m_isUnderWay = 1;
        RGE_Static_Object *target = mainAI->getObject(m_targetId);
        if (target == NULL)
            return 1;
        g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(mainAI->m_worldPlayer->m_index), m_members,
                                              m_memberCount, target->m_id, target->m_owner->m_index, target->m_x,
                                              target->m_y);
        return 1;
    }
    default:
        tacticalAI->logTask(m_id, "  Task ID %d (Type %s) doesn't actually need any tasking.", taskType,
                            getTypeName());
        return 0;
    }
    m_isUnderWay = 1;
    return 1;
}

// 0x528230
// 0.950: the calls, their arguments, the tests and the stores are the
// executable's in order (the flag bits through groupFlag, lever cf);
// the executable copies the members' middle through two more frame
// slots (two attempts; layout only).
void TribeTacticalAIModule::runAttackGroup(TacticalAIGroup *group, unsigned int start)
{
    if (group == NULL || (group->m_type != 100 && group->m_type != 102)
        || (m_attackRequested == 0 && !groupFlag(group->m_flags, 3)))
        return;
    if (m_strategicNumbers[240] > 0 && group->loadIntoRams(this, m_mainAI) > 0) {
        group->m_state = 16;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_isUnderWay = 1;
        return;
    }
    TribeInformationPoint place;
    place.x = 1;
    place.y = 1;
    int transport = 0;
    if (findNearestGroup(104, 1, -1, &place, (unsigned int)-1) != NULL
        || findNearestGroup(104, 0, -1, &place, (unsigned int)-1) != NULL)
        transport = 1;
    int kind = 1;
    int byTransport = 0;
    TribeInformationEntry34 *target;
    if (m_targetPlayers.m_count > 0)
        target = m_mainAI->m_informationAI.findGroupTarget(m_targetPlayers[0], group, start, &kind, 0, transport, &byTransport);
    else
        target = NULL;
    if (groupFlag(group->m_flags, 6)) {
        m_nextGroupToUpdate = group->m_id;
        return;
    }
    if (target == NULL) {
        if ((unsigned int)(g_game->world->m_worldTime - group->m_lastBusyTime) > 5000) {
            if (group->testFlag(5) == true)
                *reinterpret_cast<Vector3 *>(&group->m_wanderX) = *reinterpret_cast<Vector3 *>(&group->m_middleX);
            group->m_wanderStartTime = g_game->world->m_worldTime;
            group->m_state = 18;
            group->task(this, m_mainAI, 18, 1);
            // TODO(decomp): the members' middle's y (+0x1ec) goes into the
            // place's second word and its second (+0x1e8) into the third,
            // as resetTask has it.
            Vector3 middle = *reinterpret_cast<Vector3 *>(&group->m_middleX);
            group->m_targetX = middle.x;
            group->m_targetY = middle.z;
            group->m_targetId = -1;
            group->m_targetMasterId = -1;
            group->m_targetZ = middle.y;
            group->m_isUnderWay = 1;
            return;
        }
        group->m_state = 1;
        return;
    }
    group->m_flags |= 0x20;
    if (group->m_type == 100 && byTransport == 1) {
        group->task(this, m_mainAI, 12, 0);
        group->m_state = 11;
        group->m_targetId = target->m_id;
        group->m_targetMasterId = target->m_masterId;
        group->m_isUnderWay = 1;
        group->m_targetX = (float)target->m_tile.x;
        group->m_targetY = (float)target->m_tile.y;
        group->m_targetZ = (float)target->m_tile.z;
        return;
    }
    group->m_state = 2;
    group->m_targetId = target->m_id;
    group->m_targetMasterId = target->m_masterId;
    group->m_isUnderWay = 1;
    group->m_targetX = (float)target->m_tile.x;
    group->m_targetY = (float)target->m_tile.y;
    group->m_targetZ = (float)target->m_tile.z;
    group->task(this, m_mainAI, 2, 1);
}

// 0x5285e0
void TribeTacticalAIModule::runExploreGroup(TacticalAIGroup *group, unsigned int start)
{
    if (group != NULL && (group->m_type == 101 || group->m_type == 103)) {
        group->m_state = 6;
        group->m_targetId = -1;
        group->m_targetMasterId = -1;
        group->m_targetX = 0;
        group->m_targetY = 0;
        group->m_targetZ = 0;
        group->m_isUnderWay = 1;
        group->task(this, m_mainAI, 6, 1);
    }
}

// 0x528650
void TribeTacticalAIModule::runRelicHuntGroup(TacticalAIGroup *group, unsigned int start)
{
    if (group == NULL || group->m_type != 108)
        return;
    int relicId = group->m_targetId;
    if (relicId == -1) {
        TribeInformationEntry34 *entry = m_mainAI->m_informationAI.findRelic(group->getMember(0));
        if (entry == NULL) {
            removeGroup(group->m_id);
            return;
        }
        relicId = entry->m_id;
        group->m_targetId = relicId;
        group->m_targetMasterId = entry->m_masterId;
    }
    RGE_Static_Object *relic = m_mainAI->m_player2->m_world->getObject(relicId);
    if (relic == NULL) {
        removeGroup(group->m_id);
        return;
    }
    RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
    if (leader == NULL
        || m_mainAI->getObject(m_mainAI->m_informationAI.findNearestMonastery(leader->m_x, leader->m_y)) == NULL) {
        group->m_targetId = -1;
        group->m_state = 1;
        group->m_isUnderWay = 0;
        return;
    }
    RGE_Static_Object *monk = m_mainAI->getObject(group->getMember(0));
    if (monk == NULL) {
        removeGroup(group->m_id);
        return;
    }
    if (canReach(monk, relic, monk->getPositionVector(), relic->getPositionVector(), 0.0f, NULL, -1, -1, 0, NULL,
                 NULL)
        == 0) {
        TilePoint tile;
        tile.m_x = (int)relic->m_x;
        tile.m_y = (int)relic->m_y;
        tile.m_z = (int)relic->m_z;
        UnitPath path;
        float shoreX;
        float shoreY;
        // TODO(decomp): the place ashore the monk's slot 119 finds is not
        // used; the group is sent to the relic's place.
        if (monk->canGridPathToTile(tile, 0.0f, relic->m_id, NULL, -1, -1, &path) != 0
            && monk->findBeachPointOnPath(&shoreX, &shoreY, &path) == 1) {
            group->task(this, m_mainAI, 12, 0);
            group->m_state = 11;
            float x = relic->m_x;
            float y = relic->m_y;
            float z = relic->m_z;
            group->m_targetX = x;
            group->m_targetY = y;
            group->m_targetZ = z;
            group->m_isUnderWay = 1;
            return;
        }
        group->m_state = 1;
        group->m_lastBusyTime = m_mainAI->m_worldPlayer->m_world->m_worldTime;
    } else {
        float x = relic->m_x;
        float y = relic->m_y;
        float z = relic->m_z;
        group->m_targetX = x;
        group->m_targetY = y;
        group->m_targetZ = z;
        group->m_state = 19;
        group->task(this, m_mainAI, 19, 1);
    }
}

// 0x528990
void TribeTacticalAIModule::runTradeGroup(TacticalAIGroup *group)
{
    if (group == NULL || (group->m_type != 109 && group->m_type != 106))
        return;
    RGE_Static_Object *trader = m_mainAI->getObject(group->getMember(0));
    if (trader == NULL)
        return;
    unsigned char state = trader->getActionState();
    if (group->m_targetId != -1 && !isFreeVillager(trader->m_id) && state != 101)
        return;
    TribeInformationEntry34 *entry = m_mainAI->m_informationAI.findTradePlace(trader->m_id);
    if (entry == NULL)
        return;
    RGE_Static_Object *place = g_game->world->getObject(entry->m_id);
    if (place == NULL)
        return;
    if (canReach(trader, place, trader->getPositionVector(), place->getPositionVector(), 0.0f, NULL, -1, -1, 0, NULL,
                 NULL)
        == 0)
        return;
    group->m_targetId = place->m_id;
    group->m_targetMasterId = entry->m_masterId;
    float x = place->m_x;
    float y = place->m_y;
    float z = place->m_z;
    group->m_targetX = x;
    group->m_targetY = y;
    group->m_targetZ = z;
    group->m_isUnderWay = 1;
    group->task(this, m_mainAI, 9, 0);
}

// 0x528b20
void TribeTacticalAIModule::updateGroups(unsigned int start, unsigned int budget)
{
    TacticalAIGroup *first = m_groups.m_next;
    TacticalAIGroup *group = first;
    if (m_nextGroupToUpdate != -1) {
        for (; group != &m_groups && group != NULL; group = group->m_next) {
            if (group->m_id == m_nextGroupToUpdate)
                break;
        }
        if (group == NULL || group->m_id != m_nextGroupToUpdate) {
            m_nextGroupToUpdate = -1;
            group = first;
        }
    } else {
        group->m_flags &= ~0x40;
    }
    while (group != &m_groups && group != NULL) {
        int kind = group->m_type;
        if (kind == 105 || kind == 106 || kind == 104 || group->m_state == 0 || group->m_state == 1) {
            group = group->m_next;
            continue;
        }
        TacticalAIGroup *previous = group->m_previous;
        if (group->m_isUnderWay == 0) {
            switch (kind) {
            case 100:
            case 102:
                runAttackGroup(group, start);
                break;
            case 101:
            case 103:
                runExploreGroup(group, start);
                break;
            case 108:
                runRelicHuntGroup(group, start);
                break;
            case 109:
                runTradeGroup(group);
                break;
            }
        } else {
            switch (group->m_state) {
            case 2:
                runAttackingGroup(group);
                break;
            case 6:
                runExploringGroup(group);
                break;
            case 9:
                runTradeGroup(group);
                break;
            case 11:
                runBoardingGroup(group);
                break;
            case 13:
                runLoadingGroup(group);
                break;
            case 14:
                runLandingGroup(group);
                break;
            case 16:
                if ((unsigned int)(g_game->world.get()->m_worldTime - group->m_lastBusyTime) > 2000) {
                    group->m_state = 1;
                    group->m_isUnderWay = 0;
                }
                group->m_flags &= ~0x40;
                break;
            case 18:
                runWanderingGroup(group);
                break;
            case 19:
                runRelicGroup(group);
                break;
            case 20:
                runRelicCarrierGroup(group);
                break;
            }
        }
        if (previous->m_next != group)
            return;
        if (groupFlag(group->m_flags, 6))
            return;
        group = group->m_next;
        if (group == &m_groups || group == NULL) {
            m_nextGroupToUpdate = -1;
        } else {
            m_nextGroupToUpdate = group->m_id;
            group->m_flags &= ~0x40;
        }
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= budget)
            return;
    }
    m_nextGroupToUpdate = -1;
}

// 0x528df0
// 0.984: the calls, tests and stores are the executable's in its order;
// the rest is the frame slots of two locals (layout only).
// Step 2: the explorers and the gatherers given their work. While fewer
// villagers explore (+0x10c) than step 1 wants, one more is picked (by the
// function at 0x52ed90 about the town centre, 109, or by findIdleVillager
// without one; else,
// while there are gatherers to spare, one gathering or carrying, 0x261 or
// 0x265, empty handed, from the resource that wants fewest first, sent by
// removeGatherer); the ones over the number let go (0x533a60, 100). Gatherers are
// added (0x52b1c0) while fewer than +0x1df8 are. Then each villager from
// the one +0x235c names on: an explorer told to explore (0x52e390), any
// other to gather (0x52e4f0, or 0x52b1c0 when that fails), the shares
// counted again after each (0x535b20); the turn's time running out keeps
// the next one in +0x235c (-1 when all are done). The villagers handled.
int TribeTacticalAIModule::taskVillagers(unsigned int start, unsigned int budget)
{
    if (m_villagers.m_count <= 0) {
        m_nextVillagerToTask = -1;
        return 0;
    }
    int handled = 0;
    if (m_nextVillagerToTask == -1) {
        while (m_explorers.m_count < m_explorers.unk_0x8) {
            int id;
            RGE_Static_Object *centre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (centre != NULL) {
                TribeInformationPoint place;
                place.x = (int)centre->m_x;
                place.y = (int)centre->m_y;
                id = findVillagerNear(-1, &place, 0);
            } else {
                id = findIdleVillager(-1);
            }
            if (id == -1) {
                if (m_wantedGathererCount >= m_gathererCount)
                    break;
                for (int i = 3; i > -1 && id == -1; i--) {
                    RGE_Static_Object *gatherer = m_mainAI->findObject(-1, -1, -1, 0x261, 0x25d, -1, -1,
                                                                       m_gatherPlan.m_resourceOrder[i], -1, 0);
                    if (gatherer == NULL)
                        gatherer = m_mainAI->findObject(-1, -1, -1, 0x265, 0x25d, -1, -1,
                                                        m_gatherPlan.m_resourceOrder[i], -1, 0);
                    if (gatherer != NULL && gatherer->m_heldAmount == 0.0f && !m_explorers.contains(gatherer->m_id)) {
                        id = gatherer->m_id;
                        removeGatherer(id);
                    }
                }
                if (id == -1)
                    break;
            }
            if (!m_explorers.addUnique(id))
                break;
        }
        while (m_explorers.m_count > m_explorers.unk_0x8 && m_explorers.m_count > 0) {
            int id = m_explorers[0];
            m_explorers.remove(id);
            stopUnit(id, 100);
        }
        while (m_gathererCount < m_wantedGathererCount) {
            int id;
            RGE_Static_Object *centre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (centre != NULL) {
                TribeInformationPoint place;
                place.x = (int)centre->m_x;
                place.y = (int)centre->m_y;
                id = findVillagerNear(-1, &place, 0);
            } else {
                id = findIdleVillager(-1);
            }
            if (id == -1 || addGatherer(id) == 0)
                break;
        }
        m_nextVillagerToTask = m_villagers[0];
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= budget)
            return 0;
    }

    int i;
    for (i = 0; i < m_villagers.m_count; i++) {
        if (m_nextVillagerToTask == m_villagers[i])
            break;
    }
    while (i < m_villagers.m_count) {
        handled++;
        int index = i;
        if (m_explorers.contains(m_villagers[i])) {
            tellToExplore(m_villagers[i], 1);
        } else if (taskGatherer(m_villagers[i], start) == 0) {
            addGatherer(m_villagers[i]);
            i++;
            continue;
        }
        updateGathererShares();
        i++;
        if (i >= m_villagers.m_count)
            break;
        m_nextVillagerToTask = m_villagers[i];
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= budget) {
            // TODO(decomp): the executable grows the array to hold the
            // villager just handled (its value not used: a log compiled out?).
            if (i > 0) {
                int last = m_villagers[index];
                (void)last;
            }
            return handled;
        }
    }
    m_nextVillagerToTask = -1;
    return handled;
}

// 0x529320
void TribeTacticalAIModule::startGroups(unsigned int start, unsigned int budget)
{
    TacticalAIGroup *group = m_groups.m_next;
    if (m_nextGroupToStart != -1) {
        for (; group != &m_groups && group != NULL; group = group->m_next) {
            if (group->m_id == m_nextGroupToStart)
                break;
        }
        if (group->m_id != m_nextGroupToStart)
            group = m_groups.m_next;
    }
    while (group != &m_groups && group != NULL) {
        int kind = group->m_type;
        if (kind == 105 || kind == 106 || kind == 104 || (group->m_state != 0 && group->m_state != 1)) {
            group = group->m_next;
            continue;
        }
        int ready;
        if (group->m_waitTurns > 10)
            ready = 1;
        else
            ready = group->isAtPlace(this, m_mainAI);
        if (group->m_wantedMemberCount > group->m_memberCount) {
            // Not all its members: a leader that cannot reach the town
            // centre in its zone makes it take those it has.
            RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
            RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (leader != NULL && townCentre != NULL
                && (unsigned short)leader->getOwnZone()
                       != (unsigned short)leader->getZone((int)townCentre->m_x, (int)townCentre->m_y)) {
                group->m_wantedMemberCount = group->m_memberCount;
                goto startGroup;
            }
            if (ready == 0)
                goto bring;
        } else if (ready == 0) {
        bring:
            group->task(this, m_mainAI, 7, 0);
        } else {
        startGroup:
            for (int i = 0; i < group->m_memberCount; i++) {
                RGE_Static_Object *member = g_game->world->getObject(group->getMember(i));
                if (member != NULL)
                    stopUnit(member->m_id, 100);
            }
            kind = group->m_type;
            if (kind == 101 || kind == 103) {
                group->m_state = 6;
            } else if (kind == 109) {
                group->m_state = 9;
            } else if (kind == 100 || kind == 102) {
                if (countTargetObjects() == 0 && group->m_type == 102) {
                    group->m_type = 103;
                    group->m_state = 6;
                } else {
                    group->m_state = 2;
                }
            } else if (kind == 108) {
                group->m_state = 21;
            }
        }
        group = group->m_next;
        m_nextGroupToStart = group->m_id;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= budget)
            return;
    }
    m_nextGroupToStart = -1;
}

// 0x529590
// 0.985 (the places are summed with Vector3's inline
// operator+= on the returned vector, read through the pointer the call
// returns). What is left: the flags word +0x1f0, which the executable clears
// in memory in each branch where this build loads it once before the test
// (bit fields score the same and test bit 1 by a byte mask, not the
// executable's shift: not them), and the scheduling of the stores around the
// zone test's call. Layout only.
int TacticalAIGroup::update(TribeTacticalAIModule *tacticalAI)
{
    Vector3 sum(0.0f, 0.0f, 0.0f);
    int targetCount = 0;
    m_flags = (m_flags & ~6) | 1;
    int count = 0;
    // The members gone, dead or of another player taken out; the others'
    // places summed. One not free keeps the group from being idle (bit 0 of
    // +0x1f0; its time kept in +0x1f4), and its target, when it attacks
    // (600), is kept (five at most); one free clears the bit 1. A selected
    // one sets the bit 2.
    for (int i = 0; i < m_memberCount; i++) {
        RGE_Static_Object *object = g_game->world->getObject(m_members[i]);
        if (object == NULL || object->getUnitAI() == NULL || object->m_hitPoints <= 0.0f
            || object->m_owner->m_index != tacticalAI->m_mainAI->m_worldPlayer->m_index) {
            removeMemberAt(i);
            i--;
            continue;
        }
        sum += object->getPositionVector();
        count++;
        if (object->m_selectionFlags == 1)
            m_flags |= 4;
        if (!tacticalAI->isFreeVillager(object->m_id)) {
            m_flags &= ~1;
            m_memberBusyTimes[i] = g_game->world->m_worldTime;
            if (object->getUnitAI()->getCurrentTarget() != -1 && object->getUnitAI()->getCurrentAction() == 600
                && targetCount < 5) {
                int j;
                for (j = 0; j < targetCount; j++) {
                    if (s_groupTargets[j] == object->getUnitAI()->getCurrentTarget())
                        break;
                }
                if (j >= targetCount) {
                    s_groupTargets[targetCount] = object->getUnitAI()->getCurrentTarget();
                    targetCount++;
                }
            }
        } else {
            m_flags &= ~2;
        }
    }
    *reinterpret_cast<Vector3 *>(&m_middleX) = sum / (float)count;
    if ((m_flags & 1) == 0)
        m_lastBusyTime = g_game->world->m_worldTime;

    // A group in state 2 that has no more members than +0x2f8 is sent
    // back to the town when its leader is of the town's zone: it waits
    // again (state 1, no target), its bit 3 set: 0.
    if (m_retreatMemberCount > 0 && m_memberCount <= m_retreatMemberCount && m_state == 2) {
        RGE_Static_Object *leader = g_game->world->getObject(m_members[0]);
        // TODO(decomp): the town's third word (+0x2544) is its row, as the
        // executable has it.
        Vector3 town = tacticalAI->m_town;
        if (leader != NULL && leader->getOwnZone() == leader->getZone((int)town.x, (int)town.z)) {
            m_targetId = -1;
            m_targetMasterId = -1;
            m_state = 1;
            m_isUnderWay = 0;
            m_flags |= 8;
            g_game->world->m_commands->sendWorkByIds(WorldPlayerIndexIncludingGaia(tacticalAI->getPlayer()), m_members,
                                                  m_memberCount, -1, -1, town.x, town.z);
            return 0;
        }
    }

    // An attack group's (100, 102) free members, idle for 3 seconds, sent
    // against the last of the members' targets they may attack and reach.
    if ((m_type == 100 || m_type == 0x66) && !groupFlag(m_flags, 1) && targetCount > 0) {
        for (int i = 0; i < m_memberCount; i++) {
            RGE_Static_Object *member = g_game->world->getObject(m_members[i]);
            if (member == NULL || member->getUnitAI() == NULL || !tacticalAI->isFreeVillager(member->m_id)
                || g_game->world->m_worldTime - m_memberBusyTimes[i] < 3000)
                continue;
            RGE_Static_Object *best = NULL;
            for (int j = 0; j < targetCount; j++) {
                RGE_Static_Object *target = g_game->world->getObject(s_groupTargets[j]);
                if (target == NULL)
                    continue;
                if (member->m_master->m_objectClass == 18 && member->getUnitAI()->canConvert(target->m_id, 0) == 0)
                    continue;
                if (member->getUnitAI()->canAttack(target) == 0)
                    continue;
                if (member->m_owner->isNeutralOf(target->m_owner)
                    && member->getUnitAI()->canAttackNeutralClass(target->m_master->m_id) == 0)
                    // TODO(decomp): the original's doing: a master id where the overrides read an
                    // object class; the executable pushes the master's +0x10 (0x529a3e).
                    continue;
                if (canReach(member, target, member->getPositionVector(), target->getPositionVector(),
                             member->getMaxRange(), NULL, -1, -1, 0, NULL, NULL) != 0)
                    best = target;
            }
            if (best != NULL)
                tacticalAI->sendToAttack(member->m_id, best->m_x, best->m_y, best->m_id, best->m_owner->m_index, NULL,
                                         0, -1, 0, 100);
        }
    }

    // Its targets (+0x18c) gone, allied or of a player who lost (+0x35 at
    // 2) taken out; then the task given up, the place kept, state 2.
    int removed = 0;
    for (int i = 0; i < m_targetCount; i++) {
        RGE_Static_Object *object = g_game->world->getObject(m_targets[i]);
        if (object == NULL || tacticalAI->m_mainAI->m_worldPlayer->isAllyOf(object->m_owner) == 1
            || object->m_owner->m_gameStatus == 2) {
            removeTarget(m_targets[i]);
            i--;
            removed = 1;
        }
    }
    if (removed == 1) {
        resetTask(1);
        m_state = 2;
    }
    return 1;
}

// 0x529c00
int TribeTacticalAIModule::update(int unk)
{
    // Every number 99 of minutes: the attack groups' sizes grown, the
    // minimum (16) by the number 93 and the maximum (26) by 94, neither
    // below 0 and the minimum not above the maximum.
    TribeMainDecisionAIModule *mainAI = m_mainAI;
    if ((unsigned int)(mainAI->m_worldPlayer->m_world->m_worldTime - m_lastAttackGrowthTime)
        > (unsigned int)(m_strategicNumbers[99] * 60000)) {
        m_strategicNumbers[26] += m_strategicNumbers[94];
        int maximum = m_strategicNumbers[26];
        if (m_strategicNumbers[26] < 0) {
            m_strategicNumbers[26] = 0;
            maximum = 0;
        }
        m_strategicNumbers[16] += m_strategicNumbers[93];
        int minimum = m_strategicNumbers[16];
        if (m_strategicNumbers[16] < 0) {
            m_strategicNumbers[16] = 0;
            minimum = 0;
        }
        if (minimum > maximum)
            m_strategicNumbers[16] = maximum;
        m_lastAttackGrowthTime = mainAI->m_worldPlayer->m_world->m_worldTime;
    }
    // With the number 239 set, the town is put about the middle of the
    // map (3 tiles either way at random).
    // TODO(decomp): the row goes into the place's third word (+0x2544),
    // not its second, as the executable has it.
    if (m_strategicNumbers[239] > 0) {
        int offset = debug_rand(__FILE__, 2124) % 6 - 3;
        m_town.x = (float)(m_mainAI->m_worldPlayer->m_world->m_map->m_width / 2 + offset);
        offset = debug_rand(__FILE__, 2125) % 6;
        mainAI = m_mainAI;
        m_town.z = (float)(mainAI->m_worldPlayer->m_world->m_map->m_height / 2 - 3 + offset);
    }
    mainAI->m_informationAI.m_takenFarms.m_count = 0;
    m_attackedThisTurn.m_count = 0;
    if (m_mainAI->m_worldPlayer->m_world->m_worldTime / 1000 >= (unsigned int)m_strategicNumbers[104])
        requestAttack(2);

    // The players to fight and to spare.
    int enemy = m_mainAI->m_diplomacyAI.chooseEnemy(m_strategicNumbers[124], m_strategicNumbers[128],
                                                    m_strategicNumbers[188], m_strategicNumbers[195]);
    int ally = m_mainAI->m_diplomacyAI.chooseFriend(m_strategicNumbers[124], m_strategicNumbers[128]);
    m_targetPlayers.m_count = 0;
    int target = m_strategicNumbers[249];
    if (target > 0)
        m_targetPlayers.addUnique(target);
    else if (target == 0)
        m_targetPlayers.add(enemy);
    m_sparedPlayers.m_count = 0;
    m_sparedPlayers.addUnique(m_mainAI->m_worldPlayer->m_index);
    if (enemy != ally)
        m_sparedPlayers.addUnique(ally);

    // The relations it asks for: war on the enemy and alliance with the
    // friend once their feelings pass 74, alliance with a player liked
    // more than the number 29, neutrality with the others (each only when
    // the player's feelings are unbounded).
    for (int i = 1; i < (int)m_mainAI->m_worldPlayer->m_world->m_players.size(); i++) {
        if (i == m_mainAI->m_worldPlayer->m_index)
            continue;
        if (i == enemy) {
            if (m_mainAI->m_diplomacyAI.isEnemy(i) == 0 && m_mainAI->m_diplomacyAI.isUnbounded(i) != 0
                && m_mainAI->m_diplomacyAI.getFeeling(i, 0) > 74)
                m_mainAI->m_diplomacyAI.requestRelation(i, 3);
        } else if (i == ally) {
            if (m_mainAI->m_diplomacyAI.isAlly(i) == 0 && m_mainAI->m_diplomacyAI.isUnbounded(i) != 0
                && m_mainAI->m_diplomacyAI.getFeeling(i, 2) > 74)
                m_mainAI->m_diplomacyAI.requestRelation(i, 0);
        } else if (m_mainAI->m_diplomacyAI.getFeeling(i, 2) > m_strategicNumbers[29]
                   && m_mainAI->m_diplomacyAI.isUnbounded(i) != 0) {
            if (m_mainAI->m_diplomacyAI.isAlly(i) == 0)
                m_mainAI->m_diplomacyAI.requestRelation(i, 0);
        } else if (m_mainAI->m_diplomacyAI.isNeutral(i) == 0 && m_mainAI->m_diplomacyAI.isUnbounded(i) != 0) {
            m_mainAI->m_diplomacyAI.requestRelation(i, 1);
        }
    }

    runSteps();
    m_sentUnits.m_count = 0;
    m_sentHunters.m_count = 0;
    m_gatherPlan.clear();
    return 1;
}

// 0x52a090
void TribeTacticalAIModule::runAttackingGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 2)
        return;
    RGE_Static_Object *target = m_mainAI->getObject(group->m_targetId);
    if (target != NULL && target->m_state <= 2 && !(0.0f >= target->m_hitPoints)
        && m_mainAI->m_worldPlayer->isAllyOf(target->m_owner) != true) {
        RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
        if (leader != NULL) {
            unsigned char seen = target->get_visible(leader->m_owner);
            if ((seen != 0 && (seen != 0x80 || target->m_master->m_fogVisibility != 0))
                || target->m_master->m_masterType == 80) {
                if (group->testFlag(0) != true)
                    return;
                if (canReach(leader, target, leader->getPositionVector(), target->getPositionVector(), 0.0f, NULL,
                             -1, -1, 0, NULL, NULL)
                    != 0) {
                    group->m_state = 2;
                    group->task(this, m_mainAI, 2, 1);
                    return;
                }
            }
        }
        group->resetTask(1);
        return;
    }
    int targets = group->m_targetCount;
    group->resetTask(1);
    group->task(this, m_mainAI, 1, 1);
    if (targets > 0)
        group->m_state = 2;
}

// 0x52a250
// 0.946 (the transport, the carrier's
// actions and the leader one-element arrays, levers ag, cs; two attempts): the calls, their arguments, the tests and the
// stores are the executable's in order; frame slots and registers (the
// places copied through the SSE registers there) otherwise.
void TribeTacticalAIModule::runLandingGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 14)
        return;
    TacticalAIGroup *transport[1] = {findGroup(group->m_transportGroupId, -1, -1, -1)};
    if (transport[0] != NULL) {
        RGE_Static_Object *carrier = m_mainAI->getObject(transport[0]->getMember(0));
        if (carrier != NULL && carrier->getUnitAI() != NULL
            && carrier->m_owner->m_index == m_mainAI->m_worldPlayer->m_index) {
            int noneAboard = 1;
            int allAboard = 1;
            for (int i = 0; i < group->m_memberCount; i++) {
                RGE_Static_Object *member = m_mainAI->getObject(group->getMember(i));
                if (member == NULL || member->getUnitAI() == NULL)
                    continue;
                if (member->m_carrier != NULL) {
                    noneAboard = 0;
                    continue;
                }
                allAboard = 0;
                RGE_Static_Object *target = m_mainAI->getObject(group->m_targetId);
                if (group->m_type == 100 && target != NULL) {
                    if (member->getUnitAI() != NULL) {
                        int targetId = group->m_targetId;
                        if (member->getUnitAI()->getCurrentTarget() != targetId
                            && member->canReachObject(group->m_targetId, member->getMaxRange(), NULL, -1, -1, 0) == 1)
                            sendToAttack(member->m_id, group->m_targetX, group->m_targetY, group->m_targetId, -1, NULL,
                                         0, -1, 0, 100);
                    }
                } else if (member->getUnitAI()->getOrder() != 0x2c6) {
                    stopUnit(member->m_id, 100);
                }
            }
            if (allAboard == 1 || (allAboard == 0 && noneAboard == 0)) {
                RGE_Action_List *actions[1] = {((RGE_Action_Object *)carrier)->m_actions};
                if (actions[0]->hasActions() && actions[0]->getAction()->m_state != 2)
                    return;
                sendToUnload(carrier->m_id, transport[0]->m_targetX + 0.5f, transport[0]->m_targetY + 0.5f);
                transport[0]->m_state = 10;
                return;
            }
            if (noneAboard == 0)
                return;
            transport[0]->m_targetId = -1;
            transport[0]->m_targetMasterId = -1;
            transport[0]->m_state = 1;
            transport[0]->m_isUnderWay = 0;
            RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            if (townCentre != NULL)
                sendToPlace(carrier->m_id, townCentre->m_x, townCentre->m_y, 1.0f, 50);
            group->m_transportGroupId = -1;
            group->m_path.m_pointCount = 0;
            if (group->m_type == 100) {
                RGE_Static_Object *target = m_mainAI->getObject(group->m_targetId);
                RGE_Static_Object *leader[1] = {m_mainAI->getObject(group->getMember(0))};
                if (leader[0] != NULL && target != NULL
                    && canReach(leader[0], target, leader[0]->getPositionVector(), target->getPositionVector(),
                                leader[0]->getMaxRange(), NULL, -1, -1, 0, NULL, NULL)
                           == 0) {
                    group->m_targetId = -1;
                    group->m_targetCount = 0;
                    group->m_targetMasterId = -1;
                    group->m_state = 1;
                    group->m_isUnderWay = 0;
                    group->m_path.m_pointCount = 0;
                    return;
                }
                group->m_state = 2;
                group->task(this, m_mainAI, 2, 1);
                return;
            }
            group->m_placeX = group->m_targetX;
            group->m_placeY = group->m_targetY;
            group->m_placeZ = group->m_targetZ;
            group->m_isUnderWay = 0;
            group->m_state = 1;
            group->task(this, m_mainAI, 1, 1);
            return;
        }
    }
    group->m_targetId = -1;
    group->m_targetCount = 0;
    group->m_targetMasterId = -1;
    group->m_state = 1;
    group->m_isUnderWay = 0;
}

// 0x52a720
void TribeTacticalAIModule::runLoadingGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 13)
        return;
    TacticalAIGroup *transport = findGroup(group->m_transportGroupId, -1, -1, -1);
    if (transport != NULL) {
        RGE_Static_Object *carrier = m_mainAI->getObject(transport->getMember(0));
        if (carrier != NULL) {
            if (!carrier->hasRoomFor(m_mainAI->getObject(group->getMember(0))))
                group->splitOffUnboarded(this);
            unsigned char zone = 0xff;
            int allAboard = 1;
            for (int i = 0; i < group->m_memberCount; i++) {
                RGE_Static_Object *member = m_mainAI->getObject(group->getMember(i));
                if (member == NULL || member->getUnitAI() == NULL)
                    continue;
                if (i == 0)
                    zone = (unsigned char)member->getZoneCopy((int)group->m_targetX, (int)group->m_targetY);
                if (member->m_carrier != NULL) {
                    if (member->m_carrier->m_id == carrier->m_id) {
                        if (member->getUnitAI()->getCurrentAction() != -1)
                            stopUnit(member->m_id, 100);
                        continue;
                    }
                } else if (carrier->hasRoomFor(member)) {
                    if (member->m_carrier == NULL) {
                        allAboard = 0;
                        if (member->getUnitAI()->getOrder() != 700 && member->getUnitAI()->getOrder() != 0x2cd)
                            loadInto(member->m_id, carrier->m_id);
                    }
                    continue;
                }
                group->removeMember(member->m_id);
            }
            if (allAboard == 0)
                return;
            TribeInformationPoint landing;
            if (m_mainAI->m_informationAI.findLandingPlace((int)group->m_targetX, (int)group->m_targetY, &landing,
                                                           group->m_targetId, 30, group->getMember(0), carrier->m_id)
                == 0) {
                landing.x = (int)group->m_targetX;
                landing.y = (int)group->m_targetY;
            }
            sendToUnload(carrier->m_id, (float)landing.x + 0.5f, (float)landing.y + 0.5f);
            transport->m_targetZ = -1.0f;
            transport->m_state = 10;
            transport->m_targetMasterId = zone;
            transport->m_targetX = (float)landing.x;
            transport->m_targetY = (float)landing.y;
            group->m_state = 14;
            group->task(this, m_mainAI, 15, 1);
            return;
        }
    }
    group->m_targetId = -1;
    group->m_targetCount = 0;
    group->m_targetMasterId = -1;
    group->m_state = 1;
    group->m_isUnderWay = 0;
}

// 0x52aa40
void TribeTacticalAIModule::runExploringGroup(TacticalAIGroup *group)
{
    if (group != NULL && group->m_state == 6 && (group->m_flags & 1) != 0
        && (unsigned int)(m_mainAI->m_worldPlayer->m_world->m_worldTime - group->m_lastBusyTime) / 1000
               > (unsigned int)m_strategicNumbers[76]) {
        group->m_state = 6;
        group->task(this, m_mainAI, 6, 1);
    }
}

// 0x52aab0
void TribeTacticalAIModule::runRelicGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 19)
        return;
    for (int i = 0; i < group->m_memberCount; i++) {
        RGE_Static_Object *member = m_mainAI->getObject(group->m_members[i]);
        if (member != NULL && member->m_master->m_objectClass == 43) {
            group->m_state = 20;
            return;
        }
    }
    RGE_Static_Object *target = g_game->world.get()->getObject(group->m_targetId);
    if (target == NULL || target->m_carrier != NULL)
        removeGroup(group->m_id);
    else if ((group->m_flags & 1) != 0
             && (unsigned int)(m_mainAI->m_worldPlayer->m_world->m_worldTime - group->m_lastBusyTime) >= 3000) {
        group->m_state = 19;
        group->task(this, m_mainAI, 19, 1);
    }
}

// 0x52abb0
void TribeTacticalAIModule::runWanderingGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 18)
        return;
    unsigned int elapsed = m_mainAI->m_worldPlayer->m_world->m_worldTime - group->m_wanderStartTime;
    if (((group->m_flags & 1) != 0 && elapsed > 500) || elapsed > 15000) {
        group->m_state = 1;
        group->task(this, m_mainAI, 1, 1);
        group->m_flags &= ~0x20;
    }
}

// 0x52ac20
void TribeTacticalAIModule::runRelicCarrierGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 20)
        return;
    int id = group->getMember(0);
    RGE_Static_Object *leader = m_mainAI->getObject(id);
    if (leader != NULL && leader->m_master->m_objectClass != 43) {
        removeGroup(group->m_id);
        return;
    }
    if (isFreeVillager(id)) {
        int monastery = leader == NULL ? -1 : m_mainAI->m_informationAI.findNearestMonastery(leader->m_x, leader->m_y);
        RGE_Static_Object *object = m_mainAI->getObject(monastery);
        if (object != NULL) {
            group->m_targetId = object->m_id;
            group->task(this, m_mainAI, 16, 1);
        }
    }
}

// 0x52acf0
// 0.928 (ifflip: the known transport first):
// the calls, their arguments, the tests and the stores are the
// executable's in order; the executable guards its frame with a cookie
// (for the place it passes by address; neither this struct nor an array
// of two ints gets one here) and returns from the transport's absence at
// its end (two attempts; layout only).
void TribeTacticalAIModule::runBoardingGroup(TacticalAIGroup *group)
{
    if (group == NULL || group->m_state != 11)
        return;
    TacticalAIGroup *transport;
    if (group->m_transportGroupId != -1) {
        transport = findGroup(group->m_transportGroupId, -1, -1, -1);
    } else {
        RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
        if (leader == NULL)
            return;
        TribeInformationPoint place;
        place.x = (int)leader->m_x;
        place.y = (int)leader->m_y;
        transport = findNearestGroup(104, 1, -1, &place, (unsigned int)-1);
        if (transport == NULL)
            transport = findNearestGroup(104, 0, -1, &place, (unsigned int)-1);
        if (transport != NULL) {
            group->m_transportGroupId = transport->m_id;
            group->m_transportGroupType = transport->m_type;
            transport->m_state = 10;
            transport->m_isUnderWay = 1;
            transport->m_transportGroupId = group->m_id;
        }
    }
    if (transport == NULL) {
        group->m_transportGroupId = -1;
        group->m_transportGroupType = -1;
        return;
    }
    // The carrier is the transport's first member (argsrcscan: `mov ecx`
    // from the transport before 0x52add7), asked whether it takes the
    // group's first; not the group's first as the carrier, asking it
    // about itself.
    RGE_Static_Object *carrier = m_mainAI->getObject(transport->getMember(0));
    if (carrier == NULL || carrier->hasRoomFor(m_mainAI->getObject(group->getMember(0)))) {
        int loading = 0;
        if (carrier != NULL) {
            for (int i = 0; i < group->m_memberCount; i++) {
                RGE_Static_Object *member = m_mainAI->getObject(group->getMember(i));
                if (member != NULL && member->getUnitAI() != NULL && member->m_carrier != carrier
                    && member->getUnitAI()->getCurrentAction() == -1) {
                    loading = 1;
                    loadInto(member->m_id, carrier->m_id);
                }
            }
            if (loading != 0)
                return;
        }
    }
    group->m_state = 13;
}

// 0x52b180
bool TribeTacticalAIModule::isFastUnit(RGE_Static_Object *object)
{
    if (object == NULL || ((TRIBE_Master_Combat_Object *)object->m_master)->m_heroMode != 0)
        return false;
    if (object->getSpeed() < 0.81f)
        return false;
    return true;
}

// 0x52b1c0
TacticalAIEntry *TribeTacticalAIModule::addGatherer(int id)
{
    if (id == -1) {
        log("ERROR adding gatherer id -1.");
        return NULL;
    }
    int empty = -1;
    for (int i = 0; i < 250; i++) {
        if (m_gathererEntries[i].m_id == -1 && empty == -1)
            empty = i;
        else if (m_gathererEntries[i].m_id == id)
            return &m_gathererEntries[i];
    }
    if (empty == -1)
        return NULL;
    TacticalAIEntry *entry = &m_gathererEntries[empty];
    entry->m_id = id;
    entry->m_targetId = -1;
    entry->m_taskTime = 0;
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object != NULL && object->getActionTarget() != 0)
        entry->m_taskTime = m_mainAI->m_worldPlayer->m_world->getTime();
    m_gathererCount++;
    return entry;
}

// 0x52b2a0
void TribeTacticalAIModule::addWaypoint(int id, int x, int y)
{
    unsigned short waypoint[1][3];
    waypoint[0][0] = (unsigned short)x;
    waypoint[0][1] = (unsigned short)y;
    waypoint[0][2] = 1;
    m_mainAI->m_worldPlayer->sendAddWaypoints(id, waypoint, 1);
}

// 0x52b300
void TribeTacticalAIModule::attackNow()
{
    for (int pass = 0; pass < 2; pass++) {
        int count;
        if (pass == 0) {
            if (m_strategicNumbers[227] <= 0)
                continue;
            count = (int)ceil((float)m_strategicNumbers[227] * (float)collectFreeSoldiers() / 100.0f);
        } else {
            if (pass == 1 && m_strategicNumbers[228] <= 0)
                continue;
            count = (int)ceil((float)m_strategicNumbers[228] * (float)collectFreeWarships() / 100.0f);
        }
        g_orderGroupCount = 0;
        g_unitGrouping.groupUnits(&m_freeUnits, count, (float)m_strategicNumbers[230], false, this);
        int added = 0;
        for (int i = 0; i < g_unitGrouping.m_groupCount; i++) {
            int *units = g_unitGrouping.getGroup(i);
            int size = g_unitGrouping.getGroupSize(i);
            if (units == NULL || size <= 0)
                continue;
            TacticalAIGroup *group = newGroup(1);
            if (group == NULL)
                break;
            group->m_targetId = -1;
            group->m_targetMasterId = -1;
            group->m_state = 1;
            group->m_isUnderWay = 0;
            group->m_type = (pass != 0) * 2 + 100;
            group->m_flags |= 8;
            for (int j = 0; j < size && added < count; j++, added++) {
                group->addMember(units[j]);
                stopUnit(units[j], 100);
            }
            group->m_wantedMemberCount = group->m_memberCount;
            if (m_mainAI->m_worldPlayer->m_world->getGameOptions()->getDifficulty().pointer->m_id >= 3)
                group->m_retreatMemberCount = group->m_memberCount / 2;
        }
    }
}

// 0x52b5a0
TacticalAIGroup *TribeTacticalAIModule::findNearestGroup(int kind, int state, int range, TribeInformationPoint *place,
                                                          unsigned int zone)
{
    TacticalAIGroup *nearest = NULL;
    int nearestDistance = -1;
    for (TacticalAIGroup *group = m_groups.m_next; group != &m_groups && group != NULL; group = group->m_next) {
        if ((kind == -1 || group->m_type == kind) && (state == -1 || group->m_state == state)) {
            if (kind == 104) {
                int free = 1;
                for (TacticalAIGroup *other = m_groups.m_next; other != &m_groups && other != NULL && free;
                     other = other->m_next) {
                    if (other->m_transportGroupId == group->m_id)
                        free = 0;
                }
                if (!free)
                    continue;
            }
            if (zone != (unsigned int)-1) {
                RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
                if (leader == NULL || (unsigned short)leader->getOwnZone() != zone)
                    continue;
            }
            int dy = place->y - (int)group->m_placeY;
            int dx = place->x - (int)group->m_placeX;
            int distance = (int)(float)sqrt((float)(dx * dx + dy * dy));
            if ((distance < range && nearestDistance == -1) || range == -1 || distance < nearestDistance) {
                nearestDistance = distance;
                nearest = group;
            }
        }
    }
    return nearest;
}

// 0x52b700
int TribeTacticalAIModule::buildingTargetValue(short master)
{
    switch (master) {
    case 12:
    case 45:
    case 49:
    case 87:
    case 101:
    case 104:
        return 500;
    case 50:
    case 199:
        return 10;
    case 68:
        return 40;
    case 70:
        return 250;
    case 72:
        return 2;
    case 79:
        return 2000;
    case 82:
        return 10000;
    case 84:
        return 100;
    case 103:
    case 209:
        return 20;
    case 109:
        return 1000;
    case 117:
    case 155:
        return 3;
    case 234:
        return 3000;
    case 235:
        return 4000;
    case 236:
        return 5000;
    case 276:
        return 20000;
    case 487:
        return 4;
    case 562:
        return 30;
    case 584:
        return 50;
    case 598:
        return 5;
    case 1187:
        return 10;
    }
    return -1;
}

// 0x52b930
int TribeTacticalAIModule::isDoingAction(int id, int action)
{
    RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(id);
    if (object != NULL && object->getUnitAI() != NULL && object->getUnitAI()->getCurrentAction() == action)
        return 1;
    return 0;
}

// 0x52b980
int TribeTacticalAIModule::priorityFor(float distance)
{
    int priority = (int)((float)m_strategicNumbers[34] / distance);
    if (priority > 99)
        priority = 99;
    return priority;
}

// 0x52b9b0
int TribeTacticalAIModule::canHelp(int index, RGE_Static_Object *target)
{
    if (target == NULL || (m_gathererEntries[index].m_resource != 0 && m_gathererEntries[index].m_resource != -1))
        return 0;
    RGE_Static_Object *object = m_mainAI->getObject(m_gathererEntries[index].m_id);
    if (object == NULL || object->getUnitAI() == NULL)
        return 0;
    RGE_Static_Object *hunted = g_game->world->getObject(object->getUnitAI()->getCurrentTarget());
    if (hunted != NULL && TribeInformationAIModule::isBoar(hunted->m_master->m_id) && hunted->m_state == 2)
        return 0;
    if (m_sentUnits.containsValue(object->m_id) != true
        && object->distance_squared_to(target) < (float)(m_strategicNumbers[235] * m_strategicNumbers[235]))
        return 1;
    return 0;
}

// 0x52baa0
void TribeTacticalAIModule::clearBuildingPlace(int id)
{
    unsigned int now = m_mainAI->m_worldPlayer->m_world->m_worldTime;
    if (now - m_lastClearBuildingPlaceTime < 3000)
        return;
    m_lastClearBuildingPlaceTime = now;
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object == NULL)
        return;
    moveAwayFrom(object, object->m_master->m_id == 45 ? &m_warships : &m_soldiers, 3.0f,
                 object->m_master->m_id == 45 ? 8.0f : 4.0f);
}

// 0x52bb40
void TribeTacticalAIModule::clearLanding(int id)
{
    unsigned int now = m_mainAI->m_worldPlayer->m_world->m_worldTime;
    if (now - m_lastClearLandingTime < 3000)
        return;
    m_lastClearLandingTime = now;
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object == NULL)
        return;
    if (m_mainAI->m_worldPlayer->m_world->m_map->terrainAt((unsigned short)(int)object->m_x,
                                                           (unsigned short)(int)object->m_y)
        != 2)
        return;
    static_cast<TRIBE_Command *>(m_mainAI->m_worldPlayer->m_world->m_commands)
        ->sendUnload(&object, 1, object->m_x, object->m_y, 0, -1);
    moveAwayFrom(object, &m_soldiers, 2.0f, 5.0f);
    moveAwayFrom(object, &m_villagers, 2.0f, 5.0f);
}

// 0x520e70
// TacticalAIList's implicit destructor (its targets' array, +0x0, let go),
// kept out of line: only the unwinding of the tactical AI's constructors
// calls it, for the member at +0x2180. Claimed as ManagedArray<int>'s
// destructor it scores 0.296: that copy has no exception
// frame; the class's own destructor keeps the frame (state -1 around the
// member's delete[]) as the executable's does.
KEPT_OUT_OF_LINE_CALLED(TacticalAIList::~TacticalAIList);
