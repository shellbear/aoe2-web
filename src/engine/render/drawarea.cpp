// drawarea.cpp: an area to draw into (TDrawArea, drawarea.h): its surface,
// its size and clipping, the tables of its lines and the drawing of lines,
// rectangles and pixels in it. Partly reconstructed: everything but the
// instances of the small templates.
//
// Original path: not known; engine/render/drawarea.cpp is provisional (the
// draw system's file, which follows, is engine/render/drawsystem.cpp). The
// file runs from 0x44e820 to 0x4515e0: first the instances of the small
// templates of engine/core/clamp.h (`??$`, 0x44e820 to 0x44e860), then
// TDrawArea's constructor (0x44e880) and destructor (0x44ea40), its methods
// in the order of their names (AcquireDC at 0x44eb40 to Unlock at
// 0x451530), and last the two functions of other classes whose names sort
// after them: Palette's getColour (0x451570) and the reset of the area's
// std::unique_ptr<Surface> (0x4515b0), which the compiler kept out of line
// here. At 0x4515e0 the draw system's file starts with the instances of its
// templates (a constructor of std::unique_ptr, `??$?0`, then std::max and
// std::min, 0x4515f0 and 0x451610). In front of 0x44e820 lies the end of the
// cursors' file.
//
// Not written here, as it comes from the standard library: 0x4515b0,
// std::unique_ptr<Surface>::reset. (The instances of engine/core/clamp.h's
// templates, 0x44e820 to 0x44e860, are claimed below.)
//
// Where the executable has code the source does not show:
//   - DrawHorzLine (0x44f100) and FillRect (0x44fc10): the blending loops are
//     vectorised by the compiler (SSE4.1, under a test of __isa_available),
//     which also aligns the stack;
//   - PtrSpanCopy (0x450cf0): the copy of each span is an inline assembler
//     block (`rep movsb` to align the destination, then `rep movsd` and
//     `rep movsb`) in the original, written here as the copy it does.

#include "engine/render/drawarea.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "engine/core/clamp.h"
#include "engine/core/rect.h"
#include "engine/filesystem.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawsystem.h"
#include "engine/render/shape.h"

// Not reconstructed yet.

// The drawer whose spans a line fills (SpanDrawer, 0x460b40): shape.h.

// Defined here.

// The option NO_COLOR_FILL (0xaace00): set, the areas clear through their
// surface (Surface::HWColorFill); clear, by writing the pixels themselves.
// The game sets it from the command line (game/basegame.cpp).
int g_noColorFill = 1;
// Set once an area has been copied into another (0xad20a4); nothing reads it.
int g_areaCopied;
// The draw system the areas belong to (0xad20a0); nothing reads it.
TDrawSystem *TDrawArea::s_drawSystem;

// 0x44e820
// The instances of engine/core/clamp.h's templates for int, first made here.
template
void AscendingOrder<int>(int &first, int &second);

// 0x44e840
template
int Clamp<int, int>(const int &value, const int &low, const int &high);

// 0x44e860
template
void ClampTo<int>(int &value, const int &low, const int &high);

