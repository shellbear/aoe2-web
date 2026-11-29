// formfield.cpp: the form fields of the interface and the layout that makes
// them (formfield.h).
//
// Original path: not recoverable (provisional, after the classes). The unit
// runs from 0x472940 to 0x4754b0 (the drop-down list's column setter the
// fields call, 0x47be10, is DropDownPanel's). The functions are in address
// order.
//
// The compiler's destructors are claimed in address order: FormField's
// non-deleting and deleting ones (0x474b10, 0x474ba0) and the derived
// classes' deleting destructor the linker folded into one (0x474c40).
// Not reconstructed (their classes are not declared here yet):
//   0x473da0 to 0x4748a0  a second form layout, of rows and columns of
//                         panels, run by the screens' setup code (its
//                         constructor is 0x474150 and its methods 0x473da0,
//                         0x474040, 0x474150, 0x4742a0; the rest are the
//                         instantiations of std::vector for its rows)

#include "engine/ui/formfield.h"

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"

#include <stddef.h>

#include <functional>
#include <new>

#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/panel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"

// The handle's assignment, as the executable writes it (0x474b10's file):
// the object compared directly, without the cast the reconstructed
// Handle::reset makes. A handle that points at the new object is left as it
// is.
template <class T>
inline void assign_handle(OwnedHandle<T> &handle, T *object)
{
    if (handle.m_object != static_cast<HandleObject *>(object)) {
        if (handle.m_object != NULL)
            handle.m_object->m_handles.Remove(&handle);
        handle.m_object = object;
        if (object != NULL)
            object->m_handles.Append(&handle);
    }
}

// Defined here.

// FontSet's fill as the executable expands it (std::array::fill's loop),
// which this unit's compile keeps out of line.
static __forceinline void fillFonts(std::array<ref_ptr<const ui::Font>, 4> &fonts, const ref_ptr<const ui::Font> &font)
{
    ref_ptr<const ui::Font> *slot = fonts.data();
    for (size_t count = 4; 0 < count; --count, ++slot)
        *slot = font;
}

// 0x472500
// FontSetOf's constructor (engine/ui/textpanel.h): the default's fonts as
// the base, then the index's. 0.986 as a derived class's
// constructor (the base's completion is the executable's state 3); left:
// the executable keeps the index in one more frame slot.
FontSetOf::FontSetOf(int index) : FontSet()
{
    fillFonts(m_fonts, g_fontManager->GetFont(index));
}

// 0x472640
// FontSetOf's destructor, the compiler's, kept out of line for unwinding.
// 0.964: the executable's stores `this` and state -1 once more (a third
// level; this build's derived destructor folds into FontSet's two; a
// declared ~FontSetOf() {} or ~FontSet() {} changes nothing; two tries).
KEPT_OUT_OF_LINE_CALLED(FontSetOf::~FontSetOf);

// 0x472700
// The label at `labelRect`, and a check box at `controlPosition` (0x18 by
// 0x18, of a sound, telling its parent 0), in the parent's font 11; the
// box's rollover help when there is one.
// 0.91 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void ui::FormFieldButton::Init(StyledPanel *parent, const ui::Rect &labelRect,
                               const ui::Position &controlPosition, const char *label, const char *help, int sound)
{
    FontSetOf fonts(11);
    assign_handle(m_label, parent->create_text(parent, label, labelRect.x, labelRect.y, labelRect.width,
                                               labelRect.height, fonts, false, true, false, -1, false));
    m_label.get()->set_alignment(2, 0, 0);
    assign_handle(m_control,
                  parent->create_check_box(parent, controlPosition.x, controlPosition.y, 0x18, 0x18, sound, 0));
    m_control.get()->SetFont(g_fontManager->GetFont(11));
    if (help != NULL) {
        // The executable's PanelHelp constructor copied its String (the
        // project's moves it), so the copy assignment is written out here.
        m_control.get()->m_rolloverHelp.text = static_cast<const String &>(String(help));
        m_control.get()->m_rolloverHelp.id = -1;
    }
}

// 0x4728f0
// The handles' list's Append (engine/core/intrusivelist.h), first used by a
// panel's file.
template
void IntrusiveList<HandleBase, &HandleBase::m_link>::Append(HandleBase *element);

// 0x472940
// The list's columns first (the icon's, 24 wide), then a line of it: the
// icon in the first column's background, the text in the second's, the
// function and the value on the line.
void ui::FormFieldDropDown::AddLine(Drawable *icon, const char *text, std::function<void()> chosen, int value)
{
    DropDownPanel *dropDown = m_control.get();
    dropDown->SetColumn(0, 0x18);
    TextPanel::Line *line = dropDown->CreateLine();
    ref_ptr<Drawable> lineIcon(icon);
    line->m_columns[0].pointer->m_background = lineIcon;
    line->m_columns[1].pointer->set_text(text);
    line->m_action = chosen;
    line->m_value = value;
}

