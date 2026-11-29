// tairesmd.cpp: the game's resource AI (tairesmd.h). Partly reconstructed:
// the constructor of a new game, the destructor, the main AI's setter and
// the player's resources and whether it can pay a cost, the save (slot
// 15) and the load constructor.
//
// Original path: not known; game/ai/tairesmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x5179b0               the deleting destructor
//   0x517cd0               strcat_s<0x100>, the C runtime's template
//   0x517d10               std::vector<std::string>'s growth
//   0x517f10               its strings moved along
//   0x517fd0               one string moved
//   0x518010               std::vector<std::string>'s insertion

#include "game/ai/tairesmd.h"

#include "ucs2utf8.h"

#include "Decomp/Placeholders.h"
#include "game/ai/airesitem.h"
#include "game/ai/taimdmd.h"
#include "game/world/worldplayer.h"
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

// 0x5176e0
// The load: what the save (slot 15) writes. 0.930: the calls, tests and
// stores are the executable's in its order; frame slots and register
// choices differ (layout only).
TribeResourceAIModule::TribeResourceAIModule(int player, Result *result, Stream *stream)
    : AIModule("ResAI", 1007, player, 0)
{
    m_mainAI = NULL;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad35c);
    if (result->failure)
        return;
    *result = stream->Read(&m_resourceCount, 4);
    if (result->failure)
        return;
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad360);
}

// 0x5178e0
TribeResourceAIModule::TribeResourceAIModule(int unused, int player, int unk, int unused1, int unused2,
                                             int unused3)
    : AIModule("Resource AI", 1007, player, unused)
{
    m_mainAI = NULL;
    m_resourceCount = unk;
}

// 0x517960, 0x5179b0 (deleting)
TribeResourceAIModule::~TribeResourceAIModule()
{
}

// 0x5179e0
int TribeResourceAIModule::getResource(int resource)
{
    if (resource >= 0 && resource < m_resourceCount)
        return (int)m_mainAI->m_worldPlayer->m_attributes[resource];
    return -1;
}

// 0x517a20
int TribeResourceAIModule::canAfford(ResourceItem *cost)
{
    if (cost != NULL && m_resourceCount == cost->getCount()) {
        for (int i = 0; i < cost->getCount(); i++) {
            if (m_mainAI->m_worldPlayer->m_attributes[i] < (float)cost->getAmount(i))
                return 0;
        }
        return 1;
    }
    return 0;
}

// 0x517aa0
// Exact: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: a marker, the number of resources, a marker.
Result TribeResourceAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad35c));
    RESULT_CHECK(stream->Write(&m_resourceCount, 4));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad360));
    return Result("", 0);
}

// 0x517cf0
template
void CopyText<15>(char (&buffer)[15], const char *text);

// 0x4d0440 (the diplomacy AI's body, folded)
void TribeResourceAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}
