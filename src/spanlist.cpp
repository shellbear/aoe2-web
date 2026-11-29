// spanlist.cpp: the spans of an area and their pool (spanlist.h).
//
// Original path: not known (provisional). The unit runs from 0x843f50 to
// 0x844f00, among the files directly under the source tree: behind the
// obstruction manager's file (obstructionmanager.cpp, whose last function,
// the adder of its options at 0x843f30, sorts after all of its others), and
// in front of a file whose constructor (0x844f00) starts the order of names
// over. No static initialiser and no data. Its functions follow the order of
// their decorated names: the two constructors (SpanList's, then SpanPool's:
// the class names sort that way), the two destructors in the same order,
// then the methods of both classes by their own names, which interleave:
// SpanList's AddLine, AddMask, AddShape, AddSpan and EraseSpan, SpanPool's
// Free, FreeChain, Get and Grow, SpanList::Merge, SpanPool::Recycle,
// SpanList::Reset, SpanPool's ResetCounters and Resize, SpanList's
// SetBounds and SubtractMask. The names are ours; the order bounds them.
//
// Everything in the unit is written here.

#include "spanlist.h"

#include <stdlib.h>
#include <string.h>

#include "engine/render/shape.h"
#include "engine/strings/strings.h"

// 0x843f50
SpanList::SpanList(int width, int height)
    : m_pool((width + 31) / 32 * height, height * 16)
{
    m_height = Max(height, 16);
    m_width = Max(width, 16);
    SetBounds(0, 0, m_width - 1, m_height - 1);
    m_lineFirst = (Span **)calloc(m_height, sizeof(Span *));
    m_lineLast = (Span **)calloc(m_height, sizeof(Span *));
    m_lineLeft = (int *)calloc(m_height, sizeof(int));
    m_lineRight = (int *)calloc(m_height, sizeof(int));
    m_lineCount = (int *)calloc(m_height, sizeof(int));
}

// 0x844050
SpanPool::SpanPool(int count, int growBy)
    : m_blocks(NULL), m_blockSizes(NULL), m_blockCount(0), m_capacity(8), m_free(NULL), m_block(-1), m_index(-1),
      m_total(0), m_available(0), m_growBy(growBy)
{
    ResetCounters();
    if (count > 0) {
        Resize(8);
        Grow(count);
    }
}

// 0x8440c0
SpanList::~SpanList()
{
    if (m_lineFirst != NULL) {
        free(m_lineFirst);
        m_lineFirst = NULL;
    }
    if (m_lineLast != NULL) {
        free(m_lineLast);
        m_lineLast = NULL;
    }
    if (m_lineLeft != NULL) {
        free(m_lineLeft);
        m_lineLeft = NULL;
    }
    if (m_lineRight != NULL) {
        free(m_lineRight);
        m_lineRight = NULL;
    }
    if (m_lineCount != NULL) {
        free(m_lineCount);
        m_lineCount = NULL;
    }
}

// 0x844190
SpanPool::~SpanPool()
{
    if (m_blocks != NULL) {
        for (int i = 0; i < m_blockCount; i++) {
            if (m_blocks[i] != NULL) {
                free(m_blocks[i]);
                m_blocks[i] = NULL;
            }
        }
        free(m_blocks);
        m_blocks = NULL;
    }
    if (m_blockSizes != NULL) {
        free(m_blockSizes);
        m_blockSizes = NULL;
    }
}

// 0x844230
void SpanList::AddLine(int x1, int y1, int x2, int y2)
{
    if (x1 == x2) {
        int high = y1 <= y2 ? y2 : y1;
        int low = y1 <= y2 ? y1 : y2;
        for (int y = low; y <= high; y++)
            AddSpan(x1 & ~3, x1 | 3, y);
        return;
    }
    if (y1 == y2) {
        AddSpan(x1 & ~3, x2 | 3, y1);
        return;
    }
    // From the left end to the right one.
    int endX = x2 >= x1 ? x2 : x1;
    int endY = x2 >= x1 ? y2 : y1;
    int y = x2 >= x1 ? y1 : y2;
    int x = x2 >= x1 ? x1 : x2;
    int width = endX - x + 1;
    int step = y < endY ? 1 : -1;
    int height = (y >= endY ? y - endY : endY - y) + 1;
    if (width >= height) {
        // Flat: a span for each line it crosses.
        int error = 0;
        int start = x;
        for (; x < endX; x++) {
            error += height;
            if (error >= width) {
                AddSpan(start & ~3, x | 3, y);
                start = x + 1;
                y += step;
                error -= width;
            }
        }
        AddSpan(start & ~3, x | 3, y);
        return;
    }
    // Steep: a group of four pixels on each line.
    AddSpan(x & ~3, x | 3, y);
    int error = 0;
    while (y != endY) {
        error += width;
        if (error >= height) {
            x++;
            error -= height;
        }
        y += step;
        AddSpan(x & ~3, x | 3, y);
    }
}

