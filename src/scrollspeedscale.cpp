// scrollspeedscale.cpp: the scale of the scroll speed (scrollspeedscale.h).
//
// Original path: not known (provisional). Its three functions lie at
// 0x7d4920 to 0x7d4980, behind main.cpp's code, in the order of their
// decorated names (the constructor, getSpeed, positions); the bounds of the
// unit around them are not settled (small classes' functions surround it,
// from 0x7d4720 to context.cpp's at 0x7d4f30).

#include "scrollspeedscale.h"

// 0x7d4920
ScrollSpeedScale::ScrollSpeedScale() : m_highest(95), unk_0x8(0.0015f)
{
}

// 0x7d4940
int ScrollSpeedScale::getSpeed(int position)
{
    if (position < 0 || position > m_highest)
        position = m_highest / 2;
    return 100 - position;
}

// 0x7d4970
int ScrollSpeedScale::positions()
{
    return m_highest + 1;
}

// 0x7d4980
int ScrollSpeedScale::getPosition(int speed)
{
    if (speed < 5 || speed > 100)
        speed = 20;
    return 100 - speed;
}