// 0x44e880
TDrawArea::TDrawArea(const char *name, bool unk)
{
    m_dcCount = 0;
    m_drawSystem = NULL;
    m_type = 0;
    m_window = NULL;
    m_videoMemory = false;
    m_transparent = false;
    m_dc = NULL;
    m_bitmapInfo = NULL;
    m_bits = NULL;
    m_width = 0;
    m_height = 0;
    m_bitsPerPixel = 0;
    m_pitch = 0;
    m_composition = false;
    unk_0x81 = false;
    m_primary = false;
    m_forceSystemMemory = unk;
    m_clipLeft = 0;
    m_clipTop = 0;
    m_clipRight = 0;
    m_clipBottom = 0;
    m_tableBits = NULL;
    m_lines = NULL;
    m_currentLines = NULL;
    m_linesSize = 0;
    m_floatOffsets = false;
    m_offsetLines = NULL;
    m_floatOffsetX = 0;
    m_floatOffsetY = 0;
    m_offsetLinesSize = 0;
    m_linesStale = false;
    m_offsetLinesStale = false;
    m_shadowTables = NULL;
    m_shadowTableName = "";
    m_shadowTableId = 0;
    m_bitmapInfo = (BITMAPINFO *)calloc(1, sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    m_orientation = 1;
    m_spans = NULL;
    m_currentSpans = NULL;
    unk_0x68 = 0;
    m_name = isNullOrEmpty(name) ? "(no surface name)" : name;
}

// 0x44ea40
TDrawArea::~TDrawArea()
{
    if (m_bitmapInfo != NULL) {
        free(m_bitmapInfo);
        m_bitmapInfo = NULL;
    }
    if (m_lines != NULL) {
        delete[] m_lines;
        m_lines = NULL;
    }
    if (m_offsetLines != NULL) {
        delete[] m_offsetLines;
        m_offsetLines = NULL;
    }
    if (m_spans != NULL) {
        delete m_spans;
        m_spans = NULL;
    }
    if (m_shadowTables != NULL)
        DeleteShadowTables();
}

// 0x44eb40
HDC TDrawArea::AcquireDC(const char *caller)
{
    if (++m_dcCount > 1)
        return m_dc;
    if (m_drawSystem == NULL || !m_surface)
        return NULL;
    if (!m_surface->AcquireDC(&m_dc, "(unknown)")) {
        m_dc = NULL;
        return NULL;
    }
    return m_dc;
}

// 0x44eb90
void TDrawArea::Clear(const ui::Rect *rect, const ui::Color &color)
{
    RECT bounds;
    SetRect(&bounds, rect->x, rect->y, rect->x + rect->width, rect->y + rect->height);
    Clear(&bounds, color);
}

// 0x44ebf0
void TDrawArea::Clear(const RECT *rect, const ui::Color &color)
{
    if (m_bitsPerPixel == 32) {
        SurfaceColor fill;
        fill.kind = SurfaceColor::Rgb;
        fill.argb = color.ToD3DColor();
        m_surface->HWColorFill(fill, m_drawSystem->m_palette.pointer, rect);
    }
}

// 0x44ec30
void TDrawArea::ClearIndex(const ui::Rect *rect, unsigned char index)
{
    RECT bounds;
    SetRect(&bounds, rect->x, rect->y, rect->x + rect->width, rect->y + rect->height);
    ClearIndex(&bounds, index, false);
}

// 0x44ec90
void TDrawArea::ClearIndex(const RECT *rect, unsigned char index, bool invertAlpha)
{
    if (g_noColorFill == 0) {
        PtrClear(rect, index, invertAlpha);
        return;
    }
    if (m_surface) {
        SurfaceColor fill;
        fill.kind = SurfaceColor::Index;
        fill.index = index;
        Palette *palette = m_drawSystem->m_palette.pointer;
        if (m_bitsPerPixel == 32) {
            fill.kind = SurfaceColor::Rgb;
            unsigned int colour = palette->m_colours.entries[index];
            if ((invertAlpha ^ 1) != palette->m_invertAlpha)
                colour = ~(colour >> 24) << 24 | colour & 0xffffff;
            fill.argb = colour;
        }
        m_surface->HWColorFill(fill, palette, rect);
    }
}

// 0x44ed30
void TDrawArea::Copy(TDrawArea *destination, int x, int y, const RECT *rect, bool transparent)
{
    Surface *sourceSurface = m_surface.get();
    if (sourceSurface == NULL || destination == NULL)
        return;
    Surface *destinationSurface = destination->m_surface.get();
    if (destinationSurface == NULL)
        return;
    int left, top, right, bottom;
    int width, height;
    if (rect == NULL) {
        right = m_width;
        bottom = m_height;
        left = 0;
        top = 0;
        height = bottom;
        width = right;
    }
    else {
        right = rect->right;
        left = rect->left;
        if (right - left + x > destination->m_width)
            return;
        bottom = rect->bottom;
        top = rect->top;
        if (bottom - top + y > destination->m_height)
            return;
        width = m_width;
        height = m_height;
    }
    RECT to = {x, y, right - left + x, bottom - top + y};
    RECT from = {left, top, right, bottom};
    if (from.left < 0) {
        to.left -= from.left;
        from.left = 0;
    }
    if (from.top < 0) {
        to.top -= from.top;
        from.top = 0;
    }
    if (from.right > width) {
        to.right -= from.right - width;
        from.right = width;
    }
    if (from.bottom > height) {
        to.bottom -= from.bottom - height;
        from.bottom = height;
    }
    if (to.left < destination->m_clipLeft) {
        from.left += destination->m_clipLeft - to.left;
        to.left = destination->m_clipLeft;
    }
    if (to.top < destination->m_clipTop) {
        from.top += destination->m_clipTop - to.top;
        to.top = destination->m_clipTop;
    }
    if (to.right > destination->m_clipRight + 1) {
        int over = to.right - destination->m_clipRight - 1;
        to.right -= over;
        from.right -= over;
    }
    if (to.bottom > destination->m_clipBottom + 1) {
        int over = to.bottom - destination->m_clipBottom - 1;
        to.bottom -= over;
        from.bottom -= over;
    }
    if (to.right - to.left > 0 && to.bottom - to.top > 0 && from.right - from.left >= 0
        && from.bottom - from.top > 0) {
        g_areaCopied = 1;
        destinationSurface->HWCopyFrom(&to, sourceSurface, &from, m_transparent && transparent ? 1 : 0,
                                       m_drawSystem->m_palette.pointer);
    }
}

// 0x44ef50
bool TDrawArea::Copy(TDrawArea *source, const RECT *sourceRect, const RECT *destination)
{
    if (source == NULL || m_surface == nullptr || source->m_surface == nullptr)
        return false;
    return m_surface->HWCopyFrom(destination, source->m_surface.get(), sourceRect, 0,
                                 m_drawSystem->m_palette.pointer);
}

// 0x44efb0
bool TDrawArea::CopyFrom(TDrawArea *source, const RECT *sourceRect, int x, int y, bool transparent)
{
    if (source == NULL || m_surface == nullptr || source->m_surface == nullptr)
        return false;
    RECT to;
    to.left = x;
    to.top = y;
    to.right = sourceRect->right - sourceRect->left + x;
    to.bottom = sourceRect->bottom - sourceRect->top + y;
    return m_surface->HWCopyFrom(&to, source->m_surface.get(), sourceRect, transparent,
                                 m_drawSystem->m_palette.pointer);
}

// 0x44f060
void TDrawArea::DeleteShadowTables()
{
    if (m_shadowTables == NULL)
        return;
    for (int table = 0; table < 20; table++) {
        if (m_shadowTables[table] != NULL) {
            for (int row = 0; row < 256; row++) {
                if (m_shadowTables[table][row] != NULL) {
                    delete[] m_shadowTables[table][row];
                    m_shadowTables[table][row] = NULL;
                }
            }
        }
        if (m_shadowTables[table] != NULL) {
            delete[] m_shadowTables[table];
            m_shadowTables[table] = NULL;
        }
    }
    if (m_shadowTables != NULL) {
        delete[] m_shadowTables;
        m_shadowTables = NULL;
    }
}

// 0x44f100
void TDrawArea::DrawHorzLine(int x, int y, int length, const ui::Color &color)
{
    if (m_bits == NULL || x > m_clipRight || y < m_clipTop || y >= m_clipBottom || x + length <= m_clipLeft)
        return;
    if (x < m_clipLeft) {
        length += x - m_clipLeft;
        x = m_clipLeft;
    }
    int count = x + length > m_clipRight ? m_clipRight - x : length;
    unsigned int colour = color.ToD3DColor();
    unsigned int opacity = colour & 0xff000000;
    if (count < 1 || m_bitsPerPixel != 32)
        return;
    int pitch = m_pitch / 4;
    if (m_orientation != 1)
        y = m_height - y - 1;
    unsigned int *pixel = (unsigned int *)m_bits + pitch * y + x;
    if (opacity == 0) {
        while (count--)
            *pixel++ = colour;
        return;
    }
    // A colour over a pixel: the pixel's colours scaled by the colour's
    // alpha (inverted: 255 is transparent) with the colour's added, and the
    // alphas combined.
    unsigned int alpha = colour >> 24;
    for (int i = 0; i < count; i++) {
        unsigned int value = pixel[i];
        pixel[i] = (alpha - (255 - (value >> 24)) * alpha / 255) << 24
                   | ((value >> 8 & 0xff) * alpha / 255 << 8) + (colour & 0xff00)
                   | ((value >> 16 & 0xff) * alpha / 255 << 16) + (colour & 0xff0000)
                   | (value & 0xff) * alpha / 255 + (colour & 0xff);
    }
}

// 0x44f590
void TDrawArea::DrawHorzLine(int x, int y, int length, int index)
{
    DrawHorzLine(x, y, length, ui::Color(index, true));
}

// 0x44f5c0
// 0.832 (the ends picked by four selections, the
// executable's cmovle); left: the executable keeps the clipped x2 and y2 in
// locals where this build reuses the parameters' slots (new locals for them
// moved nothing): layout only.
void TDrawArea::DrawLine(int x1, int y1, int x2, int y2, unsigned char index)
{
    if (x1 == x2) {
        DrawVertLine(x1, y1, y2 - y1 + 1, index);
        return;
    }
    if (y1 == y2) {
        DrawHorzLine(x1, y1, x2 - x1 + 1, index);
        return;
    }
    if (m_bits == NULL)
        return;
    if (x1 < m_clipLeft)
        x1 = m_clipLeft;
    else if (x1 > m_clipRight)
        x1 = m_clipRight;
    if (x2 < m_clipLeft)
        x2 = m_clipLeft;
    else if (x2 > m_clipRight)
        x2 = m_clipRight;
    if (y1 < m_clipTop)
        y1 = m_clipTop;
    else if (y1 > m_clipBottom)
        y1 = m_clipBottom;
    if (y2 < m_clipTop)
        y2 = m_clipTop;
    else if (y2 > m_clipBottom)
        y2 = m_clipBottom;
    int startX = y1 <= y2 ? x1 : x2;
    int startY = y1 <= y2 ? y1 : y2;
    int endX = y1 <= y2 ? x2 : x1;
    int endY = y1 <= y2 ? y2 : y1;
    float offset = 0.0f;
    float step = (float)(abs(endX - startX) + 1) / (float)(endY - startY + 1);
    int run = (int)(step + 0.5f);
    if (run == 0)
        run = 1;
    if (startX > endX)
        step = -step;
    for (int y = startY; y <= endY; y++) {
        for (int i = (int)offset; (float)i < (float)run + offset; i++)
            SetPixel(startX + i, y, index);
        offset += step;
    }
}

// 0x44f770
// 0.901 (the ends ordered by ternaries in the executable's
// cmovle sense; the vertical case first, ifflip): the executable keeps the
// colour's address in a frame slot (layout only).
void TDrawArea::DrawLine(int x1, int y1, int x2, int y2, const ui::Color &color)
{
    int left = x1 <= x2 ? x1 : x2;
    int right = x1 <= x2 ? x2 : x1;
    int top = y1 <= y2 ? y1 : y2;
    int bottom = y1 <= y2 ? y2 : y1;
    if (left == right)
        DrawVertLine(left, top, bottom - top, color);
    else
        DrawHorzLine(left, top, right - left, color);
}

// 0x44f7d0
// Draws a line of a palette colour into the spans of an 8-bit area, a run of
// pixels for each line (Bresenham's).
// 0.896: the comparisons in the executable's operand
// order (lever ll) and the error's wrap computed then capped (lever jj).
// Left: frame slots and registers of the stepping loops, not read further.
// Two more comparisons turned the same way (lever ll).
void TDrawArea::DrawLineSpans(int x1, int y1, int x2, int y2, unsigned char index, SpanDrawer *spans)
{
    if (x2 == x1) {
        int top = y2, bottom = y1;
        if (y1 <= y2) {
            top = y1;
            bottom = y2;
        }
        for (int y = top; y <= bottom; y++)
            spans->fillLine(x1, x2, y, index);
        return;
    }
    if (y1 == y2) {
        spans->fillLine(x1, x2, y1, index);
        return;
    }
    int startX = x2, startY = y2;
    if (x2 >= x1) {
        startX = x1;
        startY = y1;
        x1 = x2;
        y1 = y2;
    }
    int width = x1 - startX + 1;
    int stepY = (startY < y1) * 2 - 1;
    int height = y1 - startY;
    if (startY >= y1)
        height = startY - y1;
    height++;
    if (width >= height) {
        int error = 0;
        int runStart = startX;
        int x;
        for (x = startX; x < x1; x++) {
            error += height;
            if (error >= width) {
                spans->fillLine(runStart, x, startY, index);
                runStart = x + 1;
                startY += stepY;
                error -= width;
            }
        }
        spans->fillLine(runStart, x, startY, index);
        return;
    }
    spans->fillLine(startX, startX, startY, index);
    int error = 0;
    while (startY != y1) {
        int next = error + width;
        startX = next < height ? startX : startX + 1;
        startY += stepY;
        spans->fillLine(startX, startX, startY, index);
        error = next;
        if (height <= error)
            error = next - height;
    }
}

// 0x44f930
void TDrawArea::DrawRect(int left, int top, int right, int bottom, const ui::Color &color, int thickness)
{
    AscendingOrder(left, right);
    AscendingOrder(top, bottom);
    int width = right - left;
    int height = bottom - top;
    for (; thickness > 0; thickness--) {
        bottom--;
        right--;
        DrawHorzLine(left, top, width, color);
        DrawHorzLine(left, bottom, width, color);
        DrawVertLine(left, top, height, color);
        DrawVertLine(right, top, height, color);
        width -= 2;
        height -= 2;
        top++;
        left++;
    }
}

// 0x44f9f0
void TDrawArea::DrawRect(int left, int top, int right, int bottom, unsigned char index)
{
    DrawRect(left, top, right, bottom, ui::Color(index, true), 1);
}

// 0x44fa20
void TDrawArea::DrawVertLine(int x, int y, int length, const ui::Color &color)
{
    if (m_bits == NULL || x < m_clipLeft || x >= m_clipRight || y >= m_clipBottom || y + length < m_clipTop)
        return;
    if (y < m_clipTop) {
        length += y - m_clipTop;
        y = m_clipTop;
    }
    int count = y + length > m_clipBottom ? m_clipBottom - y : length;
    if (count < 1)
        return;
    unsigned int colour = color.ToD3DColor();
    int step = m_pitch / 4;
    if (m_orientation != 1) {
        y = m_height - y - 1;
        step = -(m_pitch / 4);
    }
    unsigned int *pixel = (unsigned int *)m_bits + (m_pitch / 4) * y + x;
    if ((colour & 0xff000000) == 0) {
        for (int i = 0; i < count; i++) {
            *pixel = colour;
            pixel += step;
        }
        return;
    }
    unsigned int alpha = colour >> 24;
    for (int i = 0; i < count; i++) {
        unsigned int value = *pixel;
        *pixel = (alpha - (255 - (value >> 24)) * alpha / 255) << 24
                 | ((value >> 8 & 0xff) * alpha / 255 << 8) + (colour & 0xff00)
                 | ((value >> 16 & 0xff) * alpha / 255 << 16) + (colour & 0xff0000)
                 | (value & 0xff) * alpha / 255 + (colour & 0xff);
        pixel += step;
    }
}

// 0x44fbe0
void TDrawArea::DrawVertLine(int x, int y, int length, int index)
{
    DrawVertLine(x, y, length, ui::Color(index, true));
}

// 0x44fc10
// The clipped corners are locals of their own: clamped in place, the
// ordered parameters (their addresses taken) were copied below a stack
// cookie the executable has not.
void TDrawArea::FillRect(int left, int top, int right, int bottom, const ui::Color &color)
{
    if (m_bits == NULL)
        return;
    unsigned int premultiplied = color.ToD3DColorPremultiplied();
    AscendingOrder(left, right);
    AscendingOrder(top, bottom);
    if (left > m_clipRight || right < m_clipLeft || top > m_clipBottom || bottom < m_clipTop)
        return;
    int x0 = left < m_clipLeft ? m_clipLeft : left;
    int x1 = right > m_clipRight ? m_clipRight : right;
    int y0 = top < m_clipTop ? m_clipTop : top;
    int y1 = bottom > m_clipBottom ? m_clipBottom : bottom;
    int width = x1 - x0;
    int height = y1 - y0;
    unsigned int opacity = color.ToD3DColor() & 0xff000000;
    int step = m_pitch / 4;
    if (m_orientation != 1)
        y0 = m_height - y0 - 1;
    unsigned int *line = (unsigned int *)m_bits + step * y0 + x0;
    if (m_orientation != 1)
        step = -(m_pitch / 4);
    if (height <= 0)
        return;
    if (opacity == 0) {
        do {
            unsigned int *pixel = line;
            for (int count = width; count != 0; count--)
                *pixel++ = premultiplied;
            line += step;
        } while (--height != 0);
        return;
    }
    do {
        if (width > 0) {
            unsigned int alpha = premultiplied >> 24;
            for (int i = 0; i < width; i++) {
                unsigned int value = line[i];
                line[i] = (alpha - (255 - (value >> 24)) * alpha / 255) << 24
                          | ((value >> 8 & 0xff) * alpha / 255 << 8) + (premultiplied & 0xff00)
                          | ((value >> 16 & 0xff) * alpha / 255 << 16) + (premultiplied & 0xff0000)
                          | (value & 0xff) * alpha / 255 + (premultiplied & 0xff);
            }
        }
        line += step;
    } while (--height != 0);
}

// 0x450140
void TDrawArea::FillRect(int left, int top, int right, int bottom, int index)
{
    FillRect(left, top, right, bottom, ui::Color(index, true));
}

// 0x450170
void TDrawArea::GenerateLineTable()
{
    if (m_height > m_linesSize) {
        if (m_lines != NULL) {
            delete[] m_lines;
            m_lines = NULL;
        }
        m_linesSize = NextSize(m_linesSize, m_height);
        m_lines = new unsigned char *[m_linesSize];
        fillBytes((char *)m_lines, 0, m_linesSize * sizeof(unsigned char *));
        m_currentLines = m_lines;
    }
    unsigned char *line;
    int step;
    if (m_orientation == 1 || m_floatOffsets) {
        line = m_floatOffsets ? m_bits + m_pitch * 5 : m_bits;
        step = m_floatOffsets ? m_width : m_pitch;
    }
    else {
        line = m_bits + (m_height - 1) * m_pitch;
        step = -m_pitch;
    }
    for (int y = 0; y < m_height; y++) {
        m_lines[y] = line;
        line += step;
    }
    m_tableBits = m_bits;
    m_linesStale = false;
    if (m_offsetLines != NULL)
        m_offsetLinesStale = true;
}

// 0x450260
void TDrawArea::GenerateOffsetLineTable()
{
    if (m_height > m_offsetLinesSize) {
        if (m_offsetLines != NULL) {
            delete[] m_offsetLines;
            m_offsetLines = NULL;
        }
        m_offsetLinesSize = NextSize(m_offsetLinesSize, m_height);
        m_offsetLines = new unsigned char *[m_offsetLinesSize];
        fillBytes((char *)m_offsetLines, 0, m_offsetLinesSize * sizeof(unsigned char *));
    }
    int line = m_floatOffsetY;
    int offset;
    if (m_bitsPerPixel == 8)
        offset = m_floatOffsetX;
    else if (m_bitsPerPixel == 32)
        offset = m_floatOffsetX * 4;
    else
        offset = 0;
    for (int y = 0; y < m_height; y++) {
        m_offsetLines[y] = m_lines[line] + offset;
        line = line + 1 < m_height ? line + 1 : 0;
    }
    m_currentLines = m_offsetLines;
    m_offsetLinesStale = false;
}

// 0x450330
unsigned char *TDrawArea::GetPtr(int x, int y)
{
    if (m_bits == NULL)
        return NULL;
    int bytes = m_bitsPerPixel == 8 ? 1 : 4;
    if (m_orientation == 1)
        return m_bits + m_pitch * y + bytes * x;
    return m_bits + (m_height - y - 1) * m_pitch + bytes * x;
}

// 0x450380
HINSTANCE TDrawArea::GetWindowInstance()
{
    return m_drawSystem->m_instance;
}

// 0x450390
void TDrawArea::Init(TDrawSystem *drawSystem, int width, int height, int type, int bitsPerPixel)
{
    m_primary = type == Surface::Primary;
    m_composition = type == Surface::Texture;
    m_drawSystem = drawSystem;
    m_type = type;
    m_floatOffsets = type == Surface::Alpha;
    if (bitsPerPixel == 0)
        bitsPerPixel = m_drawSystem->GetDefaultBitsPerPixel(type);
    m_bitsPerPixel = bitsPerPixel;
    m_window = m_drawSystem->m_window;
    SetSize(width, height);
}

// 0x4503f0
bool TDrawArea::IsDCAcquired()
{
    return m_dc != NULL;
}

// 0x450400
bool TDrawArea::IsLocked()
{
    return m_surface->m_lockCount > 0;
}

// A read of the file, its Result returned as the executable's flagged
// temporary (lever p).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    return file->Read(data, size);
}