// 0x8443b0
void SpanList::AddMask(const unsigned char *mask, int x, int y)
{
    for (; mask != NULL && mask[0] != 0xff; mask += 3) {
        int line = mask[0] + y;
        if (line >= m_top && line <= m_bottom)
            AddSpan(mask[1] + x, mask[2] + x, line);
    }
}

// 0x844400
void SpanList::AddShape(const unsigned char *data, const SLPFrame *frame, int x, int y, int mirrored)
{
    if (frame == NULL)
        return;
    const SLPOutline *outline = (const SLPOutline *)(data + frame->outlineTable);
    int lastX = frame->width + x - 1;
    if (!mirrored) {
        for (int line = y; line < frame->height + y; line++) {
            short left = outline->left;
            short right = outline->right;
            outline++;
            if (line >= m_top && line <= m_bottom && left >= 0)
                AddSpan((left + x) & ~3, (lastX - right) | 3, line);
        }
    }
    else {
        for (int line = y; line < frame->height + y; line++) {
            short right = outline->right;
            short left = outline->left;
            outline++;
            if (line >= m_top && line <= m_bottom && left >= 0)
                AddSpan((right + x) & ~3, (lastX - left) | 3, line);
        }
    }
}

// 0x8444f0
void SpanList::AddSpan(int left, int right, int line)
{
    if (line < m_top || line > m_bottom)
        return;
    if (left > right) {
        int value = left;
        left = right;
        right = value;
    }
    if (right < m_left || left > m_right)
        return;
    if (left < m_left)
        left = m_left;
    if (right > m_right)
        right = m_right;

    Span *first = m_lineFirst[line];
    if (first == NULL) {
        Span *span = m_pool.Get();
        span->previous = NULL;
        span->next = NULL;
        span->left = left;
        span->right = right;
        m_lineFirst[line] = span;
        m_lineLast[line] = span;
        m_lineLeft[line] = left;
        m_lineRight[line] = right;
        m_lineCount[line]++;
        return;
    }
    Span *last = m_lineLast[line];
    if (left <= m_lineLeft[line]) {
        if (right < m_lineLeft[line] - 1) {
            // In front of the first span.
            Span *span = m_pool.Get();
            span->next = first;
            span->previous = NULL;
            first->previous = span;
            span->left = left;
            span->right = right;
            m_lineLeft[line] = left;
            m_lineFirst[line] = span;
            m_lineCount[line]++;
            return;
        }
        if (right >= m_lineRight[line]) {
            // Over all of them: the first one is all that is left.
            m_lineCount[line] -= m_pool.FreeChain(first->next, NULL);
            first->left = left;
            first->previous = NULL;
            first->next = NULL;
            first->right = right;
            m_lineLast[line] = first;
            m_lineRight[line] = right;
            m_lineLeft[line] = left;
            return;
        }
        // The first span grows to the left, and over those it reaches.
        Span *span = first;
        m_lineLeft[line] = left;
        while (right + 1 >= span->left) {
            if (right <= span->right) {
                span->left = left;
                return;
            }
            Span *next = span->next;
            if (right + 1 < next->left) {
                span->left = left;
                span->right = right;
                return;
            }
            m_lineFirst[line] = next;
            next->previous = NULL;
            m_pool.Free(span);
            m_lineCount[line]--;
            span = next;
        }
    }
    else if (right >= m_lineRight[line]) {
        if (left > m_lineRight[line] + 1) {
            // Behind the last span.
            Span *span = m_pool.Get();
            span->previous = last;
            span->next = NULL;
            last->next = span;
            span->left = left;
            span->right = right;
            m_lineRight[line] = right;
            m_lineLast[line] = span;
            m_lineCount[line]++;
            return;
        }
        // The last span grows to the right, and over those it reaches.
        Span *span = last;
        m_lineRight[line] = right;
        while (left - 1 <= span->right) {
            if (left >= span->left) {
                span->right = right;
                return;
            }
            Span *previous = span->previous;
            if (left - 1 > previous->right) {
                span->left = left;
                span->right = right;
                return;
            }
            m_lineLast[line] = previous;
            previous->next = NULL;
            m_pool.Free(span);
            m_lineCount[line]--;
            span = previous;
        }
    }
    else {
        // Inside the line's extent: the first span that reaches it.
        Span *span = first;
        while (span->right < left - 1)
            span = span->next;
        if (right + 1 < span->left) {
            Span *added = m_pool.Get();
            added->previous = span->previous;
            added->next = span;
            span->previous = added;
            added->previous->next = added;
            added->left = left;
            added->right = right;
            m_lineCount[line]++;
            return;
        }
        if (left < span->left)
            span->left = left;
        if (span->right < right) {
            Span *next = span->next;
            while (next != NULL) {
                if (right + 1 < next->left) {
                    span->right = right;
                    return;
                }
                if (right <= next->right) {
                    span->right = next->right;
                    span->next = next->next;
                    m_pool.Free(next);
                    m_lineCount[line]--;
                    if (span->next != NULL)
                        span->next->previous = span;
                    else
                        m_lineLast[line] = span;
                    return;
                }
                // Swallowed: out of the list.
                if (next->previous != NULL)
                    next->previous->next = next->next;
                Span *after = NULL;
                if (next->next != NULL) {
                    next->next->previous = next->previous;
                    after = next->next;
                }
                m_pool.Free(next);
                m_lineCount[line]--;
                next = after;
            }
        }
    }
}

