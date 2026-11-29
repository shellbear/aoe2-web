// messagedialog.cpp: a message box of the interface (messagedialog.h).
//
// Original path: not known (provisional, after the class). The file runs
// from 0x817560 to 0x817e00: in front of it lie functions of the world's
// lines of sight (0x8170a0, 0x817380), and RGE_Dialog_List's constructor
// (0x817e00) starts the next file. In the order of their decorated names:
// std::function's default constructor kept out of line for the arrays of
// functions (0x817560), the constructor, the destructor of an array of
// functions kept out of line (0x8176b0), the deleting destructor (0x817700),
// action and setup.
//
// Not written here, as the compiler writes them: 0x817560 (0x8176b0 and
// 0x817700 are claimed at the end).

#include "engine/ui/messagedialog.h"

#include <stddef.h>
#include <string.h>

#include <functional>
#include <vector>

#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "pauserequest.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The size of the interface's buttons (0xaace7c, 150, and 0xaace80, 30; the
// data of an engine/ui file of the interface's sizes).
extern int g_buttonWidth;
extern int g_buttonHeight;

// 0x8175b0
// Same 0.86: the executable stores the size it passes after the pushes of
// the other arguments, and zeroes the buttons with an SSE register.
MessageDialog::MessageDialog(const char *name, Panel *parent)
    : DialogPanel(name, parent, ui::Position(512, 150)), m_kind(0), m_text(NULL), m_deleteOnClose(false),
      m_pause(1, 0)
{
    memset(m_buttons, 0, sizeof(m_buttons));
}

// 0x8177c0
// TODO(decomp): after a button the executable returns no value (eax is what
// the last call left, as though the source fell off the function's end);
// here it returns 1, handled: falling off the end would be undefined
// behaviour in the browser build.
int MessageDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (m_parent != NULL && action == 1) {
        for (int i = 0; i < 3; i++) {
            if (from == m_buttons[i]) {
                std::function<void()> closed = m_closed[i];
                bool deleteOnClose = m_deleteOnClose;
                if (!closed) {
                    m_parent->action(this, i, 0, 0);
                    if (deleteOnClose)
                        delete this;
                }
                else {
                    delete this;
                    closed();
                }
                return 1;
            }
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x8178f0
// The text fills the dialog but for a row of buttons at the bottom, at least
// three lines high; the dialog takes the height the text needs, centred.
// The buttons are spaced evenly across, the first has the focus, and the
// last of two or three answers to Escape. Same 0.80: the executable
// expands the release of the vector of colours and shares the four stores
// of the Escape key between the cases; and the frame's slots. The
// height is passed to Max as a temporary (lever cc).
// FontSet's fill is std::array::fill in
// textpanel.h (the executable's count-down loop, which lifts the
// in-game dialogs' constructors); here the compiler then expands
// FontSet(int) where the executable calls its out-of-line copy
// (0x472500): the inliner's choice, not the source.
int MessageDialog::setup(const char *infoName, int infoId, unsigned char kind, const char *text, int unk5, bool unk6)
{
    memset(m_buttons, 0, sizeof(m_buttons));
    DialogPanel::setup(infoName, infoId);
    set_scaling(false);
    m_kind = kind;
    int buttonHeight = g_buttonHeight;
    int buttonWidth = g_buttonWidth;
    ui::Rect area(5, 5, m_rect.width - 10, m_rect.height - buttonHeight - 6);
    m_text = create_text((const char *)NULL, area, FontSetOf(11));
    m_text->set_alignment(0, 0, 0);
    {
        std::vector<TextFontChange> colors;
        m_text->wrap_text(text, &colors, 0);
    }
    int fittingHeight = m_text->get_fitting_height(600);
    int threeLines = m_text->line_height() * 3;
    area.height = Max<int>(threeLines, +fittingHeight);
    m_text->set_fixed_position(area);
    set_positioning(PanelPosition(PanelPosition::Centred(),
                                  ui::Position(m_rect.width, buttonHeight + 15 + area.height)));

    int count;
    switch (m_kind) {
    case 0:
        count = 1;
        break;
    case 1:
    case 2:
    case 3:
        count = 2;
        break;
    case 4:
        count = 3;
        break;
    case 5:
        count = 0;
        break;
    default:
        return 0;
    }
    int gap = m_rect.width - count * buttonWidth;
    gap = gap > 0 ? gap / (count + 1) : 0;
    int y = m_rect.height - buttonHeight - 7;
    int x = gap;
    for (int i = 0; i < count; i++) {
        m_buttons[i] = create_button(this, "", "", x, y, buttonWidth, buttonHeight, 0, 0, 0);
        x += gap + buttonWidth;
    }

    switch (m_kind) {
    case 0:
        m_buttons[0]->set_text(0, 4001);
        break;
    case 1:
        m_buttons[0]->set_text(0, 4001);
        m_buttons[1]->set_text(0, 4002);
        m_buttons[1]->m_hotKey = VK_ESCAPE;
        m_buttons[1]->m_hotKeyShift = 0;
        m_buttons[1]->m_hotKeyControl = 0;
        m_buttons[1]->m_hotKeyAlt = 0;
        break;
    case 2:
        m_buttons[0]->set_text(0, 4003);
        m_buttons[1]->set_text(0, 4004);
        m_buttons[1]->m_hotKey = VK_ESCAPE;
        m_buttons[1]->m_hotKeyShift = 0;
        m_buttons[1]->m_hotKeyControl = 0;
        m_buttons[1]->m_hotKeyAlt = 0;
        break;
    case 3:
        m_buttons[0]->set_text(0, 4005);
        m_buttons[1]->set_text(0, 4007);
        m_buttons[1]->m_hotKey = VK_ESCAPE;
        m_buttons[1]->m_hotKeyShift = 0;
        m_buttons[1]->m_hotKeyControl = 0;
        m_buttons[1]->m_hotKeyAlt = 0;
        break;
    case 4:
        m_buttons[0]->set_text(0, 4003);
        m_buttons[1]->set_text(0, 4004);
        m_buttons[2]->set_text(0, 4002);
        m_buttons[2]->m_hotKey = VK_ESCAPE;
        m_buttons[2]->m_hotKeyShift = 0;
        m_buttons[2]->m_hotKeyControl = 0;
        m_buttons[2]->m_hotKeyAlt = 0;
        break;
    }
    if (count != 0) {
        set_tab_order(reinterpret_cast<Panel **>(m_buttons), count);
        set_focus_child(m_buttons[0]);
    }
    return 1;
}

// 0x8176b0
// The arrays of functions' destructor, kept out of line for the deleting
// destructor's unwinding.
KEPT_OUT_OF_LINE_CALLED(std::array<std::function<void()>, 3>::~array);

// 0x817700 (deleting)
KEPT_OUT_OF_LINE_CALLED(MessageDialog::~MessageDialog);
