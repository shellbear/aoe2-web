// progressbarpanel.h: a panel that shows how far something got (0 to 100
// per cent): a bar of one colour between two other colours, in a rectangle,
// with a text panel over it for the progress (ProgressBarPanel, by RTTI: a
// name the executable keeps). The lobby's list uses one for the transfer of
// each player's files: its text is the files done and all of them ("%d/%d",
// 0x9d0fc8), its progress the percentage, and its fill colour one of the
// three FileTransferBar colours.
//
// Original path: not known. No file of the original tree is named for this
// class: its code lies from 0x719ab0 (the clamping helper of its file) to
// 0x719fc0, in the middle of the old interface's panels (TRIBE_Panel_Object
// at 0x719060, TRIBE_Panel_Performance at 0x71a230), and the setup screen's
// factory (game/ui/gamesetupscreen/gamesetupscreen.cpp, 0x64f0e0) makes one.
// It is put in engine/ui/ because it is one of the engine's panels: it
// derives Panel, keeps a TextPanel and draws through ui::DrawContext. The
// file's functions are:
//   0x719ab0   the clamp helper its setter expands (not the class's)
//   0x719ad0   the constructor
//   0x719d40   slot 0, its deleting destructor
//   0x719dd0   slot 15, its draw
//   0x719f10   set_fill_color
//   0x719f30   set_progress
//   0x719f70   slot 1, set_rect
//   0x719fc0   set_text
// 0x719fd0 is not a function: it is the `pushl %eax` of 0x719fc0's
// prologue. The function behind 0x719fc0 starts at 0x71a030.
//
// The layout is read from the constructor: Panel (0x130 bytes), the
// percentage at +0x130, the bar's three colours at +0x134, +0x13c and
// +0x144, the inner rectangle at +0x14c and a handle to the TextPanel that
// shows the percentage at +0x15c. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/handleobject.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"

class ProgressBarPanel : public Panel {
public:
    // 0x719ad0: a bar of a parent's rectangle less `inner`, its three
    // colours, and the inner rectangle the bar is drawn in.
    ProgressBarPanel(Panel *parent, const ui::Rect &rect, const ui::Color &color, const ui::Color &second,
                     const ui::Color &third, const ui::Rect &inner);
    // Slot 0, 0x719d40 (the compiler's deleting destructor).
    // The destructor is the compiler's own (implicit, see the .cpp).
    // Slot 1, 0x719f70: the panel's rectangle, and the text's over it.
    void set_rect(const ui::Rect &rect) override;
    // Slot 15, 0x719dd0: the bar and its text.
    void draw() override;

    // 0x719f30: how far it got, 0 to 100; a value outside is brought into
    // range (the clamp helper at 0x719ab0).
    void set_progress(unsigned int percent);
    // 0x719f10: the colour of the filled part of the bar.
    void set_fill_color(const ui::Color &color);
    // 0x719fc0: the text over the bar, by value as the executable passes it
    // (the lobby's list gives it the files transferred and their count).
    void set_text(String text);

    int m_progress;             // +0x130, the percentage, 0 at first
    ui::Color m_backgroundColor; // +0x134, the bar's unfilled colour
    ui::Color m_borderColor;    // +0x13c, its border's
    ui::Color m_fillColor;      // +0x144, the filled part's
    ui::Rect m_inner;           // +0x14c, the bar's margin in the rectangle
    Handle<TextPanel> m_text;   // +0x15c, the text over the bar
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ProgressBarPanel, m_progress) == 0x130, "");
static_assert(offsetof(ProgressBarPanel, m_backgroundColor) == 0x134, "");
static_assert(offsetof(ProgressBarPanel, m_borderColor) == 0x13c, "");
static_assert(offsetof(ProgressBarPanel, m_fillColor) == 0x144, "");
static_assert(offsetof(ProgressBarPanel, m_inner) == 0x14c, "");
static_assert(offsetof(ProgressBarPanel, m_text) == 0x15c, "");
static_assert(sizeof(ProgressBarPanel) == 0x168, "");
#endif
