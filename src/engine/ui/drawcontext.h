// drawcontext.h: the drawing context of the interface: what the panels and
// the drawables draw into. It holds a draw area (engine/render/drawarea.h)
// either locked, to write its pixels (rectangles, lines, pixels), or with the
// device context of Windows' GDI acquired, to draw text in a font and a
// colour; each drawing switches it to the mode it needs, and the destructor
// puts the area back in the mode it was found in. The clipping rectangle,
// the font and the colour of the text go with it into either mode.
//
// Original path: not known; engine/ui/drawcontext.h is provisional. The class
// has no virtual function, so no type information names it; ui::DrawContext,
// DrawState and every member name are ours, chosen to sort as the compiler
// emitted the functions (drawcontext.cpp says how).

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/palette.h"
#include "engine/ui/font.h"

class TDrawArea;

namespace ui {

// What a context draws text with, as GetState saves it and SetState puts it
// back: the colour of the text, the clipping rectangle and the font. 0x1c
// bytes.
struct DrawState {
    DrawState() : textColor(), clip(0, 0, 0, 0), font() {}

    Color textColor;                // +0x0
    Rect clip;                      // +0x8
    ref_ptr<const Font> font;       // +0x18
};

// 0x34 bytes, a class /sdl zeroes before its constructor.
class DrawContext {
public:
    // What holds the area: nothing, its lock, or its device context.
    enum Mode {
        NONE = 0,
        LOCKED = 1,
        DC = 2,
    };

    // A context of a device context only (no area).
    DrawContext(HDC dc);                                            // 0x49e310
    // A context of an area, in the mode the area is in.
    DrawContext(TDrawArea *area);                                   // 0x49e3c0
    // Puts the area back in the mode it was found in, and deletes the
    // clipping region.
    ~DrawContext();                                                 // 0x49e4b0

    // Gives the device context its old font and no clipping region.
    void ClearDCState();                                            // 0x49e530
    // A region of the rectangle's pixels, its right and bottom edges in.
    HRGN CreateClipRegion(const Rect &rect);                        // 0x49e560
    // Locks the area (letting go of the device context first), clipped to
    // the clipping rectangle.
    void Direct();                                                  // 0x49e590
    // Fill a rectangle, draw a line or a rectangle's outline in a colour.
    void DrawFilledRect(const Rect &rect, const Color &color);      // 0x49e620
    // DrawLine's width is not read (the callers pass 1).
    void DrawLine(const Position &from, const Position &to, const Color &color, int width);  // 0x49e650
    void DrawRect(const Rect &rect, const Color &color, int thickness);           // 0x49e680
    // Acquires the area's device context (unlocking it first), with the
    // font, the colour of the text, the clipping region and transparent text
    // backgrounds.
    void EnterGDI();                                                // 0x49e6c0
    Rect GetClip() const;                                           // 0x49e770
    // The area, locked; the device context, acquired.
    TDrawArea *GetDrawArea();                                       // 0x49e7a0
    HDC GetHDC();                                                   // 0x49e7b0
    DrawState GetState() const;                                     // 0x49e7c0
    // An outline of a colour around what is drawn in a rectangle.
    void Outline(const Rect &rect, const Color &unused, const Color &color);  // 0x49e8b0
    // Puts the area back in the mode it was found in.
    void Restore();                                                 // 0x49e8f0
    // Clips the drawing to a rectangle (s_noClip for none).
    void SetClip(const Rect &rect);                                 // 0x49e990
    // The font of the text; selected at once when the device context is
    // held.
    void SetFont(const ref_ptr<const Font> &font);                  // 0x49ea90
    // A pixel of a colour of a palette (0xAARRGGBB, an alpha of 0 opaque):
    // the bitmap picture's draw (dibpicture.cpp) is its only caller.
    void SetPixel(int x, int y, const Palette::Colour &color);      // 0x49eaf0
    void SetState(const DrawState &state);                          // 0x49eb30
    void SetTextColor(const Color &color);                          // 0x49eb60

    // The rectangle of no clipping, four -1 (0xaacebc).
    static Rect s_noClip;

    TDrawArea *m_area;              // +0x0, null for a context of a device context only
    int m_initialMode;              // +0x4, a Mode
    int m_mode;                     // +0x8
    HDC m_dc;                       // +0xc
    // +0x10: what the text is drawn with.
    struct Settings {
        Settings() : font(), textColor(), clip(s_noClip) {}

        ref_ptr<const Font> font;   // +0x0
        Color textColor;            // +0x4
        Rect clip;                  // +0xc
    } m_settings;
    HRGN m_clipRegion;              // +0x2c
    HGDIOBJ m_oldFont;              // +0x30, the font the device context had
};

// The state of a context saved while it lives, and put back when it goes
// (class name not known; inline, ShapeImageDrawable::Draw expands it).
class DrawStateSaver {
public:
    DrawStateSaver(DrawContext *context) : m_context(context) { m_state = context->GetState(); }
    ~DrawStateSaver() { m_context->SetState(m_state); }

    DrawContext *m_context;         // +0x0
    DrawState m_state;              // +0x4
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DrawState, clip) == 0x8, "");
static_assert(offsetof(DrawState, font) == 0x18, "");
static_assert(sizeof(DrawState) == 0x1c, "");
static_assert(offsetof(DrawContext, m_dc) == 0xc, "");
static_assert(offsetof(DrawContext, m_settings) == 0x10, "");
static_assert(offsetof(DrawContext, m_clipRegion) == 0x2c, "");
static_assert(sizeof(DrawContext) == 0x34, "");
#endif

} // namespace ui
