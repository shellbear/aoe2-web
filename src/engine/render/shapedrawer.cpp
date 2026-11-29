// shapedrawer.cpp: the drawer of 8-bit frames into an area's lines through
// its spans (SpanDrawer and ShapeDrawer, engine/render/shape.h; class
// names not known).
//
// Original path: not known; engine/render/shapedrawer.cpp is provisional.
// The drawer's code runs from about 0x45ca00 (behind
// engine/render/sprite.cpp) to 0x461040, in front of the palettes'
// (engine/render/palette.cpp, 0x461070). Reconstructed from 0x45cc50 on:
// the pixel writers, the six drawings of a frame (0x45d330 to 0x45d9b0) and
// their rows' drawers, the drawers of a row's outline and the drawing of a
// frame's outline where a masking frame covers it (0x460cb0), the fill of a
// line (0x460b40), the drawing of a frame (0x460c30) and the setters of the
// lines, spans and bounds (0x460fd0 to 0x461040).
//
// The writers and the rows' drawers are member templates (by direction,
// clipping and what they write): their instances lie in one run of the
// file, the writers' around the six drawings, the rows' behind them, in the
// order of the address comments; the compiler made them from the templates
// below (none is instantiated explicitly).
//
// 0x461000 is the setter of the lines; the linker kept one copy of it and
// of identical setters of other classes (PathingSystem::setAiMapType's,
// pathsys.cpp, carries its address).

#include "engine/render/shape.h"

#include <string.h>

#include "engine/strings/strings.h"
#include "spanlist.h"

// The pixel writers (shape.h). Their instances, forward then backward
// (flipped), each clipped by the spans then inside one, a hatched one in
// front of each plain one; the shading's and the copies' instances lie in
// front of the six drawings, the fills' behind them.

// 0x45cc50 (forward, clipped), 0x45cca0 (forward), 0x45ccd0 (backward,
// clipped), 0x45cd20 (backward)
template <int Step, bool Clipped>
void ShapeDrawer::shadePixels(unsigned char *line, int *x, int count, Span **span)
{
    while (count > 0) {
        if (Clipped) {
            while (Step > 0 ? *x > (*span)->right : *x < (*span)->left) {
                *span = Step > 0 ? (*span)->next : (*span)->previous;
                if (*span == NULL)
                    return;
            }
        }
        if (!Clipped || (Step > 0 ? *x >= (*span)->left : *x <= (*span)->right))
            line[*x] |= 0x20;
        count--;
        *x += Step;
    }
}

// 0x45cd50 (hatched, forward, clipped), 0x45cdd0 (forward, clipped),
// 0x45ce30 (hatched, forward), 0x45ce90 (forward), 0x45cec0 (hatched,
// backward, clipped), 0x45cf40 (backward, clipped), 0x45cfa0 (hatched,
// backward), 0x45d000 (backward)
template <int Step, bool Clipped, bool Hatched, int Variant>
void ShapeDrawer::copyPixels(unsigned char **pixels, unsigned char *line, int *x, int count, Span **span)
{
    while (count > 0) {
        if (Clipped) {
            while (Step > 0 ? *x > (*span)->right : *x < (*span)->left) {
                *span = Step > 0 ? (*span)->next : (*span)->previous;
                if (*span == NULL)
                    return;
            }
        }
        if (!Clipped || (Step > 0 ? *x >= (*span)->left : *x <= (*span)->right)) {
            if (Hatched)
                line[*x] = (((unsigned char *)&m_rowHatchMask)[*x & 3] & **pixels) | ((unsigned char *)&m_rowHatchFill)[*x & 3];
            else
                line[*x] = **pixels;
        }
        count--;
        *x += Step;
        *pixels += 1;
    }
}

