// dropdownpanel.cpp: a drop-down list of the interface and its button
// (dropdownpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x47a820 to 0x47cc50: DrawablePanel's file lies in front, LabelPanel's
// follows (its first function, 0x47cc50, reads a member from JSON). In the
// order of their decorated names: the instance of std::function's copy
// constructor (0x47a820), the constructors, the destructors (the drop-down
// list's, its look's), the deleting destructors, the look's assignments,
// the members with a capital initial, the two lambdas' std::function
// implementations, then the members in lower case.
//
// Reconstructed. In the unit but not written here, as the compiler writes
// them: std::function<void()>'s copy constructor (0x47a820) and the
// lambdas' (from 0x47c2e0 to 0x47c360). The deleting destructors (0x47b380,
// 0x47b3e0) are claimed.
// DropDownLook's destructor (0x47b030) and the assignments of ButtonLook
// and DropDownLook (0x47b130, 0x47b1e0), the compiler's too, are claimed
// with KEPT_OUT_OF_LINE_CALLED.

#include "engine/ui/dropdownpanel.h"

#include <stddef.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/textpanel.h"
#include "keptoutofline.h"

// Defined here.

// 0x47a890
DropDownButtonPanel::DropDownButtonPanel(DropDownPanel *dropDown, const ui::Rect &rect, const ButtonLook &style,
                                         ref_ptr<SoundTrigger> sound, int notifyId)
    : ButtonPanel(dropDown, rect, style, std::move(sound), notifyId), m_dropDown(dropDown)
{
}

// 0x47a930
// The list starts closed; its button opens it.
// 0.863: the four parts made by
// std::make_unique, whose return objects the executable tracks with a flag
// word (bits 1 and 2, cleared before each temporary's destructor). Left:
// the frame's slots and the exception states.
DropDownPanel::DropDownPanel(Panel *parent, const ui::Rect &rect, const DropDownLook &style,
                             const ui::Position &buttonSize, int unk_0x250, int unk_0x254, int unk_0x258)
    : Panel(parent, PanelPosition(rect)),
      m_style(),
      m_text(),
      m_button(),
      m_list(),
      m_scrollBar(),
      m_choice(-1),
      m_listHeight(0),
      m_disabled(false),
      m_onSelect(),
      m_onChange(),
      m_notifySame(false),
      m_destroyed(NULL)
{
    m_state = NONE;
    m_openUpwards = false;
    m_buttonSide = 0;
    m_style = style;
    m_textWidth = rect.width - buttonSize.x - 1;
    m_closedHeight = rect.height;
    m_buttonSize = buttonSize;
    this->unk_0x250 = unk_0x250;
    this->unk_0x254 = unk_0x254;
    m_listHeight = 0;
    this->unk_0x258 = unk_0x258;
    m_text = std::make_unique<TextPanel>(this, ui::Rect(0, 0, m_textWidth, m_closedHeight));
    m_button = std::make_unique<DropDownButtonPanel>(
        this, ui::Rect(0, 0, m_buttonSize.x, m_buttonSize.y), ButtonLook(), ref_ptr<SoundTrigger>(), 0);
    m_button->set_on_click([this] { open(); });
    m_list = std::make_unique<ListPanel>(this, ui::Rect(0, 0, 0, 0));
    m_list->set_select_on_move(true);
    m_list->set_visible(0);
    TextPanel *list = m_list.get();
    m_scrollBar = std::make_unique<ScrollBarPanel>(list, ui::Rect(0, 0, 20, 0));
    static_cast<ScrollBarPanel *>(m_scrollBar.get())
        ->setup("", "", "", "", this->unk_0x254, this->unk_0x258, m_list.get(), 0, ScrollBarPanel::VERTICAL);
    m_list->set_scroll_bar(m_scrollBar.get(), true);
    set_state(CLOSED);
    SetStyle(style);
}

// 0x47af10, 0x47b3e0 (deleting)
DropDownPanel::~DropDownPanel()
{
    if (m_destroyed != NULL)
        *m_destroyed = true;
}

// 0x47b030
// DropDownLook's destructor (the compiler's), kept out of line here. Same
// 0.77: the executable expands the scroll bar look's destructor inside it
// (four counted releases), where this build calls it (0x4712b0).
KEPT_OUT_OF_LINE_CALLED(DropDownLook::~DropDownLook);