// 0x450410
// The tables of a ".bln" file: 20 of 256 by 256 bytes, behind a version 1.0.
// False, without tables, when the file is missing or its version another.
// Same 0.771 (the file a one-element array `= {NULL}`, levers ag
// and ba; the line index unsigned, lever nn; the
// readFile, lever p, gives the line's read its flagged temporary): the
// calls, tests and stores are the executable's in order. Left: the
// executable flags the line's Result with bit 0x4 (a bit 0x2 it never sets
// lies between), expands the Result's destructor in the loop where this
// build calls it (the inlining budget, not a lever), and lays the frame
// out in another order. Checked in a run. The file's
// null is stored again (lever dx, nullscan; nothing is released).
// The tables from operator new[] as the executable's (malloc
// would score alike in compare.py: callscan.py's RT line), called by
// name (0.771): with new-expressions this build keeps `this` in a register
// across the calls where the executable reloads it (0.762).
// A read that fails ends that table's lines, the next table goes on. The file
// system's m_lastCloseSucceeded is what the close of the file left.
bool TDrawArea::LoadShadowTables(const char *name, int storagePoint)
{
    if (name == NULL || *name == 0)
        return false;
    if (m_shadowTables != NULL)
        DeleteShadowTables();
    m_shadowTableName = name;
    m_shadowTableId = storagePoint;
    String path("%s%s", g_fileSystem->GetStoragePointPath(static_cast<StoragePoint>(storagePoint)), name);
    if (!g_fileSystem->FileExists(path.cString(), static_cast<StoragePoint>(0)))
        path.Replace("<locale>", "en", 0);
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    bool loaded;
    Result opened = g_fileSystem->OpenFile(file, path.cString(), 0x1104);
    if (opened) {
        float version;
        bool valid = file[0].pointer->Read(&version) && version == 1.0f;
        if (valid) {
            m_shadowTables = static_cast<unsigned char ***>(operator new[](0x50));
            for (int table = 0; table < 20; table++) {
                m_shadowTables[table] = static_cast<unsigned char **>(operator new[](0x400));
                for (unsigned int line = 0; line < 256; line++) {
                    m_shadowTables[table][line] = static_cast<unsigned char *>(operator new[](0x100));
                    if (!readFile(file[0].pointer, m_shadowTables[table][line], 0x100))
                        break;
                }
            }
        }
        file[0] = NULL;
        if (g_fileSystem->m_lastCloseSucceeded && version == 1.0f) {
            loaded = true;
        } else {
            DeleteShadowTables();
            loaded = false;
        }
    } else {
        loaded = false;
    }
    return loaded;
}

