// rect.cpp: small helpers on rectangles and sizes (rect.h).
//
// Original path: not known (provisional). The unit runs from 0x4a3110 to
// 0x4a3570: behind the CRC-32's file (0x4a30d0, engine/core/crc32.cpp) and in
// front of a file whose first functions are the instances of std::vector's
// templates for a global table of 36-byte entries (0xadaa10), from 0x4a3570;
// no static initialiser and no data. Its functions follow the order of their
// decorated names: the five overloads of Clip (the one of two references
// first, `AAU`, then the pointers: `PAF` for short before `PAH` for int, and
// the rectangle `PAU` last), NextPowerOfTwo, NextSize, Bounds::Overlaps (a
// member sorts by its own name: `?Overlaps@Bounds@@`), RectsOverlap and
// Translate. The names are ours; the order bounds them.
//
// Everything in the unit is written here.

#include "engine/core/rect.h"

#include "engine/core/clamp.h"
#include "engine/strings/strings.h"

// 0x4a3110
bool Clip(RECT &rect, const RECT &bounds)
{
    if (!RectsOverlap(&rect, &bounds))
        return false;
    rect.left = Max(rect.left, bounds.left);
    rect.right = Min(rect.right, bounds.right);
    rect.top = Max(rect.top, bounds.top);
    rect.bottom = Min(rect.bottom, bounds.bottom);
    return true;
}

// 0x4a3170
bool Clip(short *left, short *top, short *right, short *bottom, int minX, int minY, int maxX, int maxY)
{
    short value = *left;
    if (value > *right) {
        *left = *right;
        *right = value;
    }
    value = *top;
    if (value > *bottom) {
        *top = *bottom;
        *bottom = value;
    }
    if (*left > maxX || *top > maxY || *right < minX || *bottom < minY)
        return false;
    if (*left < minX)
        *left = (short)minX;
    if (*right > maxX)
        *right = (short)maxX;
    if (*top < minY)
        *top = (short)minY;
    if (*bottom > maxY)
        *bottom = (short)maxY;
    return true;
}

// 0x4a3230
bool Clip(int *left, int *top, int *right, int *bottom, int minX, int minY, int maxX, int maxY)
{
    int value = *left;
    if (value > *right) {
        *left = *right;
        *right = value;
    }
    value = *top;
    if (value > *bottom) {
        *top = *bottom;
        *bottom = value;
    }
    if (*left > maxX || *top > maxY || *right < minX || *bottom < minY)
        return false;
    if (*left < minX)
        *left = minX;
    if (*right > maxX)
        *right = maxX;
    if (*top < minY)
        *top = minY;
    if (*bottom > maxY)
        *bottom = maxY;
    return true;
}

// 0x4a32b0
bool Clip(int *left, int *top, int *right, int *bottom, const RECT *rect, int maxX, int maxY, bool order)
{
    if (rect == NULL) {
        *left = 0;
        *top = 0;
        *right = maxX;
        *bottom = maxY;
        return true;
    }
    int x1 = rect->left;
    int x2 = rect->right;
    if (order)
        AscendingOrder(x1, x2);
    if (x1 > maxX || x2 < 0 || x1 > x2)
        return false;
    if (x1 < 0)
        x1 = 0;
    if (x2 > maxX)
        x2 = maxX;
    int y1 = rect->top;
    int y2 = rect->bottom;
    if (order)
        AscendingOrder(y1, y2);
    if (y1 > maxY || y2 < 0 || y1 > y2)
        return false;
    if (y1 < 0)
        y1 = 0;
    if (y2 > maxY)
        y2 = maxY;
    *left = x1;
    *top = y1;
    *right = x2;
    *bottom = y2;
    return true;
}

// 0x4a3390
bool Clip(RECT *clipped, const RECT *rect, int width, int height, bool order)
{
    if (clipped == NULL)
        return false;
    if (rect == NULL) {
        clipped->left = 0;
        clipped->top = 0;
        clipped->right = width;
        clipped->bottom = height;
        return true;
    }
    int left = rect->left;
    int right = rect->right;
    if (order)
        AscendingOrder(left, right);
    if (left > width || right < 0 || left > right)
        return false;
    int top = rect->top;
    int bottom = rect->bottom;
    if (order)
        AscendingOrder(top, bottom);
    if (top > height || bottom < 0 || top > bottom)
        return false;
    clipped->left = Max(left, 0);
    clipped->top = Max(top, 0);
    clipped->right = Min(right, width);
    clipped->bottom = Min(bottom, height);
    return true;
}

// 0x4a34a0
int NextPowerOfTwo(int value)
{
    if (value <= 0)
        return 0;
    int power = 1;
    while (value > power)
        power *= 2;
    return power;
}

// 0x4a34c0
int NextSize(int current, int needed)
{
    if (needed > current) {
        if (current <= 2)
            return needed;
        do
            current = current * 103 / 64 + 1;
        while (needed > current);
    }
    return current;
}

// 0x4a34f0
bool Bounds::Overlaps(const Bounds &other) const
{
    return other.left <= right && other.right >= left && other.top <= bottom && other.bottom >= top;
}

// 0x4a3520
bool RectsOverlap(const RECT *first, const RECT *second)
{
    return first->right >= second->left && first->left <= second->right && first->bottom >= second->top &&
           first->top <= second->bottom;
}

// 0x4a3550
void Translate(RECT *rect, int dx, int dy)
{
    rect->left += dx;
    rect->right += dx;
    rect->top += dy;
    rect->bottom += dy;
}
