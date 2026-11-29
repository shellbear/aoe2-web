// spanlist.h: the spans of an area (SpanList): for each line, the parts of
// it that are drawn, as a list of spans kept in order and merged as they are
// added; and the pool the spans come from (SpanPool). A draw area keeps one
// for its clipping (engine/render/drawarea.h), which the drawing of shapes
// follows line by line; the views of the map build theirs from lines, masks
// and the outlines of shapes.
//
// Original path and names: not known (no RTTI, no log text); spanlist.cpp
// and every name here are ours, chosen to sort as the executable has the
// functions (spanlist.cpp says how). The file lies among the old files
// directly under the source tree.

#pragma once

#include <stddef.h>
#include <stdlib.h>

struct SLPFrame;

// A span of a line, in the list of its line (16 bytes). The pool makes them
// by the block with malloc (the class's own operator new[], inline) and frees
// them with free.
struct Span {
    static void *operator new[](size_t size) { return malloc(size); }
    static void operator delete[](void *block) { free(block); }

    Span *next;                                             // +0x0
    Span *previous;                                         // +0x4
    int left;                                               // +0x8
    int right;                                              // +0xc, inclusive
};

// The spans to hand out, in blocks that are kept until the pool goes: a span
// given back goes on a list of free ones, and Recycle makes all of them free
// again at once (0x30 bytes).
class SpanPool {
public:
    // A first block of `count` spans (none for 0); each later block has
    // `growBy`.
    SpanPool(int count, int growBy);                        // 0x844050
    ~SpanPool();                                            // 0x844190

    // A span given back.
    void Free(Span *span);                                  // 0x844aa0
    // The spans from `first` to `last` along their links (to the end for
    // null) given back; the number of them.
    int FreeChain(Span *first, Span *last);                 // 0x844ac0
    // A span: a free one, or the next of the blocks; a new block first when
    // none is left.
    Span *Get();                                            // 0x844b20
    // A block of `count` more spans.
    void Grow(int count);                                   // 0x844b80
    // Every span free again.
    void Recycle();                                         // 0x844ca0
    void ResetCounters();                                   // 0x844d80
    // Room for `capacity` blocks in the tables of blocks.
    void Resize(int capacity);                              // 0x844d90

    Span **m_blocks;                                        // +0x0
    int *m_blockSizes;                                      // +0x4
    int m_blockCount;                                       // +0x8
    int m_capacity;                                         // +0xc, of the two tables
    Span *m_free;                                           // +0x10, linked by next
    int m_block;                                            // +0x14, the block spans come from, -1 for none
    int m_index;                                            // +0x18, the next span in it
    int m_total;                                            // +0x1c
    int m_available;                                        // +0x20
    int m_growBy;                                           // +0x24
    int m_grown;                                            // +0x28, blocks added
    int m_recycled;                                         // +0x2c, times recycled
};

// The spans of each line of an area of a size, kept inside bounds (0x5c
// bytes). A span's ends are inclusive. Each line's list is in order from the
// left; a span added merges with those it touches.
class SpanList {
public:
    // At least 16 by 16; the bounds are the whole area.
    SpanList(int width, int height);                        // 0x843f50
    ~SpanList();                                            // 0x8440c0

    // The spans along a line from (x1, y1) to (x2, y2), widened to whole
    // groups of four pixels.
    void AddLine(int x1, int y1, int x2, int y2);           // 0x844230
    // The spans of a mask at (x, y): three bytes each, the line and the
    // first and last pixel of the span, to a line of 0xff.
    void AddMask(const unsigned char *mask, int x, int y);  // 0x8443b0
    // The spans of a frame of a shape at (x, y), from the outlines of its
    // rows (in `data`, the shape's file), widened to whole groups of four
    // pixels; mirrored left to right when `mirrored` is set.
    void AddShape(const unsigned char *data, const SLPFrame *frame, int x, int y, int mirrored);  // 0x844400
    // A span of a line, clipped to the bounds.
    void AddSpan(int left, int right, int line);            // 0x8444f0
    // A part of a line taken out of its spans.
    void EraseSpan(int left, int right, int line);          // 0x8448b0
    // The spans of two lists of this size together, in place of these.
    void Merge(const SpanList *first, const SpanList *second);  // 0x844bf0
    // No span on any line.
    void Reset();                                           // 0x844cc0
    // The bounds spans are kept inside, put in order and clipped to the area;
    // unchanged when they lie outside it.
    void SetBounds(int left, int top, int right, int bottom);  // 0x844e20
    // The spans of a mask at (x, y) (as AddMask's) taken out.
    void SubtractMask(const unsigned char *mask, int x, int y);  // 0x844eb0

    SpanPool m_pool;                                        // +0x0
    Span **m_lineFirst;                                     // +0x30, the first span of each line
    Span **m_lineLast;                                      // +0x34, the last
    int *m_lineLeft;                                        // +0x38, the left end of the first
    int *m_lineRight;                                       // +0x3c, the right end of the last
    int *m_lineCount;                                       // +0x40, the number of spans
    int m_height;                                           // +0x44
    int m_width;                                            // +0x48
    int m_left;                                             // +0x4c, the bounds
    int m_right;                                            // +0x50
    int m_top;                                              // +0x54
    int m_bottom;                                           // +0x58
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(Span) == 0x10, "");
static_assert(offsetof(SpanPool, m_free) == 0x10, "");
static_assert(offsetof(SpanPool, m_recycled) == 0x2c, "");
static_assert(sizeof(SpanPool) == 0x30, "");
static_assert(offsetof(SpanList, m_lineFirst) == 0x30, "");
static_assert(offsetof(SpanList, m_height) == 0x44, "");
static_assert(offsetof(SpanList, m_bottom) == 0x58, "");
static_assert(sizeof(SpanList) == 0x5c, "");
#endif
