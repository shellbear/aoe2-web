// aiemomd.cpp: the emotional AI (aiemomd.h). Partly reconstructed: the
// constructor of a new game, the destructor, the main AI's setter and the
// personalities, the save (slot 15) and the load constructor.
//
// Original path: not known; game/ai/aiemomd.cpp is provisional. The
// instance of the copy of a text into 30 characters (0x4d06b0, ucs2utf8.h's
// CopyText) in front of it is claimed here.
//
// Not written here (the compiler's):
//   0x4d0b10               the deleting destructor

#include "game/ai/aiemomd.h"

#include "ucs2utf8.h"

#include <string.h>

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

// 0x4d06b0
template
void CopyText<30>(char (&buffer)[30], const char *text);

// 0x4d06d0
// The load: what the save (slot 15) writes; the names are set once the
// emotions are read.
EmotionalAIModule::EmotionalAIModule(int player, Result *result, Stream *stream)
    : AIModule("Emotional AI", 1004, player, 0)
{
    m_mainAI = NULL;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad324);
    if (result->failure)
        return;
    for (int i = 0; i < 6; i++) {
        *result = stream->Read(&m_emotions[i], 4);
        if (result->failure)
            return;
    }
    CopyText(m_emotionNames[0], "Aggressive");
    CopyText(m_emotionNames[1], "Compassionate");
    CopyText(m_emotionNames[2], "Defensive");
    CopyText(m_emotionNames[3], "Friendly");
    CopyText(m_emotionNames[4], "Passive");
    CopyText(m_emotionNames[5], "Vengeful");
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad328);
}

// 0x4d0990
EmotionalAIModule::EmotionalAIModule(int unused, int player) : AIModule("Emotional AI", 1004, player, unused)
{
    m_mainAI = NULL;
    m_emotions[0] = 49;
    m_emotions[1] = 49;
    m_emotions[2] = 49;
    m_emotions[3] = 49;
    m_emotions[4] = 49;
    m_emotions[5] = 49;
    CopyText(m_emotionNames[0], "Aggressive");
    CopyText(m_emotionNames[1], "Compassionate");
    CopyText(m_emotionNames[2], "Defensive");
    CopyText(m_emotionNames[3], "Friendly");
    CopyText(m_emotionNames[4], "Passive");
    CopyText(m_emotionNames[5], "Vengeful");
}

// 0x4d0ab0, 0x4d0b10 (deleting)
EmotionalAIModule::~EmotionalAIModule()
{
    m_mainAI = NULL;
}

// 0x4d0440 (the diplomacy AI's body, folded)
void EmotionalAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x4d0b40
// Exact: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: a marker, the six emotions, a marker.
Result EmotionalAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad324));
    for (int i = 0; i < 6; i++)
        RESULT_CHECK(stream->Write(&m_emotions[i], 4));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad328));
    return Result();
}

// 0x4d0e10
// The cases in the executable's order (0, 4, 1, 3, 2, 5).
void EmotionalAIModule::setPersonality(int personality)
{
    switch (personality) {
    case 0:
        m_emotions[0] = 100;
        m_emotions[1] = 10;
        m_emotions[3] = 10;
        m_emotions[2] = 0;
        m_emotions[5] = 70;
        m_emotions[4] = 10;
        break;
    case 4:
        m_emotions[0] = 20;
        m_emotions[4] = 100;
        m_emotions[1] = 70;
        m_emotions[3] = 50;
        m_emotions[2] = 60;
        m_emotions[5] = 0;
        break;
    case 1:
        m_emotions[0] = 10;
        m_emotions[4] = 50;
        m_emotions[1] = 100;
        m_emotions[3] = 80;
        m_emotions[2] = 50;
        m_emotions[5] = 0;
        break;
    case 3:
        m_emotions[0] = 10;
        m_emotions[4] = 50;
        m_emotions[1] = 70;
        m_emotions[3] = 100;
        m_emotions[2] = 50;
        m_emotions[5] = 20;
        break;
    case 2:
        m_emotions[0] = 20;
        m_emotions[4] = 60;
        m_emotions[1] = 50;
        m_emotions[3] = 50;
        m_emotions[2] = 100;
        m_emotions[5] = 10;
        break;
    case 5:
        m_emotions[0] = 90;
        m_emotions[1] = 0;
        m_emotions[3] = 30;
        m_emotions[2] = 50;
        m_emotions[5] = 100;
        m_emotions[4] = 10;
        break;
    }
}
