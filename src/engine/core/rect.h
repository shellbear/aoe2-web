// rect.h: small helpers on rectangles (RECT, left, top, right and bottom):
// clipping one to bounds or to another, whether two overlap, moving one; and
// two helpers on sizes: the next power of two, and the size a table grows to.
// The draw areas (engine/render/drawarea.cpp), the draw system's surfaces,
// the cursors, the views of the map and the world use them.
//
// Original path and names: not known; engine/core/rect.h and every name here
// are ours, chosen to sort as the executable has the functions (rect.cpp
// says how).

#pragma once

#include <windows.h>

// A rectangle of four ints with its overlap test out of line (the world keeps
// some; class name not known, 16 bytes).
struct Bounds {
    // Whether the two share a point; the edges count as inside.
    bool Overlaps(const Bounds &other) const;               // 0x4a34f0

    int left;                                               // +0x0
    int top;                                                // +0x4
    int right;                                              // +0x8
    int bottom;                                             // +0xc
};

// A rectangle clipped to another (their intersection); false, and the
// rectangle unchanged, when they do not overlap.
bool Clip(RECT &rect, const RECT &bounds);                                          // 0x4a3110
// The corners of a rectangle put in order, then clipped to the bounds (minX,
// minY) to (maxX, maxY); false when it lies outside them, with the corners
// ordered but not clipped.
bool Clip(short *left, short *top, short *right, short *bottom, int minX, int minY, int maxX,
          int maxY);                                                                // 0x4a3170
bool Clip(int *left, int *top, int *right, int *bottom, int minX, int minY, int maxX,
          int maxY);                                                                // 0x4a3230
// A rectangle (null for all of the bounds) clipped to (0, 0) to (maxX, maxY)
// into four numbers, its corners put in order first when `order` is set;
// false, and the numbers untouched, when nothing of it is inside.
bool Clip(int *left, int *top, int *right, int *bottom, const RECT *rect, int maxX, int maxY,
          bool order);                                                              // 0x4a32b0
// The same into a rectangle, against (0, 0) to (width, height); false as well
// when there is no rectangle to write.
bool Clip(RECT *clipped, const RECT *rect, int width, int height, bool order);      // 0x4a3390

// The smallest power of two that is not below a number; 0 for a number below 1.
int NextPowerOfTwo(int value);                                                      // 0x4a34a0
// The size a table grows to from `current` to hold `needed`: `needed` itself
// while the size is under 3, otherwise grown by about 60% at a time.
int NextSize(int current, int needed);                                              // 0x4a34c0

// Whether two rectangles share a point; the edges count as inside.
bool RectsOverlap(const RECT *first, const RECT *second);                          // 0x4a3520
// A rectangle moved by (dx, dy).
void Translate(RECT *rect, int dx, int dy);                                         // 0x4a3550