// 0x450820
unsigned char *TDrawArea::Lock(const char *caller)
{
    if (m_drawSystem == NULL || !m_surface)
        return NULL;
    void *bits = NULL;
    int pitch = 0;
    if (!m_surface->Lock(&bits, &pitch, caller != NULL ? caller : "(unknown caller)"))
        return NULL;
    m_bits = (unsigned char *)bits;
    SetInfo();
    m_pitch = pitch;
    m_bitmapInfo->bmiHeader.biWidth = pitch;
    m_videoMemory = m_surface->IsVideoMemory();
    if (m_linesStale || m_bits != m_tableBits)
        GenerateLineTable();
    if (m_offsetLinesStale)
        GenerateOffsetLineTable();
    return m_bits;
}

// 0x4508f0
// Gives what is drawn in a rectangle (every pixel neither transparent,
// 0xff000000, nor of the outline's colour) an outline of a colour of one
// pixel in the transparent pixels around it. The first colour is read and
// not used. The clipped corners are locals of their own, as in FillRect
// (the same reason). Same 0.89: the executable computes the first
// line's offset in each branch of the orientation's test; the reads, tests
// and stores are the same. Layout only (two attempts).
void TDrawArea::Outline(int left, int top, int right, int bottom, const ui::Color &unused,
                        const ui::Color &color)
{
    if (m_bits == NULL)
        return;
    unused.ToD3DColorPremultiplied();
    unsigned int outline = color.ToD3DColorPremultiplied();
    AscendingOrder(left, right);
    AscendingOrder(top, bottom);
    if (left > m_clipRight || right < m_clipLeft || top > m_clipBottom || bottom < m_clipTop)
        return;
    int x0 = left < m_clipLeft ? m_clipLeft : left;
    int x1 = right > m_clipRight ? m_clipRight : right;
    int y0 = top < m_clipTop ? m_clipTop : top;
    int y1 = bottom > m_clipBottom ? m_clipBottom : bottom;
    int height = y1 - y0;
    int row = m_pitch / 4;
    if (m_orientation != 1)
        y0 = m_height - y0 - 1;
    unsigned int *line = (unsigned int *)m_bits + row * y0 + x0;
    if (m_orientation != 1)
        row = -(m_pitch / 4);
    int next = row / m_width;
    for (int y = 1; y < height - 1; y++) {
        line += row;
        for (int x = 0; x < x1 - x0; x++) {
            unsigned int pixel = line[x];
            if (pixel == 0xff000000 || pixel == outline)
                continue;
            if (line[x - row - next] == 0xff000000)
                line[x - row - next] = outline;
            if (line[x - row] == 0xff000000)
                line[x - row] = outline;
            if (line[x + next - row] == 0xff000000)
                line[x + next - row] = outline;
            if (line[x - next] == 0xff000000)
                line[x - next] = outline;
            if (line[x + next] == 0xff000000)
                line[x + next] = outline;
            if (line[x + row - next] == 0xff000000)
                line[x + row - next] = outline;
            if (line[x + row] == 0xff000000)
                line[x + row] = outline;
            if (line[x + next + row] == 0xff000000)
                line[x + next + row] = outline;
        }
    }
}