// 0x8448b0
void SpanList::EraseSpan(int left, int right, int line)
{
    if (line < m_top || line > m_bottom)
        return;
    if (left > right) {
        int value = left;
        left = right;
        right = value;
    }
    if (right < m_left || left > m_right)
        return;
    if (left < m_left)
        left = m_left;
    if (right > m_right)
        right = m_right;

    Span *first = m_lineFirst[line];
    if (first == NULL)
        return;
    int lineLeft = m_lineLeft[line];
    if (right < lineLeft)
        return;
    int lineRight = m_lineRight[line];
    if (left > lineRight)
        return;
    if (left <= lineLeft && right >= lineRight) {
        // All of the line.
        m_pool.FreeChain(first, m_lineLast[line]);
        m_lineFirst[line] = NULL;
        m_lineLast[line] = NULL;
        m_lineCount[line] = 0;
        m_lineLeft[line] = 0;
        m_lineRight[line] = 0;
        return;
    }
    Span *last = m_lineLast[line];
    Span *span = first;
    while (span->right < left)
        span = span->next;
    if (left > span->left) {
        if (right < span->right) {
            // A hole in the middle of a span: it splits in two.
            Span *added = m_pool.Get();
            added->previous = span;
            added->next = span->next;
            span->next = added;
            if (added->next != NULL)
                added->next->previous = added;
            if (span == last)
                m_lineLast[line] = added;
            added->left = right + 1;
            added->right = span->right;
            span->right = left - 1;
            m_lineCount[line]++;
            return;
        }
        span->right = left - 1;
        span = span->next;
    }
    while (span != NULL) {
        if (left > span->left || right < span->right) {
            if (right >= span->left)
                span->left = right + 1;
            break;
        }
        // All of this span goes.
        if (span == first)
            first = span->next;
        if (span == last)
            last = span->previous;
        if (span->previous != NULL)
            span->previous->next = span->next;
        Span *next = NULL;
        if (span->next != NULL) {
            span->next->previous = span->previous;
            next = span->next;
        }
        m_pool.Free(span);
        m_lineCount[line]--;
        span = next;
    }
    m_lineFirst[line] = first;
    m_lineLast[line] = last;
    m_lineLeft[line] = first->left;
    m_lineRight[line] = last->right;
}

// 0x844aa0
void SpanPool::Free(Span *span)
{
    span->next = m_free;
    span->previous = NULL;
    m_available++;
    m_free = span;
}

// 0x844ac0
int SpanPool::FreeChain(Span *first, Span *last)
{
    int count = 0;
    if (first == NULL)
        return 0;
    Span *span = first;
    if (last == NULL) {
        do {
            last = span;
            m_available++;
            count++;
            span = span->next;
        } while (span != NULL);
        last->next = m_free;
        m_free = first;
        return count;
    }
    do {
        m_available++;
        count++;
        if (span == last)
            break;
        span = span->next;
    } while (span != NULL);
    last->next = m_free;
    m_free = first;
    return count;
}