// 0x47b130
// ButtonLook's assignment (the compiler's), likewise. Same 0.82: the
// compiler copies the array of four pairs with another loop (an index
// counted up to 4, where this build counts down); the compiler's own code.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::operator=);

// 0x47b1e0
// DropDownLook's assignment, likewise.
KEPT_OUT_OF_LINE_CALLED(DropDownLook::operator=);

// 0x47b380 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(DropDownButtonPanel::~DropDownButtonPanel);

// 0x47b410
// The line is in the list already; the reference the list holds keeps it.
TextPanel::Line *DropDownPanel::CreateLine()
{
    return m_list->create_line().pointer;
}

// 0x47b480
// 0.89: the frame (the executable keeps the text's pointer in a local of its
// own); the calls and stores are the same.
void DropDownPanel::AddIconLine(ui::Drawable *icon, const char *text, int value)
{
    TextPanel::Line *line = m_list->create_line().pointer;
    line->m_columns[0].pointer->set_background(icon);
    line->m_columns[1].pointer->set_text(String(text));
    line->m_value = value;
}

// 0x47b5a0
void DropDownPanel::AddDataLine(String text, ref_ptr<RefCounted> data)
{
    TextPanel::Line *line = m_list->create_line().pointer;
    line->m_columns[0].pointer->set_text(text);
    line->set_data(data);
}

// 0x47b690
void DropDownPanel::AddLine(const char *text, int value)
{
    m_list->add_line(text, value, std::vector<TextFontChange>());
}

// 0x47b700
void DropDownPanel::AddLine(int textId, int value)
{
    m_list->add_line(textId, value);
}

// 0x47b710
const char *DropDownPanel::GetListSelectionText(int column)
{
    if (m_list->m_selectedLine == -1)
        return "";
    return m_list->get_line_text(m_list->m_selectedLine, column);
}

// 0x47b740
void DropDownPanel::InsertLine(int index, int textId, int value)
{
    m_list->insert_line(index, textId, value, std::vector<TextFontChange>());
}

// 0x47b7c0
bool DropDownPanel::ChooseValue(int value)
{
    int line = m_list->get_line_index_by_value(value);
    if (line == -1)
        return false;
    SetChoice(line);
    return true;
}

// 0x47b7f0
void DropDownPanel::ChoiceChanged(int previous, int choice)
{
    if (previous == choice && !m_notifySame)
        return;
    if (m_parent != NULL && Notify([this] { m_parent->action(this, 0, 0, 0); }))
        return;
    if (m_choice == -1)
        return;
    ref_ptr<TextPanel::Line> line = m_list->get_selected_line();
    if (Notify(line.pointer->m_action))
        return;
    if (m_onSelect) {
        if (NotifyValue(m_onSelect, line.pointer->m_value))
            return;
    }
    else if (m_onChange) {
        if (NotifyChange(m_onChange, previous, choice))
            return;
    }
}

// 0x47b9c0
int DropDownPanel::GetChoice()
{
    return m_choice;
}

// 0x47b9d0
int DropDownPanel::GetChoiceValue()
{
    if (m_choice == -1)
        return -1;
    return m_list->get_line_value(m_choice);
}

// 0x47b9f0
int DropDownPanel::GetLineIndexByValue(int value)
{
    return m_list->get_line_index_by_value(value);
}

// 0x47ba00
int DropDownPanel::GetLineIndexByText(const char *text)
{
    return m_list->get_line_index_by_text(text, 0);
}

// 0x47ba20
TextPanel::Line *DropDownPanel::GetLine(int index)
{
    return m_list->get_line(index);
}

// 0x47ba30
const char *DropDownPanel::GetLineText(int line, int column)
{
    return m_list->get_line_text(line, column);
}

// 0x47ba40
int DropDownPanel::GetLineValue(int line)
{
    return m_list->get_line_value(line);
}

// 0x47ba50
int DropDownPanel::GetLineCount()
{
    return m_list->m_lines.size();
}

// 0x47ba70
TextPanel::Line *DropDownPanel::GetChosenLine()
{
    if (m_choice == -1)
        return NULL;
    return m_list->get_line(m_choice);
}