// 0x450b40
void TDrawArea::PtrClear(const ui::Rect *rect, unsigned char index, bool invertAlpha)
{
    RECT bounds;
    SetRect(&bounds, rect->x, rect->y, rect->x + rect->width, rect->y + rect->height);
    PtrClear(&bounds, index, invertAlpha);
}

// 0x450ba0
void TDrawArea::PtrClear(const RECT *rect, unsigned char index, bool invertAlpha)
{
    int left, top, right, bottom;
    if (!Clip(&left, &top, &right, &bottom, rect, m_width - 1, m_height - 1, false))
        return;
    int height = bottom - top + 1;
    int width = right - left + 1;
    if (Lock("::PtrClear") == NULL)
        return;
    if (m_bitsPerPixel == 8) {
        for (; height > 0; height--, top++) {
            if (width > 0)
                fillBytes((char *)m_currentLines[top] + left, index, width);
        }
    }
    else if (m_bitsPerPixel == 32) {
        unsigned int colour = m_drawSystem->m_palette.pointer->getColour(index, !invertAlpha).argb;
        for (; height > 0; height--) {
            unsigned int *pixel = (unsigned int *)m_currentLines[top++];
            for (int count = right - left + 1; count != 0; count--)
                *pixel++ = colour;
        }
    }
    Unlock("::PtrClear");
}