// 0x472a80
// The same without a function.
void ui::FormFieldDropDown::AddLineValue(Drawable *icon, const char *text, int value)
{
    DropDownPanel *dropDown = m_control.get();
    dropDown->SetColumn(0, 0x18);
    TextPanel::Line *line = dropDown->CreateLine();
    ref_ptr<Drawable> lineIcon(icon);
    line->m_columns[0].pointer->m_background = lineIcon;
    line->m_columns[1].pointer->set_text(text);
    line->m_value = value;
}

// 0x472b90
// The label at `labelRect`, and a drop-down list at `controlRect` in the
// parent's font 11, shown; the list's rollover when there is one.
// 0.926 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void ui::FormFieldDropDown::Init(StyledPanel *parent, const ui::Rect &labelRect, const ui::Rect &controlRect,
                                 const char *label, const char *rollover)
{
    FontSetOf fonts(11);
    assign_handle(m_label, parent->create_text(parent, label, labelRect.x, labelRect.y, labelRect.width,
                                               labelRect.height, fonts, false, false, false, -1, false));
    m_label.get()->set_alignment(2, 0, 0);
    assign_handle(m_control, parent->create_drop_down(parent, controlRect.x, controlRect.y, controlRect.width,
                                                      controlRect.height, 11, NULL));
    m_control.get()->set_visible(1);
    if (rollover != NULL) {
        // As the help above: PanelHelp copied its text in the executable.
        m_control.get()->m_rolloverHelp.text = static_cast<const String &>(String(rollover));
        m_control.get()->m_rolloverHelp.id = -1;
    }
}

// 0x472d70
void ui::FormField::set_visible(bool visible)
{
    m_label.get()->set_visible(visible);
}

// 0x472d90
void ui::FormFieldDropDown::set_visible(bool visible)
{
    m_label.get()->set_visible(visible);
    m_control.get()->set_visible(visible);
}

// 0x472dd0
void ui::FormFieldDropDown::set_enabled(bool enabled)
{
    m_control.get()->set_enabled(enabled);
}

// The button field's, the same code (the linker folded them at 0x472d90 and
// 0x472dd0).
void ui::FormFieldButton::set_visible(bool visible)
{
    m_label.get()->set_visible(visible);
    m_control.get()->set_visible(visible);
}

void ui::FormFieldButton::set_enabled(bool enabled)
{
    m_control.get()->set_enabled(enabled);
}

// 0x472df0
void ui::FormFieldDropDown::set_disabled(bool disabled)
{
    m_control.get()->SetDisabled(disabled);
}

// 0x474940
ui::FormLayout::FormLayout(StyledPanel *parent, RefCounted *owner)
    : m_owner(owner), m_parent(parent), m_rect(0, 0, 100, 100), m_x(0), m_y(0), m_row(0), m_column(0),
      m_columnWidth(0x8c), m_rowHeight(0x18), m_gap(3), m_labelWidth(100), m_rowGap(3)
{
}

// 0x474a00
// An owning handle's destructor (engine/core/handleobject.h), the copy kept
// for arrays of them.
template
OwnedHandle<Panel>::~OwnedHandle();

// 0x474b10, 0x474ba0 (deleting)
// FormField's destructor and deleting destructor, the compiler's: they
// release the label's handle.
KEPT_OUT_OF_LINE_CALLED(ui::FormField::~FormField);

// 0x474c40 (deleting)
// The deleting destructor of the drop-down field, the compiler's; the
// linker folded the button field's into it.
KEPT_OUT_OF_LINE_CALLED(ui::FormFieldDropDown::~FormFieldDropDown);

// 0x474d20
// The two buttons at the bottom right of the form, each in the parent's
// font 0, without a sound or a notice: the first left of the second, a gap
// between them. TODO(decomp): their top is the form's height less a
// button's, not added to the form's top, as the executable has it.
void ui::FormLayout::createButtons(std::unique_ptr<ButtonPanel> *first, const char *firstText,
                                   std::unique_ptr<ButtonPanel> *second, const char *secondText)
{
    int y = m_rect.height - DAT_00aaceb8;
    first->reset(m_parent->create_button(m_parent, firstText, NULL,
                                         m_rect.x + m_rect.width - DAT_00aaceb4 * 2 - m_gap, y, DAT_00aaceb4,
                                         DAT_00aaceb8, 0, 0, 0));
    second->reset(m_parent->create_button(m_parent, secondText, NULL, m_rect.x + m_rect.width - DAT_00aaceb4, y,
                                          DAT_00aaceb4, DAT_00aaceb8, 0, 0, 0));
}

// 0x474db0
ref_ptr<ui::FormFieldButton> ui::FormLayout::createButton(const char *label, const char *help, bool labelOnLeft,
                                                          Drawable *background)
{
    FormFieldButton *field = new FormFieldButton;
    createButtonField(field, label, help, labelOnLeft, background);
    return ref_ptr<FormFieldButton>(field);
}

