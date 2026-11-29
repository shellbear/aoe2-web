// drawcontext.cpp: the drawing context of the interface (drawcontext.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x49e310 to 0x49eb90, in front of engine/ui/font.cpp: the two
// constructors, the destructor, then the methods in the order of their
// decorated names (the names are chosen to fit it), the last one setting the
// colour of the text. Its data are the rectangle of no clipping (0xaacebc,
// four -1) and, probably, white (0xaacecc, src/Decomp/Data.cpp).
//
// The test of a rectangle against the one of no clipping (0x49e880) is an
// inline member of the rectangle's class kept out of line once: SetClip
// calls it, Direct and EnterGDI expand the test (written out there).

#include "engine/ui/drawcontext.h"

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/ui/font.h"

// Defined here.

ui::Rect ui::DrawContext::s_noClip(-1, -1, -1, -1);

// 0x49e310
ui::DrawContext::DrawContext(HDC dc) : m_area(NULL), m_dc(dc), m_clipRegion(NULL), m_oldFont(NULL)
{
    m_initialMode = DC;
    m_mode = DC;
}

// 0x49e3c0
ui::DrawContext::DrawContext(TDrawArea *area) : m_area(area), m_dc(NULL), m_clipRegion(NULL), m_oldFont(NULL)
{
    if (area->IsLocked())
        m_initialMode = LOCKED;
    else if (area->IsDCAcquired()) {
        m_dc = area->m_dc;
        m_initialMode = DC;
    }
    else
        m_initialMode = NONE;
    m_mode = m_initialMode;
}

// 0x49e4b0
ui::DrawContext::~DrawContext()
{
    Restore();
    if (m_clipRegion != NULL) {
        DeleteObject(m_clipRegion);
        m_clipRegion = NULL;
    }
}

// 0x49e530
void ui::DrawContext::ClearDCState()
{
    if (m_oldFont != NULL) {
        SelectObject(m_dc, m_oldFont);
        m_oldFont = NULL;
    }
    SelectClipRgn(m_dc, NULL);
}

// 0x49e560
HRGN ui::DrawContext::CreateClipRegion(const Rect &rect)
{
    return CreateRectRgn(rect.x, rect.y, rect.x + rect.width + 1, rect.y + rect.height + 1);
}

// 0x49e590
void ui::DrawContext::Direct()
{
    if (m_mode == LOCKED)
        return;
    if (m_mode == DC) {
        ClearDCState();
        m_area->ReleaseDC(NULL);
        m_dc = NULL;
    }
    m_area->Lock(NULL);
    const Rect &clip = m_settings.clip;
    if (s_noClip.x == clip.x && s_noClip.y == clip.y && s_noClip.width == clip.width &&
        s_noClip.height == clip.height)
        m_area->SetClipRect(static_cast<const RECT *>(NULL));
    else
        m_area->SetClipRect(clip.x, clip.y, clip.x + clip.width, clip.y + clip.height);
    m_mode = LOCKED;
}

// 0x49e620
void ui::DrawContext::DrawFilledRect(const Rect &rect, const Color &color)
{
    Direct();
    m_area->FillRect(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height, color);
}

// 0x49e650
void ui::DrawContext::DrawLine(const Position &from, const Position &to, const Color &color, int)
{
    Direct();
    m_area->DrawLine(from.x, from.y, to.x, to.y, color);
}

// 0x49e680
void ui::DrawContext::DrawRect(const Rect &rect, const Color &color, int thickness)
{
    Direct();
    m_area->DrawRect(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height, color, thickness);
}

// 0x49e6c0
void ui::DrawContext::EnterGDI()
{
    if (m_mode == DC)
        return;
    if (m_mode == LOCKED)
        m_area->Unlock(NULL);
    m_dc = m_area->AcquireDC(NULL);
    m_mode = DC;
    if (m_settings.font.pointer != NULL)
        m_oldFont = SelectObject(m_dc, m_settings.font.pointer->m_font);
    ::SetTextColor(m_dc, m_settings.textColor.ToColorRef());
    const Rect &clip = m_settings.clip;
    if (!(s_noClip.x == clip.x && s_noClip.y == clip.y && s_noClip.width == clip.width &&
          s_noClip.height == clip.height)) {
        if (m_clipRegion == NULL)
            m_clipRegion = CreateClipRegion(clip);
        SelectClipRgn(m_dc, m_clipRegion);
    }
    SetBkMode(m_dc, TRANSPARENT);
}