// 0x450cf0
// Copies the pixels of a rectangle (x, y, width, height) of this 8-bit area
// that lie in its spans to (x, y) of another. Within a span, the original
// copies with an inline assembler block. The row count and the
// source row one-element arrays, the slots under the cookie where the
// executable keeps them (0.760); the copy loop is the gap left.
void TDrawArea::PtrSpanCopy(TDrawArea *destination, int x, int y, const ui::Rect *rect,
                            Span **spans)
{
    RECT bounds;
    SetRect(&bounds, rect->x, rect->y, rect->x + rect->width, rect->y + rect->height);
    if (bounds.left < 0 || bounds.left > bounds.right || bounds.right >= m_width || bounds.top < 0
        || bounds.top > bounds.bottom || bounds.bottom >= m_height)
        return;
    int rows[1] = {bounds.bottom - bounds.top + 1};
    if (x < 0 || x >= destination->m_width || y < 0 || y >= destination->m_height)
        return;
    if (rows[0] + y > destination->m_height)
        rows[0] = destination->m_height - y;
    unsigned char **sourceLines = m_currentLines;
    unsigned char **destinationLines = destination->m_currentLines;
    int sourceY = bounds.top;
    int destinationY = y;
    do {
        unsigned char *from[1] = {sourceLines[sourceY] + bounds.left};
        unsigned char *to = destinationLines[destinationY] + x;
        for (Span *span = spans[sourceY]; span != NULL; span = span->next)
            memcpy(to + span->left, from[0] + span->left, span->right - span->left + 1);
        sourceY++;
        destinationY++;
    } while (--rows[0] != 0);
}

