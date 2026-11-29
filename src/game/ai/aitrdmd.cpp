// aitrdmd.cpp: the trade AI (aitrdmd.h). Partly reconstructed: the
// constructor of a new game, the destructor, the main AI's setter and the
// save (slot 15), and the load constructor, next to the save's.
//
// Original path: not known; game/ai/aitrdmd.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x4d8150               the deleting destructor

#include "game/ai/aitrdmd.h"

#include "Decomp/Placeholders.h"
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

// 0x4d7ee0
// The load: what the save (slot 15) writes, two markers.
TradeAIModule::TradeAIModule(int player, Result *result, Stream *stream) : AIModule("Trade AI", 1010, player, 0)
{
    m_mainAI = NULL;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad334);
    if (!result->failure)
        *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad338);
}

// 0x4d8080
TradeAIModule::TradeAIModule(int unused, int player) : AIModule("Trade AI", 1010, player, unused)
{
    m_mainAI = NULL;
}

// 0x4d80f0, 0x4d8150 (deleting)
TradeAIModule::~TradeAIModule()
{
    m_mainAI = NULL;
}

// 0x4d0440 (the diplomacy AI's body, folded)
void TradeAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x4d8180
// Exact: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: two markers, nothing between.
Result TradeAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad334));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad338));
    return Result();
}
