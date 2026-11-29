// aifact.cpp: a fact an AI script can test (aifact.h).
//
// Original path: not known (provisional). The file runs from 0x4d6150 to
// 0x4d6210, behind aiexpert.cpp and in front of the information AI's file
// (0x4d62e0).

#include "game/ai/aifact.h"

#include <stddef.h>

// 0x4d6150
AIFact::AIFact()
{
    m_kind = 0;
    m_evaluated = 0;
    m_value = 0;
    m_argumentCount = 0;
    m_function = NULL;
    *(int *)unk_0x14 = 0;
}

// 0x4d6180
AIFact::~AIFact()
{
    m_function = NULL;
}

// 0x4d6190
void AIFact::update(int)
{
    if (m_kind == 3)
        m_value = m_function();
}

// 0x4d61b0
int AIFact::getArgumentCount()
{
    return (unsigned char)m_argumentCount;
}

// 0x4d61c0
void AIFact::set(int kind, char argumentCount, AIFactFunction function, char unk1, char unk2, char unk3, char unk4)
{
    m_kind = kind;
    m_argumentCount = argumentCount;
    m_function = function;
    unk_0x14[0] = unk1;
    unk_0x14[1] = unk2;
    unk_0x14[2] = unk3;
    unk_0x14[3] = unk4;
    m_evaluated = 0;
    m_value = 0;
}

// 0x4d6200
void AIFact::reset()
{
    if (m_kind == 2)
        m_evaluated = 0;
}

// 0x4d6210
int AIFact::evaluate(int a, int b, int c, int d)
{
    switch (m_kind) {
    case 1:
        switch ((unsigned char)m_argumentCount) {
        case 0:
            return m_value = m_function();
        case 1:
            return m_value = ((int (*)(int))m_function)(a);
        case 2:
            return m_value = ((int (*)(int, int))m_function)(a, b);
        case 3:
            return m_value = ((int (*)(int, int, int))m_function)(a, b, c);
        case 4:
            m_value = ((int (*)(int, int, int, int))m_function)(a, b, c, d);
            break;
        }
        break;
    case 2:
        if (m_evaluated == 0) {
            m_value = m_function();
            m_evaluated = 1;
            return m_value;
        }
        break;
    case 3:
        return m_value;
    }
    return m_value;
}