// 0x450e50
void TDrawArea::ReleaseDC(const char *caller)
{
    if (--m_dcCount == 0 && m_drawSystem != NULL && m_surface) {
        m_surface->ReleaseDC(&m_dc, "(unknown)");
        m_dc = NULL;
    }
}

// 0x450e80
void TDrawArea::SetClipRect(const ui::Rect *rect)
{
    RECT bounds;
    SetRect(&bounds, rect->x, rect->y, rect->x + rect->width, rect->y + rect->height);
    SetClipRect(&bounds);
}

// 0x450ed0
void TDrawArea::SetClipRect(int left, int top, int right, int bottom)
{
    m_clipLeft = left;
    m_clipTop = top;
    m_clipRight = right;
    m_clipBottom = bottom;
    ClampTo(m_clipLeft, 0, m_width - 1);
    ClampTo(m_clipTop, 0, m_height - 1);
    ClampTo(m_clipRight, 0, m_width);
    ClampTo(m_clipBottom, 0, m_height);
    if (m_spans != NULL && m_height != m_spans->m_height) {
        delete m_spans;
        m_spans = NULL;
    }
    if (m_spans == NULL)
        m_spans = new SpanList(m_width, m_height);
    m_spans->Reset();
    m_spans->SetBounds(m_clipLeft, m_clipTop, m_clipRight, m_clipBottom);
    for (int y = m_clipTop; y <= m_clipBottom; y++)
        m_spans->AddSpan(m_clipLeft, m_clipRight, y);
    m_currentSpans = m_spans;
}

// 0x451040
void TDrawArea::SetClipRect(const RECT *rect)
{
    if (Clip((RECT *)&m_clipLeft, rect, m_width, m_height, true))
        SetClipRect(m_clipLeft, m_clipTop, m_clipRight, m_clipBottom);
}