// 0x45d030 (hatched, forward, clipped), 0x45d0b0 (forward, clipped),
// 0x45d120 (hatched, forward), 0x45d170 (forward), 0x45d1b0 (hatched,
// backward, clipped), 0x45d230 (backward, clipped), 0x45d2a0 (hatched,
// backward), 0x45d2f0 (backward)
template <int Step, bool Clipped, bool Hatched>
void ShapeDrawer::copyPlayerPixels(unsigned char **pixels, unsigned char *line, int *x, int count, Span **span)
{
    while (count > 0) {
        if (Clipped) {
            while (Step > 0 ? *x > (*span)->right : *x < (*span)->left) {
                *span = Step > 0 ? (*span)->next : (*span)->previous;
                if (*span == NULL)
                    return;
            }
        }
        if (!Clipped || (Step > 0 ? *x >= (*span)->left : *x <= (*span)->right)) {
            if (Hatched)
                line[*x] = ((m_options.m_playerColor | **pixels) & ((unsigned char *)&m_rowHatchMask)[*x & 3])
                           | ((unsigned char *)&m_rowHatchFill)[*x & 3];
            else
                line[*x] = **pixels | m_options.m_playerColor;
        }
        count--;
        *x += Step;
        *pixels += 1;
    }
}

// 0x45d330
void ShapeDrawer::drawFlippedMask(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                                  unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = right - outline->left;
            int to = outline->right + x;
            for (Span *span = static_cast<Span **>(m_lineLastSpans)[row]; span != NULL; span = span->previous) {
                if (from >= span->left) {
                    if (to <= span->right) {
                        if (span->left <= to && from <= span->right)
                            drawRow<-1, false, RowMask>(commands, line, from, to, span);
                        else
                            drawRow<-1, true, RowMask>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45d470
void ShapeDrawer::drawFlippedHatched(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                                     unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            m_rowHatchFill = m_options.m_hatchFill[row & 3];
            m_rowHatchMask = m_options.m_hatch[row & 3];
            unk_0x18 = (unsigned char)(m_options.m_playerColor & m_rowHatchMask) | (unsigned char)m_rowHatchFill;
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = right - outline->left;
            int to = outline->right + x;
            for (Span *span = static_cast<Span **>(m_lineLastSpans)[row]; span != NULL; span = span->previous) {
                if (from >= span->left) {
                    if (to <= span->right) {
                        if (span->left <= to && from <= span->right)
                            drawRow<-1, false, RowHatched>(commands, line, from, to, span);
                        else
                            drawRow<-1, true, RowHatched>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45d5c0
void ShapeDrawer::drawFlipped(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                              unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = right - outline->left;
            int to = outline->right + x;
            for (Span *span = static_cast<Span **>(m_lineLastSpans)[row]; span != NULL; span = span->previous) {
                if (from >= span->left) {
                    if (to <= span->right) {
                        if (span->left <= to && from <= span->right)
                            drawRow<-1, false, RowPlain>(commands, line, from, to, span);
                        else
                            drawRow<-1, true, RowPlain>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45d700
void ShapeDrawer::drawMask(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                           unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = outline->left + x;
            int to = right - outline->right;
            for (Span *span = static_cast<Span **>(m_lineFirstSpans)[row]; span != NULL; span = span->next) {
                if (from <= span->right) {
                    if (to >= span->left) {
                        if (span->left <= from && to <= span->right)
                            drawRow<1, false, RowMask>(commands, line, from, to, span);
                        else
                            drawRow<1, true, RowMask>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45d840
void ShapeDrawer::drawHatched(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                              unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            m_rowHatchFill = m_options.m_hatchFill[row & 3];
            m_rowHatchMask = m_options.m_hatch[row & 3];
            unk_0x18 = (unsigned char)(m_options.m_playerColor & m_rowHatchMask) | (unsigned char)m_rowHatchFill;
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = outline->left + x;
            int to = right - outline->right;
            for (Span *span = static_cast<Span **>(m_lineFirstSpans)[row]; span != NULL; span = span->next) {
                if (from <= span->right) {
                    if (to >= span->left) {
                        if (span->left <= from && to <= span->right)
                            drawRow<1, false, RowHatched>(commands, line, from, to, span);
                        else
                            drawRow<1, true, RowHatched>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45d9b0
void ShapeDrawer::drawPlain(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                            unsigned int outlineTable)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (unk_0x1c[0] < bottom && y <= unk_0x1c[1] && right >= unk_0x1c[2] && x <= unk_0x1c[3]) {
        int lastRow = Min(last, unk_0x1c[1]);
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (int row = Max(top, unk_0x1c[0]); row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int from = outline->left + x;
            int to = right - outline->right;
            for (Span *span = static_cast<Span **>(m_lineFirstSpans)[row]; span != NULL; span = span->next) {
                if (from <= span->right) {
                    if (to >= span->left) {
                        if (span->left <= from && to <= span->right)
                            drawRow<1, false, RowPlain>(commands, line, from, to, span);
                        else
                            drawRow<1, true, RowPlain>(commands, line, from, to, span);
                    }
                    break;
                }
            }
        }
    }
}

// 0x45daf0 (hatched, forward, clipped), 0x45db60 (forward, clipped),
// 0x45dbb0 (hatched, forward), 0x45dc00 (forward), 0x45dc30 (hatched,
// backward, clipped), 0x45dca0 (backward, clipped), 0x45dcf0 (hatched,
// backward), 0x45dd40 (backward)
template <int Step, bool Clipped, bool Hatched, int Variant>
void ShapeDrawer::fillPixels(unsigned char color, unsigned char *line, int *x, int count, Span **span)
{
    while (count > 0) {
        if (Clipped) {
            while (Step > 0 ? *x > (*span)->right : *x < (*span)->left) {
                *span = Step > 0 ? (*span)->next : (*span)->previous;
                if (*span == NULL)
                    return;
            }
        }
        if (!Clipped || (Step > 0 ? *x >= (*span)->left : *x <= (*span)->right)) {
            if (Hatched)
                line[*x] = (((unsigned char *)&m_rowHatchMask)[*x & 3] & color) | ((unsigned char *)&m_rowHatchFill)[*x & 3];
            else
                line[*x] = color;
        }
        count--;
        *x += Step;
    }
}

// 0x45dd70 (mask, forward, clipped), 0x45dfc0 (mask, forward),
// 0x45e1e0 (hatched, forward, clipped), 0x45e470 (hatched, forward),
// 0x45e700 (forward, clipped), 0x45e990 (forward),
// 0x45ec20 (mask, backward, clipped), 0x45ee70 (mask, backward),
// 0x45f0a0 (hatched, backward, clipped), 0x45f360 (hatched, backward),
// 0x45f610 (backward, clipped), 0x45f8d0 (backward)
// The mask's four score same 1.000. The hatched and plain eight (same 0.83
// to 0.85) have the same commands, writers
// and arguments. The original makes each call apart where this compiler
// shares the ones that are alike (the copies of 0x0 and 0x2, the fills of
// 0x7 and 0xa, of 0x4e and 0x5e): the source calls a second instance of the
// writer (Variant 1, shape.h) for 0x2, 0xa and 0x5e, which compiles to the
// same code as the first and which the linker folds into it, so the
// compiler sees two callees and merges nothing. Tried before: a copy
// of the span in a local (the original's clipped ones keep one at -0xc),
// the colours passed as expressions: both lower or no better.
// This build also keeps shadow copies of the parameters `line` and `span`
// (pushed from [ebp-0x14], &span taken at [ebp-0x8]) where the executable
// pushes `line` from a register and takes &span at the parameter itself
// (the mask's four have neither); tried: strict_gs_check off around this
// template, and case 0x7's colour in a local of its own block (the
// executable keeps the colours of 0x7 and 0xa in two slots): no gain.
template <int Step, bool Clipped, int Kind>
void ShapeDrawer::drawRow(unsigned char *commands, unsigned char *line, int from, int to, Span *span)
{
    const bool hatched = Kind == RowHatched;
    int x = from;
    while (Step * x <= Step * to) {
        unsigned char command = *commands;
        unsigned char *pixels = commands + 1;
        int count;
        unsigned char color;
        switch (command & 0xf) {
        case 0x0:
        case 0x4:
        case 0x8:
        case 0xc:
            // Pixels, up to 63.
            count = command >> 2;
            if (Kind == RowMask) {
                fillPixels<Step, Clipped, false>(m_options.unk_0x28, line, &x, count, &span);
                pixels += count;
            } else {
                copyPixels<Step, Clipped, hatched>(&pixels, line, &x, count, &span);
            }
            break;
        case 0x1:
        case 0x5:
        case 0x9:
        case 0xd:
            // Transparent pixels, up to 63.
            x += Step * (command >> 2);
            break;
        case 0x2:
            // Pixels, up to 4095.
            count = (command & 0xf0) << 4 | *pixels++;
            if (Kind == RowMask) {
                fillPixels<Step, Clipped, false>(m_options.unk_0x28, line, &x, count, &span);
                pixels += count;
            } else {
                copyPixels<Step, Clipped, hatched, 1>(&pixels, line, &x, count, &span);
            }
            break;
        case 0x3:
            // Transparent pixels, up to 4095.
            x += Step * ((command & 0xf0) << 4 | *pixels++);
            break;
        case 0x6:
            // Pixels in the player's colour.
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            if (Kind == RowMask) {
                fillPixels<Step, Clipped, false>(m_options.unk_0x28, line, &x, count, &span);
                pixels += count;
            } else {
                copyPlayerPixels<Step, Clipped, hatched>(&pixels, line, &x, count, &span);
            }
            break;
        case 0x7:
            // One colour.
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            color = *pixels++;
            fillPixels<Step, Clipped, hatched>(Kind == RowMask ? m_options.unk_0x28 : color, line, &x, count,
                                               &span);
            break;
        case 0xa:
            // One colour of the player's.
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            color = m_options.m_playerColor | *pixels++;
            fillPixels<Step, Clipped, hatched, 1>(Kind == RowMask ? m_options.unk_0x28 : color, line, &x, count,
                                                  &span);
            break;
        case 0xb:
            // Shadow.
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            if (Kind == RowMask)
                shadePixels<Step, Clipped>(line, &x, count, &span);
            else
                x += Step * count;
            break;
        case 0xe:
            switch (command) {
            case 0x4e:
            case 0x6e:
                // One pixel of an outline.
                if (m_options.m_outline)
                    fillPixels<Step, Clipped, hatched>(Kind == RowMask ? m_options.unk_0x28
                                                                       : m_options.m_outlineColor,
                                                       line, &x, 1, &span);
                else
                    x += Step;
                break;
            case 0x5e:
            case 0x7e:
                // Pixels of an outline.
                count = *pixels++;
                if (m_options.m_outline)
                    fillPixels<Step, Clipped, hatched, 1>(Kind == RowMask ? m_options.unk_0x28
                                                                          : m_options.m_outlineColor,
                                                          line, &x, count, &span);
                else
                    x += Step * count;
                break;
            case 0x8e:
                // TODO(decomp): a command of this build's (not in the SLP
                // format of the old game): n bytes skipped and 2n - 1 pixels.
                x += Step * (*pixels * 2 - 1);
                pixels += *pixels + 1;
                break;
            }
            break;
        case 0xf:
            // The end of the row.
            return;
        }
        if (Clipped && span == NULL)
            break;
        commands = pixels;
    }
}

// 0x45fb80 (mask, forward, clipped), 0x45fd50 (mask, forward),
// 0x45ff00 (forward, clipped), 0x460120 (forward),
// 0x460320 (mask, backward, clipped), 0x460500 (mask, backward),
// 0x4606e0 (backward, clipped), 0x460910 (backward)
// At 0x4606e0 the compiler shared the two fills of 0x6e and 0x7e, which the
// original makes separately (0.979); 0x7e's goes through the writer's
// second instance (Variant, as drawRow's) where the colours differ; the
// mask's, alike, stay shared as the original has them.
template <int Step, bool Clipped, bool Mask>
void ShapeDrawer::drawOutlineRow(unsigned char *commands, unsigned char *line, int from, int to, Span *span)
{
    int x = from;
    while (Step * x <= Step * to) {
        unsigned char command = *commands;
        unsigned char *pixels = commands + 1;
        int count;
        switch (command & 0xf) {
        case 0x0:
        case 0x4:
        case 0x8:
        case 0xc:
            count = command >> 2;
            x += Step * count;
            pixels += count;
            break;
        case 0x1:
        case 0x5:
        case 0x9:
        case 0xd:
            x += Step * (command >> 2);
            break;
        case 0x2:
            count = (command & 0xf0) << 4 | *pixels++;
            x += Step * count;
            pixels += count;
            break;
        case 0x3:
            x += Step * ((command & 0xf0) << 4 | *pixels++);
            break;
        case 0x6:
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            x += Step * count;
            pixels += count;
            break;
        case 0x7:
        case 0xa:
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            pixels++;
            x += Step * count;
            break;
        case 0xb:
            count = command >> 4;
            if (count == 0)
                count = *pixels++;
            x += Step * count;
            break;
        case 0xe:
            switch (command) {
            case 0x4e:
                fillPixels<Step, Clipped, false>(Mask ? m_options.unk_0x28 : m_options.m_outlineColor, line, &x, 1,
                                                 &span);
                break;
            case 0x5e:
                count = *pixels++;
                fillPixels<Step, Clipped, false>(Mask ? m_options.unk_0x28 : m_options.m_outlineColor, line, &x,
                                                 count, &span);
                break;
            case 0x6e:
                fillPixels<Step, Clipped, false>(Mask ? m_options.unk_0x28 : m_options.m_shadowColor, line, &x, 1,
                                                 &span);
                break;
            case 0x7e:
                count = *pixels++;
                fillPixels<Step, Clipped, false, Mask ? 0 : 1>(Mask ? m_options.unk_0x28 : m_options.m_shadowColor,
                                                               line, &x, count, &span);
                break;
            case 0x8e:
                // TODO(decomp): as drawRow's.
                x += Step * (*pixels * 2 - 1);
                pixels += *pixels + 1;
                break;
            }
            break;
        case 0xf:
            return;
        }
        if (Clipped && span == NULL)
            break;
        commands = pixels;
    }
}

// 0x460b40
// The line's spans clipped to the bounds; x1 and x2 in either order.
void SpanDrawer::fillLine(int x1, int x2, int y, unsigned char index)
{
    if (y < unk_0x1c[0] || y > unk_0x1c[1])
        return;
    if (x1 > x2) {
        int value = x1;
        x1 = x2;
        x2 = value;
    }
    if (x2 < unk_0x1c[2] || x1 > unk_0x1c[3])
        return;
    x1 = Max(x1, unk_0x1c[2]);
    x2 = Min(x2, unk_0x1c[3]);
    unsigned char *line = static_cast<unsigned char **>(m_lines)[y];
    for (Span *span = static_cast<Span **>(m_lineFirstSpans)[y]; span != NULL && span->left <= x2; span = span->next) {
        if (span->right < x1)
            continue;
        int left = Max(x1, span->left);
        int right = Min(x2, span->right);
        int count = right + (1 - left);
        for (int i = 0; i < count; i++)
            line[left + i] = index;
    }
}

// 0x460c30
void ShapeDrawer::drawFrame(SLPHeader *data, int x, int y, int width, int height, unsigned int commandTable,
                            unsigned int outlineTable, int flags)
{
    bool flipped = (flags >> 1) & 1;
    bool mask = (flags >> 8) & 1;
    bool hatched = flags & 1;
    if (flipped) {
        if (mask)
            drawFlippedMask(data, x, y, width, height, commandTable, outlineTable);
        else if (hatched)
            drawFlippedHatched(data, x, y, width, height, commandTable, outlineTable);
        else
            drawFlipped(data, x, y, width, height, commandTable, outlineTable);
    } else {
        if (mask)
            drawMask(data, x, y, width, height, commandTable, outlineTable);
        else if (hatched)
            drawHatched(data, x, y, width, height, commandTable, outlineTable);
        else
            drawPlain(data, x, y, width, height, commandTable, outlineTable);
    }
}

// 0x460cb0
// The calls, their arguments and the tests match; the rest of the
// difference (same 0.87) is the frame's slots (0x50 bytes against 0x4c).
void ShapeDrawer::drawCoveredOutline(SLPHeader *data, int x, int y, int width, int height,
                                     unsigned int commandTable, unsigned int outlineTable, unsigned int flags)
{
    int top = y;
    int bottom = height + y;
    int last = bottom - 1;
    int right = width - 1 + x;
    if (bottom > unk_0x1c[0] && y <= unk_0x1c[1] && width + x > unk_0x1c[2] && x <= unk_0x1c[3]) {
        top = Max(+top, unk_0x1c[0]);
        last = Min(last, unk_0x1c[1]);
        int row = Max(+top, unk_0x1c[6]);
        int lastRow = Min(last, unk_0x1c[7]);
        bool hatched = flags & 1;
        bool mask = (flags >> 8) & 1;
        // The one span each of the masking frame's spans gives a row.
        Span covered;
        covered.previous = NULL;
        covered.next = NULL;
        int *rows = (int *)((char *)data + commandTable);
        SLPOutline *outlines = (SLPOutline *)((char *)data + outlineTable);
        for (; row <= lastRow; row++) {
            unsigned char *commands = (unsigned char *)data + rows[row - y];
            unsigned char *line = static_cast<unsigned char **>(m_lines)[row];
            if (hatched) {
                m_rowHatchFill = m_options.m_hatchFill[row & 3];
                m_rowHatchMask = m_options.m_hatch[row & 3];
                unk_0x18 = (unsigned char)(m_options.m_playerColor & m_rowHatchMask) | (unsigned char)m_rowHatchFill;
            }
            SLPOutline *outline = &outlines[row - y];
            if (outline->left < 0)
                continue;
            int left = outline->left;
            int outlineRight = outline->right;
            int index = row - unk_0x1c[6];
            if (flags & 2) {
                int from = right - left;
                for (int *span = ((ShapeSpans *)unk_0x1c[4])->rows[index];
                     span != ((ShapeSpans *)unk_0x1c[4])->rows[index + 1]; span += 2) {
                    covered.left = Max(unk_0x1c[2], span[0] + unk_0x1c[5]);
                    covered.right = Min(unk_0x1c[3], span[1] + unk_0x1c[5]);
                    int to = outlineRight + x;
                    if (to <= covered.right && from >= covered.left) {
                        if (covered.left <= to && from <= covered.right) {
                            if (mask)
                                drawOutlineRow<-1, false, true>(commands, line, from, to, &covered);
                            else
                                drawOutlineRow<-1, false, false>(commands, line, from, to, &covered);
                        } else {
                            if (mask)
                                drawOutlineRow<-1, true, true>(commands, line, from, to, &covered);
                            else
                                drawOutlineRow<-1, true, false>(commands, line, from, to, &covered);
                        }
                    }
                }
            } else {
                int to = right - outlineRight;
                for (int *span = ((ShapeSpans *)unk_0x1c[4])->rows[index];
                     span != ((ShapeSpans *)unk_0x1c[4])->rows[index + 1]; span += 2) {
                    covered.left = Max(unk_0x1c[2], span[0] + unk_0x1c[5]);
                    covered.right = Min(unk_0x1c[3], span[1] + unk_0x1c[5]);
                    int from = left + x;
                    if (from <= covered.right && to >= covered.left) {
                        if (covered.left <= from && to <= covered.right) {
                            if (mask)
                                drawOutlineRow<1, false, true>(commands, line, from, to, &covered);
                            else
                                drawOutlineRow<1, false, false>(commands, line, from, to, &covered);
                        } else {
                            if (mask)
                                drawOutlineRow<1, true, true>(commands, line, from, to, &covered);
                            else
                                drawOutlineRow<1, true, false>(commands, line, from, to, &covered);
                        }
                    }
                }
            }
        }
    }
}

// 0x460fd0
void SpanDrawer::setMaskSpans(ShapeSpans *spans, int x, int y)
{
    unk_0x1c[5] = x;
    unk_0x1c[4] = (int)spans;
    unk_0x1c[6] = y;
    unk_0x1c[7] = spans->height - 1 + y;
}

// (0x461000, the copy PathingSystem::setAiMapType carries.)
void SpanDrawer::setLines(unsigned char **lines)
{
    m_lines = lines;
}

// 0x461010
void SpanDrawer::setSpans(Span **lineFirst, Span **lineLast, int left, int top, int right, int bottom)
{
    m_lineFirstSpans = lineFirst;
    m_lineLastSpans = lineLast;
    unk_0x1c[2] = left;
    unk_0x1c[0] = top;
    unk_0x1c[3] = right;
    unk_0x1c[1] = bottom;
}

// 0x461040
void SpanDrawer::setLinesAndSpans(unsigned char **lines, Span **lineFirst, Span **lineLast, int left, int top,
                               int right, int bottom)
{
    setLines(lines);
    setSpans(lineFirst, lineLast, left, top, right, bottom);
}
