// clamp.h: the small templates that order and clamp numbers. The draw areas'
// file is the first to make their instances for int (0x44e820 to 0x44e860,
// in front of TDrawArea's code), which other files call too (game/game.cpp
// and the sound mixer call Clamp<int>); the rectangles' helpers call
// AscendingOrder<int> (engine/core/rect.cpp), and the frame rate control
// makes Clamp for a double between two ints (0x7d2b80, fpscontrol.cpp).
//
// Original path and names: not known; engine/core/clamp.h is ours.

#pragma once

// The order of two numbers: the smaller first (0x44e820, for int).
template <class T>
void AscendingOrder(T &first, T &second)
{
    T value = first;
    if (value > second) {
        first = second;
        second = value;
    }
}

// A number kept between two others, which may be of another type (0x44e840
// for int; 0x7d2b80 for a double between two ints).
template <class T, class Bound>
T Clamp(const T &value, const Bound &low, const Bound &high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

// The smaller of two numbers, by value (0x881e70, for short: the visible
// map's file, vismap.cpp, is the first to make it; the code at 0x8b21db
// calls it too).
template <class T>
T Minimum(const T &first, const T &second)
{
    return first < second ? first : second;
}

// A number clamped where it is (0x44e860, for int).
template <class T>
void ClampTo(T &value, const T &low, const T &high)
{
    value = Clamp(value, low, high);
}