// 0x844b20
Span *SpanPool::Get()
{
    if (m_available == 0)
        Grow(m_growBy);
    Span *span = m_free;
    if (span != NULL) {
        m_available--;
        m_free = span->next;
        return span;
    }
    span = &m_blocks[m_block][m_index];
    m_available--;
    m_index++;
    if (m_index == m_blockSizes[m_block]) {
        m_index = 0;
        m_block++;
        if (m_block == m_blockCount)
            m_block = -1;
    }
    return span;
}

// 0x844b80
void SpanPool::Grow(int count)
{
    if (m_blockCount == m_capacity)
        Resize(m_blockCount + 4);
    int block = m_blockCount++;
    m_blocks[block] = new Span[count];
    m_blockSizes[block] = count;
    m_total += count;
    m_available += count;
    m_grown++;
    if (m_block == -1) {
        m_block = block;
        m_index = 0;
    }
}

// 0x844bf0
void SpanList::Merge(const SpanList *first, const SpanList *second)
{
    Reset();
    if (m_height != first->m_height || m_height != second->m_height || m_width != first->m_width ||
        m_width != second->m_width)
        return;
    for (int line = 0; line < m_height; line++) {
        const Span *a = first->m_lineFirst[line];
        const Span *b = second->m_lineFirst[line];
        while (a != NULL || b != NULL) {
            if (a != NULL) {
                AddSpan(a->left & ~3, a->right | 3, line);
                a = a->next;
            }
            if (b != NULL) {
                AddSpan(b->left & ~3, b->right | 3, line);
                b = b->next;
            }
        }
    }
}

// 0x844ca0
void SpanPool::Recycle()
{
    m_recycled++;
    m_free = NULL;
    m_block = 0;
    m_index = 0;
    m_available = m_total;
}

// A block cleared byte by byte: the compiler makes the loop the executable's
// inline rep stosd, rep stosb of the size's last two bits (memset calls).
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x844cc0
void SpanList::Reset()
{
    m_pool.Recycle();
    clearBytes(m_lineFirst, m_height * sizeof(Span *));
    clearBytes(m_lineLast, m_height * sizeof(Span *));
    clearBytes(m_lineLeft, m_height * sizeof(int));
    clearBytes(m_lineRight, m_height * sizeof(int));
    clearBytes(m_lineCount, m_height * sizeof(int));
}

// 0x844d80
void SpanPool::ResetCounters()
{
    m_grown = 0;
    m_recycled = 0;
}

// 0x844d90
void SpanPool::Resize(int capacity)
{
    if (capacity < m_capacity)
        return;
    Span **blocks = (Span **)calloc(capacity, sizeof(Span *));
    int *sizes = (int *)calloc(capacity, sizeof(int));
    if (m_blocks != NULL) {
        for (int i = 0; i < m_blockCount; i++) {
            blocks[i] = m_blocks[i];
            sizes[i] = m_blockSizes[i];
        }
        free(m_blocks);
        free(m_blockSizes);
    }
    m_blockSizes = sizes;
    m_blocks = blocks;
    m_capacity = capacity;
}

// 0x844e20
// 0.889: the executable keeps the sorted bottom and the clipped top in
// frame locals where this build reuses the parameters' slots; new locals
// for the sorted ends give 0.895 with the order lower: layout
// only.
void SpanList::SetBounds(int left, int top, int right, int bottom)
{
    if (left > right) {
        int value = left;
        left = right;
        right = value;
    }
    if (top > bottom) {
        int value = top;
        top = bottom;
        bottom = value;
    }
    int clippedTop = top >= 0 ? top : 0;
    if (bottom < 0 || clippedTop >= m_height)
        return;
    int clippedLeft = left >= 0 ? left : 0;
    if (right < 0 || clippedLeft >= m_width)
        return;
    m_top = clippedTop;
    m_bottom = bottom >= m_height ? m_height - 1 : bottom;
    m_left = clippedLeft;
    m_right = right >= m_width ? m_width - 1 : right;
}

// 0x844eb0
void SpanList::SubtractMask(const unsigned char *mask, int x, int y)
{
    for (; mask != NULL && mask[0] != 0xff; mask += 3) {
        int line = mask[0] + y;
        if (line >= m_top && line <= m_bottom)
            EraseSpan(mask[1] + x, mask[2] + x, line);
    }
}