// 0x47ba90
// Used by the campaign editor (its list of
// campaigns puts the new campaign's line first).
TextPanel::Line *DropDownPanel::CreateLine(int index)
{
    return m_list->create_line(index).pointer;
}

// 0x47bb00
void DropDownPanel::InsertLine(int index, const char *text, int value)
{
    m_list->insert_line(index, text, value, std::vector<TextFontChange>());
}

// 0x47bb80
void DropDownPanel::MoveListToTop()
{
    if (m_list.get() != NULL) {
        m_list->move_to_top();
        if (m_scrollBar.get() != NULL)
            m_scrollBar->move_to_top();
    }
}

// 0x47bbb0
bool DropDownPanel::NotifyValue(std::function<void(int)> function, int value)
{
    if (function) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        function(value);
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x47bc70
bool DropDownPanel::NotifyChange(std::function<void(int, int)> function, int previous, int choice)
{
    if (function) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        function(previous, choice);
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x47bd30
bool DropDownPanel::Notify(std::function<void()> function)
{
    if (function) {
        bool destroyed = false;
        m_destroyed = &destroyed;
        function();
        if (destroyed)
            return true;
        m_destroyed = NULL;
    }
    return false;
}

// 0x47bde0
void DropDownPanel::ClearChoice()
{
    m_list->remove_all_lines();
    m_choice = -1;
    m_text->remove_all_lines();
}

// 0x47be10
void DropDownPanel::SetColumn(int column, int width)
{
    m_text->set_column(column, width, "");
    m_list->set_column(column, width, "");
}

// 0x47be50
void DropDownPanel::SetThirdTextStyle(const ui::TextStyle &style)
{
    m_style.m_textStyles[2] = style;
    SetStyle(m_style);
}

// 0x47be80
void DropDownPanel::SetDisabled(bool disabled)
{
    if (disabled != m_disabled) {
        m_disabled = disabled;
        m_button->set_visible(!disabled);
        m_text->set_enabled(!disabled);
    }
}

// 0x47bec0
void DropDownPanel::SetColumnCount(int count)
{
    m_text->set_column_count(count);
    m_list->set_column_count(count);
}

// 0x47bef0
// Used by the campaign editor (its save chooses the
// campaign's line).
void DropDownPanel::SetChoice(TextPanel::Line *line)
{
    SetChoice(m_list->get_line_index(line));
}

// 0x47bf20
void DropDownPanel::SetChoiceByValue(int value)
{
    int line = m_list->get_line_index_by_value(value);
    if (line != -1) {
        SetChoice(line);
    }
    else {
        // TODO(decomp): the original takes the list's details, cut to 200
        // characters, and drops them again; what they are for is not in the
        // code that is left.
        String details = m_list->get_details().Left(200);
    }
}

// 0x47bfe0
// An open list keeps its choice.
void DropDownPanel::SetChoice(int line)
{
    if (m_state != OPEN && line < (int)m_list->m_lines.size()) {
        m_choice = line;
        m_list->set_selection(line);
        m_text->set_single_line(m_list->get_selected_line().pointer);
    }
}

// 0x47c090
int DropDownPanel::ChoiceFromListSelection(const std::function<bool(const TextPanel::Line *)> &predicate)
{
    int line = m_list.get()->find_line(predicate);
    SetChoice(line);
    return line;
}

// 0x47c0c0
void DropDownPanel::SetChoiceByText(const char *text, int column)
{
    int line = m_list->get_line_index_by_text(text, column);
    if (line != -1)
        SetChoice(line);
}

// 0x47c0f0
void DropDownPanel::SetListLimit(int limit)
{
    m_list->unk_0x194 = limit;
}

// 0x47c110
void DropDownPanel::SetStyle(const DropDownLook &style)
{
    m_style = style;
    m_text->m_look.SetStateBorder(style.m_textLook.m_enabledBorder.pointer, 0);
    m_text->m_look.SetStateBorder(style.m_textLook.m_disabledBorder.pointer, 1);
    m_text->m_styles = style.m_textStyles;
    m_text->m_look.SetStateBackground(style.m_textLook.m_enabledBackground.pointer, 0);
    m_text->m_look.SetStateBackground(style.m_textLook.m_disabledBackground.pointer, 1);
    m_text->set_alignment(1, 0, 0);
    m_list->m_look.SetBorder(style.m_textLook.m_enabledBorder.pointer);
    m_list->m_styles = style.m_textStyles;
    m_list->m_look.SetBackground(style.m_textLook.m_enabledBackground.pointer);
    m_list->m_background = style.m_chosenLineBackground;
    static_cast<ScrollBarPanel *>(m_scrollBar.get())->SetVisualStyle(style.m_scrollBarLook);
    m_button->SetVisualStyle(style.m_buttonLook);
}

// 0x47c2b0
void DropDownPanel::SetNormalTextStyle(const ui::TextStyle &style)
{
    m_style.m_textStyles[0] = style;
    SetStyle(m_style);
}

// 0x47c370
int DropDownPanel::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from == m_list.get() && (action == 3 || (action == 2 && value2 == 1))) {
        int previous = m_choice;
        if (previous == -1)
            previous = 0;
        m_choice = value1;
        m_text->set_single_line(m_list->get_line(value1));
        set_state(CLOSED);
        ChoiceChanged(previous, m_choice);
        return 1;
    }
    return Panel::action(from, action, value1, value2);
}