// 0x451080
void TDrawArea::SetDrawSystem(TDrawSystem *drawSystem)
{
    s_drawSystem = drawSystem;
}

// 0x451090
void TDrawArea::SetFloatOffsets(int x, int y)
{
    if (m_height != 0 && m_floatOffsets && x >= 0 && y >= 0 && (x != m_floatOffsetX || y != m_floatOffsetY)) {
        m_floatOffsetX = x;
        m_floatOffsetY = y;
        m_offsetLinesStale = true;
        if (m_bits != NULL)
            GenerateOffsetLineTable();
    }
}

// 0x4510e0
void TDrawArea::SetInfo()
{
    void *bits = NULL;
    int pitch = 0;
    if (m_surface && m_surface->GetInfo(&bits, &pitch, NULL, NULL)) {
        m_pitch = pitch;
        m_bitmapInfo->bmiHeader.biWidth = pitch;
        m_videoMemory = m_surface->IsVideoMemory();
    }
}

// 0x451150
void TDrawArea::SetPixel(int x, int y, unsigned char alpha, unsigned char red, unsigned char green,
                         unsigned char blue)
{
    if (m_bits == NULL || x < m_clipLeft || x > m_clipRight || y < m_clipTop || y > m_clipBottom
        || m_bitsPerPixel != 32)
        return;
    int line;
    if (m_orientation == 1)
        line = (m_pitch / 4) * y;
    else
        line = (m_height - y - 1) * (m_pitch / 4);
    ((unsigned int *)m_bits)[line + x] = alpha << 24 | red << 16 | green << 8 | blue;
}

// 0x4511e0
void TDrawArea::SetPixel(int x, int y, unsigned char index)
{
    if (x < m_clipLeft || x > m_clipRight || y < m_clipTop || y > m_clipBottom)
        return;
    if (m_bitsPerPixel == 8) {
        if (m_orientation != 1) {
            m_bits[(m_height - y - 1) * m_pitch + x] = index;
            return;
        }
        m_bits[m_pitch * y + x] = index;
        return;
    }
    if (m_bitsPerPixel == 32) {
        int line;
        if (m_orientation != 1)
            line = (m_height - y - 1) * (m_pitch / 4);
        else
            line = (m_pitch / 4) * y;
        ((unsigned int *)m_bits)[line + x] = m_drawSystem->m_palette.pointer->m_colours.entries[index];
    }
}

// 0x4512a0
void TDrawArea::SetSize(int width, int height)
{
    if (m_drawSystem->m_device != NULL && m_type != 0 && width > 0 && height > 0
        && (width != m_width || height != m_height || m_surface == nullptr)) {
        int surfaceHeight = !m_floatOffsets ? height : height + 10;
        m_bitmapInfo->bmiHeader.biWidth = width;
        m_bitmapInfo->bmiHeader.biHeight = m_orientation != 1 ? surfaceHeight : -surfaceHeight;
        m_width = width;
        m_height = height;
        m_surface = nullptr;
        if (!m_primary) {
            bool systemMemory = m_floatOffsets || m_forceSystemMemory;
            m_surface.reset(m_drawSystem->CreateSurface(m_name.cString(), m_width, surfaceHeight, m_bitsPerPixel,
                                                        systemMemory, m_type));
            if (m_surface && m_surface->m_valid) {
                m_surface->HWColorFill(SurfaceColor(SurfaceColor::Index, 0), m_drawSystem->m_palette.pointer, NULL);
                SetInfo();
                m_linesStale = true;
                if (m_offsetLines != NULL)
                    m_offsetLinesStale = true;
            }
        }
        else {
            m_surface.reset(m_drawSystem->CreateSurface(m_name.cString(), m_width, m_height, m_bitsPerPixel, false,
                                                        Surface::Primary));
        }
        SetClipRect((const RECT *)NULL);
    }
    if (m_spans != NULL) {
        delete m_spans;
        m_spans = NULL;
    }
    m_spans = new SpanList(width, height);
    for (int y = 0; y < height; y++)
        m_spans->AddSpan(0, width - 1, y);
    m_currentSpans = m_spans;
}

// 0x4514b0
void TDrawArea::SetTrans(bool transparent, unsigned char index)
{
    m_transparent = transparent;
    m_colorKey = SurfaceColor(SurfaceColor::Index, transparent ? index : 0xff);
    if (transparent && m_surface && m_drawSystem != NULL) {
        SurfaceColor key(SurfaceColor::Index, index);
        m_surface->SetSrcColorKey(key);
    }
}

// 0x451530
void TDrawArea::Unlock(const char *caller)
{
    if (m_drawSystem != NULL && m_surface) {
        m_surface->Unlock(caller != NULL ? caller : "(unknown caller)");
        if (!(m_surface->m_lockCount > 0))
            m_bits = NULL;
    }
}

// 0x451570
Palette::Colour Palette::getColour(int index, int invertAlpha) const
{
    unsigned int colour = m_colours.entries[index];
    if (invertAlpha == m_invertAlpha)
        return colour;
    return ~(colour >> 24) << 24 | colour & 0xffffff;
}