// 0x49e770
ui::Rect ui::DrawContext::GetClip() const
{
    return m_settings.clip;
}

// 0x49e7a0
TDrawArea *ui::DrawContext::GetDrawArea()
{
    Direct();
    return m_area;
}

// 0x49e7b0
HDC ui::DrawContext::GetHDC()
{
    EnterGDI();
    return m_dc;
}

// 0x49e7c0
ui::DrawState ui::DrawContext::GetState() const
{
    DrawState state;
    state.clip = m_settings.clip;
    state.font = m_settings.font;
    state.textColor = m_settings.textColor;
    return state;
}

// 0x49e8b0
void ui::DrawContext::Outline(const Rect &rect, const Color &unused, const Color &color)
{
    Direct();
    m_area->Outline(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height, unused, color);
}

// 0x49e880
__declspec(noinline) inline bool ui::Rect::IsClipping() const
{
    return !(DrawContext::s_noClip.x == x && DrawContext::s_noClip.y == y && DrawContext::s_noClip.width == width &&
             DrawContext::s_noClip.height == height);
}

// 0x49e8f0
void ui::DrawContext::Restore()
{
    if (m_initialMode == NONE) {
        if (m_mode == DC) {
            ClearDCState();
            m_area->ReleaseDC(NULL);
            return;
        }
        if (m_mode == LOCKED) {
            m_area->Unlock(NULL);
            return;
        }
    }
    if (m_initialMode == DC) {
        if (m_mode == NONE || m_mode == LOCKED) {
            if (m_mode == LOCKED)
                m_area->Unlock(NULL);
            m_area->AcquireDC(NULL);
            return;
        }
        if (m_mode == DC)
            ClearDCState();
    }
    if (m_initialMode == LOCKED) {
        if (m_mode == NONE || m_mode == DC) {
            if (m_mode == DC) {
                ClearDCState();
                m_area->ReleaseDC(NULL);
            }
            m_area->Lock(NULL);
        }
    }
}

// 0x49e990
// The device context gets a new region; a locked area, the new clipping
// rectangle.
void ui::DrawContext::SetClip(const Rect &rect)
{
    Rect &clip = m_settings.clip;
    if (clip.x == rect.x && clip.y == rect.y && clip.width == rect.width && clip.height == rect.height)
        return;
    if (m_mode == DC)
        SelectClipRgn(m_dc, NULL);
    if (m_clipRegion != NULL) {
        DeleteObject(m_clipRegion);
        m_clipRegion = NULL;
    }
    clip = rect;
    if (m_mode == DC) {
        if (s_noClip.x == rect.x && s_noClip.y == rect.y && s_noClip.width == rect.width &&
            s_noClip.height == rect.height)
            SelectClipRgn(m_dc, NULL);
        else {
            m_clipRegion = CreateClipRegion(clip);
            SelectClipRgn(m_dc, m_clipRegion);
        }
    }
    else if (m_mode == LOCKED) {
        if (rect.IsClipping())
            m_area->SetClipRect(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height);
        else
            m_area->SetClipRect(static_cast<const RECT *>(NULL));
    }
}

// 0x49ea90
void ui::DrawContext::SetFont(const ref_ptr<const Font> &font)
{
    if (m_settings.font.pointer != font.pointer) {
        m_settings.font = font;
        if (m_dc != NULL && font.pointer != NULL) {
            HGDIOBJ old = SelectObject(m_dc, font.pointer->m_font);
            if (m_oldFont == NULL)
                m_oldFont = old;
        }
    }
}

// 0x49eaf0
void ui::DrawContext::SetPixel(int x, int y, const Palette::Colour &color)
{
    Direct();
    unsigned int argb = color.argb;
    m_area->SetPixel(x, y, argb >> 24, argb >> 16, argb >> 8, argb);
}

// 0x49eb30
void ui::DrawContext::SetState(const DrawState &state)
{
    SetClip(state.clip);
    SetFont(state.font);
    SetTextColor(state.textColor);
}

// 0x49eb60
void ui::DrawContext::SetTextColor(const Color &color)
{
    m_settings.textColor = color;
    if (m_dc != NULL)
        ::SetTextColor(m_dc, color.ToColorRef());
}