// 0x47c400
int DropDownPanel::FindLine(std::function<bool(const TextPanel::Line *)> predicate)
{
    return m_list->find_line_if(predicate);
}

// 0x47c480
int DropDownPanel::get_list_selection()
{
    return m_list->m_selectedLine;
}

// 0x47c490
// The arrows open the list, Escape closes it; a list left open while the
// focus went elsewhere closes on the line selected.
int DropDownPanel::handle_key_down(int key, short count, int alt, int control, int shift)
{
    if (get_focus() && (key == VK_DOWN || key == VK_UP) && m_state == CLOSED) {
        set_state(OPEN);
        return 1;
    }
    if (get_focus() && key == VK_ESCAPE && m_state == OPEN) {
        set_state(CLOSED);
        return 1;
    }
    int handled = Panel::handle_key_down(key, count, alt, control, shift);
    if (m_state == OPEN && !get_focus()) {
        m_text->set_single_line(m_list->get_selected_line().pointer);
        set_state(CLOSED);
    }
    return handled;
}

// 0x47c5c0
// A press outside the open list and its scroll bar closes it on the choice.
int DropDownPanel::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (m_state == OPEN) {
        int inList = m_list->is_inside(x, y, true);
        int inScrollBar = m_scrollBar.get() != NULL ? m_scrollBar->is_inside(x, y, true) : false;
        if (!inList && !inScrollBar) {
            set_state(CLOSED);
            SetChoice(m_choice);
            return 0;
        }
    }
    return Panel::handle_mouse_down(button, x, y, control, shift);
}

// 0x47c650
int DropDownButtonPanel::handle_mouse_move(int x, int y, int control, int shift)
{
    if (is_mouse_captured()) {
        if (m_dropDown->m_list->is_inside(x, y, true)) {
            handle_mouse_up(1, x, y, control, shift);
            return m_dropDown->m_list->handle_mouse_down(1, x, y, control, shift);
        }
        if (m_dropDown->m_scrollBar->is_inside(x, y, true)) {
            handle_mouse_up(1, x, y, control, shift);
            ListPanel *list = m_dropDown->m_list.get();
            return list->handle_mouse_down(1, list->m_rect.x + list->m_rect.width - 1, y, control, shift);
        }
    }
    return Panel::handle_mouse_move(x, y, control, shift);
}

// 0x47c750
int DropDownPanel::handle_mouse_move(int x, int y, int control, int shift)
{
    return Panel::handle_mouse_move(x, y, control, shift);
}

// 0x47c760
int DropDownPanel::handle_mouse_up(unsigned char button, int x, int y, int control, int shift)
{
    release_mouse();
    return Panel::handle_mouse_up(button, x, y, control, shift);
}

// 0x47c790
void DropDownPanel::open()
{
    if (m_state == CLOSED)
        set_state(OPEN);
}

