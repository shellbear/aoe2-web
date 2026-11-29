// aiaction.cpp: an action an AI script can name (aiaction.h).
//
// Original path: not known (provisional). The file runs from 0x4c87c0 to
// 0x4c88b0, in front of the AI's items (BaseItem, 0x4c88f0).
//
// The counted copy of a text into an array of 0x40 bytes behind it
// (0x4c88d0) is claimed in aibaseitem.cpp.

#include "game/ai/aiaction.h"

#include <stddef.h>

// 0x4c87c0
AIAction::AIAction()
{
    m_argumentCount = 0;
    m_function = NULL;
    *(int *)unk_0x8 = 0;
}

// 0x4c87e0
AIAction::~AIAction()
{
    m_function = NULL;
}

// 0x4c87f0
void AIAction::execute(int a, int b, int c, int d)
{
    switch ((unsigned char)m_argumentCount) {
    case 0:
        m_function();
        break;
    case 1:
        ((void (*)(int))m_function)(a);
        break;
    case 2:
        ((void (*)(int, int))m_function)(a, b);
        break;
    case 3:
        ((void (*)(int, int, int))m_function)(a, b, c);
        break;
    case 4:
        ((void (*)(int, int, int, int))m_function)(a, b, c, d);
        break;
    }
}

// 0x4c8870
int AIAction::getArgumentCount()
{
    return (unsigned char)m_argumentCount;
}

// 0x4c8880
void AIAction::set(char argumentCount, AIActionFunction function, char unk1, char unk2, char unk3, char unk4)
{
    m_argumentCount = argumentCount;
    m_function = function;
    unk_0x8[0] = unk1;
    unk_0x8[1] = unk2;
    unk_0x8[2] = unk3;
    unk_0x8[3] = unk4;
}