// 0x474ec0
// The check box field at the next cell. Its label is at the left when
// `labelOnLeft` is set, or after the box; a background goes under the label's
// line, with the text in a column of its own.
// 0.790 (0.803 without) with FormFieldButton::Init (0x472700) under
// __declspec(safebuffers), which lifts that one 0.778 to 0.91: this one's
// frame and registers move with it (measured both ways); kept for the net
// gain.
void ui::FormLayout::createButtonField(FormFieldButton *field, const char *label, const char *help, bool labelOnLeft,
                                       Drawable *background)
{
    ui::Rect labelRect(m_x, m_y, m_labelWidth, m_rowHeight);
    if (labelOnLeft == 0) {
        int x = m_x + m_labelWidth + m_rowHeight + m_gap;
        labelRect.x = x;
        labelRect.width = m_rect.width - x;
    }
    ui::Position controlPosition(m_x + m_labelWidth + m_gap, m_y);
    field->Init(m_parent, labelRect, controlPosition, label, help, 0x1c);
    field->m_label.get()->set_column_alignment(labelOnLeft + 1, 0);
    if (background != NULL) {
        TextPanel::Line *line = field->m_label.get()->get_line(0);
        if (labelOnLeft != 0) {
            field->m_label.get()->set_column(1, 0x18, "");
            field->m_label.get()->set_column(0, labelRect.width - 0x18, "");
            static_cast<FormLine *>(line)->set_column_background(1, background);
        }
        else {
            field->m_label.get()->set_column(0, 0x18, "");
            static_cast<FormLine *>(line)->set_column_background(0, background);
            static_cast<FormLine *>(line)->set_column_text(0, NULL);
            static_cast<FormLine *>(line)->set_column_text(1, label);
        }
    }
    if (m_owner.pointer != NULL)
        reinterpret_cast<Form *>(m_owner.pointer)->m_fields.Append(field);
    next();
}

// 0x475020
// TODO(decomp): the heading's rectangle is the form's corner and width
// (m_rect.x, y and width), not the next cell's, as the executable has it.
std::unique_ptr<TextPanel> ui::FormLayout::createHeading(const char *text)
{
    TextPanel *heading = new TextPanel(m_parent, ui::Rect(m_rect.x, m_rect.y, m_rect.width, 0x32));
    heading->set_text(text, std::vector<TextFontChange>());
    heading->set_alignment(0, 0, 0);
    heading->set_font(g_fontManager->GetFont(1));
    heading->m_styles[0] = m_parent->m_inverseLabelStyle;
    m_y += 0x32;
    next();
    return std::unique_ptr<TextPanel>(heading);
}

// 0x475170
ref_ptr<ui::FormFieldDropDown> ui::FormLayout::createDropDown(const char *label, const char *rollover)
{
    FormFieldDropDown *field = new FormFieldDropDown;
    createDropDownField(field, label, rollover);
    return ref_ptr<FormFieldDropDown>(field);
}

// 0x475280
// The drop-down field at the next cell: its label in the cell's third at
// the left, the list in the rest of the cell.
void ui::FormLayout::createDropDownField(FormFieldDropDown *field, const char *label, const char *rollover)
{
    ui::Rect labelRect(m_x, m_y, m_labelWidth, m_rowHeight);
    ui::Rect controlRect(m_x + m_gap + m_labelWidth, m_y, m_rect.width - m_labelWidth, m_rowHeight);
    field->Init(m_parent, labelRect, controlRect, label, rollover);
    if (m_owner.pointer != NULL)
        reinterpret_cast<Form *>(m_owner.pointer)->m_fields.Append(field);
    next();
}

// 0x475300
template
void CountedIntrusiveList<ui::FormField, &ui::FormField::m_link>::Append(ui::FormField *element);

// 0x475350
void ui::FormLayout::set_rect(const ui::Rect &rect)
{
    m_rect = rect;
    m_x = m_rect.x;
    m_y = m_rect.y;
    m_labelWidth = rect.width / 3;
    m_columnWidth = rect.width / 2;
}

// 0x475390
void ui::FormLine::set_column_background(int column, ui::Drawable *background)
{
    ref_ptr<ui::Drawable> ref(background);
    m_columns[column].pointer->m_background = ref;
}

// 0x475420
void ui::FormLine::set_column_text(int column, const char *text)
{
    m_columns[column].pointer->set_text(text);
}

// 0x4754b0
void ui::FormLayout::next()
{
    ++m_column;
    if (m_column >= m_columnsPerRow) {
        ++m_row;
        m_x = m_rect.x;
        m_y += m_rowGap + m_rowHeight;
        m_column = 0;
    }
    else {
        m_x += m_columnWidth;
    }
}