// 0x47c7b0
// Open, the list goes under the text, or over it when more of its lines fit
// there, as tall as its lines (at most m_listHeight), and the drop-down list
// grows to hold it.
void DropDownPanel::set_state(int state)
{
    int previous = m_state;
    if (state == previous)
        return;
    int parentX;
    int parentY;
    if (m_parent != NULL) {
        parentX = m_parent->m_rect.x;
        parentY = m_parent->m_rect.y;
    }
    else {
        parentX = 0;
        parentY = 0;
    }
    m_state = NONE;
    if (state == CLOSED) {
        m_list->set_visible(0);
        m_scrollBar->set_visible(0);
        int buttonX;
        if (m_buttonSide == 1) {
            m_text->set_fixed_position(ui::Rect(m_buttonSize.x, 0, m_textWidth, m_closedHeight));
            buttonX = 0;
        }
        else {
            m_text->set_fixed_position(ui::Rect(0, 0, m_textWidth, m_closedHeight));
            buttonX = m_textWidth;
        }
        m_button->set_fixed_position(ui::Rect(buttonX, 0, m_buttonSize.x, m_closedHeight));
        int x = m_rect.x - parentX;
        int width = m_buttonSize.x + m_textWidth;
        if (m_openUpwards) {
            set_fixed_position(ui::Rect(x, m_rect.height - m_closedHeight - parentY + m_rect.y, width, m_closedHeight));
            m_openUpwards = false;
        }
        else {
            set_fixed_position(ui::Rect(x, m_rect.y - parentY, width, m_closedHeight));
            m_openUpwards = true;
        }
        if (previous == OPEN)
            get_screen()->pop_modal(this);
        set_focus_child(m_text.get());
        if (previous == OPEN) {
            move_to_bottom();
            m_state = state;
            return;
        }
    }
    else if (state == OPEN) {
        m_list->set_visible(1);
        TextPanel *text = m_text.get();
        int below = m_renderArea->m_height - text->m_rect.height - text->m_rect.y;
        int above = text->m_rect.y;
        if (m_listHeight > 0) {
            below = (std::min)(below, m_listHeight);
            above = (std::min)(above, m_listHeight);
        }
        int belowHeight = m_list->get_fitting_height(below);
        int aboveHeight = m_list->get_fitting_height(above);
        m_openUpwards = aboveHeight > belowHeight;
        if (aboveHeight > belowHeight)
            m_list->set_fixed_position(ui::Rect(0, 0, m_rect.width, aboveHeight));
        else
            m_list->set_fixed_position(ui::Rect(0, m_buttonSize.y, m_rect.width, belowHeight));
        int textY = m_openUpwards ? aboveHeight : 0;
        int buttonX;
        if (m_buttonSide == 1) {
            m_text->set_fixed_position(ui::Rect(m_buttonSize.x, textY, m_textWidth, m_closedHeight));
            buttonX = 0;
        }
        else {
            m_text->set_fixed_position(ui::Rect(0, textY, m_textWidth, m_closedHeight));
            buttonX = m_textWidth;
        }
        m_button->set_fixed_position(ui::Rect(buttonX, textY, m_buttonSize.x, m_closedHeight));
        int x = m_rect.x - parentX;
        if (!m_openUpwards)
            set_fixed_position(ui::Rect(x, m_rect.y - parentY, m_rect.width, belowHeight + m_closedHeight));
        else
            set_fixed_position(
                ui::Rect(x, m_rect.y - aboveHeight - parentY, m_rect.width, m_closedHeight + aboveHeight));
        m_list->select_line(1, m_choice, 1);
        move_to_top();
        set_focus_child(m_list.get());
        MoveListToTop();
        get_screen()->push_modal(this);
    }
    m_state = state;
}

// 0x47cba0
// A new rectangle lays the list out again in its state.
void DropDownPanel::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    if (m_state == CLOSED) {
        m_textWidth = rect.width - m_buttonSize.x - 1;
        m_closedHeight = rect.height;
        m_buttonSize.y = rect.height;
        set_state(NONE);
        set_state(CLOSED);
    }
    else if (m_state == OPEN) {
        set_state(CLOSED);
        set_state(OPEN);
    }
}

// 0x47cc20
void DropDownPanel::set_tab_order(Panel *previous, Panel *next)
{
    Panel::set_tab_order(previous, next);
    m_text->set_tab_order(previous, next);
}
