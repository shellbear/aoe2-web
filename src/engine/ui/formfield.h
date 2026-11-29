// formfield.h: the form fields of the interface (ui::FormField,
// ui::FormFieldDropDown and ui::FormFieldButton, by RTTI): a label and the
// control beside it, a drop-down list or a check box; and the layout that
// makes them in rows and columns (no RTTI, so its name is ours).
//
// Original path: not recoverable. The unit's functions run from 0x472940 (a
// line of a drop-down list) and 0x472b90 (a drop-down field) to 0x4754b0
// (the layout's next cell); 0x47be10, the columns of a drop-down list, lies
// apart, among the drop-down panel's functions. engine/ui/formfield.h and
// engine/ui/formfield.cpp are provisional, named after the classes. The
// member and function names are ours; the layouts and the vtable order are
// the executable's (analysis/classes.json: 0x9b13a4, 0x9b13b8, 0x9b13cc).
//
// A form field is a RefCounted with a handle to its label (a TextPanel) and
// a link in the layout owner's list of fields. A drop-down field and a
// button field add a handle to their control (a DropDownPanel, a
// ButtonPanel). The layout is a counted owner and a parent panel, the
// rectangle of the form, the cell it puts the next field in, and the widths
// and heights of the cells: label, gap, row, and the number of columns a
// row has. Its constructor does not write the column count (the callers
// zero the layout first); the executable's does not either.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>
#include <utility>

#include "engine/core/handleobject.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"

namespace ui {

class FormLayout;

// The form field of the interface (vtable 0x9b13a4): a label and, in the
// classes below, the control. 0x1c bytes.
class FormField : public RefCounted {
public:
    // Shows the label, or hides it (its describePacket). 0x472d70.
    virtual void set_visible(bool visible);
    // Enables the control (the classes below override it; the field itself
    // has none). The base's is the folded no-op at 0x43a3d0.
    virtual void set_enabled(bool) {}

    OwnedHandle<TextPanel> m_label;             // +0x8, deleted with the field
    // The link in the owner's list of fields. The list's ToLink is the
    // executable's 0x427930, which returns +0x14.
    IntrusiveListLink<FormField> m_link;        // +0x14
};

// A form field whose control is a drop-down list (vtable 0x9b13b8): a label
// and a DropDownPanel. 0x28 bytes.
class FormFieldDropDown : public FormField {
public:
    // Makes the label and the drop-down list in `parent`, at the two
    // rectangles; the rollover is the list's, when it is not null. The
    // constructor is the compiler's: this is the body the layout calls
    // after making the object. 0x472b90.
    void Init(StyledPanel *parent, const ui::Rect &labelRect, const ui::Rect &controlRect, const char *label,
              const char *rollover);

    void set_visible(bool visible) override;                                // 0x472d90
    void set_enabled(bool enabled) override;                                    // 0x472dd0
    // Disables the drop-down list itself (its own SetDisabled). 0x472df0.
    void set_disabled(bool disabled);

    // Adds a line of an icon of a column and a text of the next, a function
    // the line runs and a value. 0x472940.
    void AddLine(ui::Drawable *icon, const char *text, std::function<void()> chosen, int value);
    // The same without a function. 0x472a80.
    void AddLineValue(ui::Drawable *icon, const char *text, int value);

    OwnedHandle<DropDownPanel> m_control;       // +0x1c, deleted with the field
};

// A form field whose control is a check box (vtable 0x9b13cc): a label and
// a ButtonPanel. 0x28 bytes.
class FormFieldButton : public FormField {
public:
    // Makes the label at `labelRect` and the check box at `controlPosition`
    // (0x18 by 0x18) in `parent`, with the rollover help of the box.
    // 0x472700.
    void Init(StyledPanel *parent, const ui::Rect &labelRect, const ui::Position &controlPosition,
              const char *label, const char *help, int sound);

    void set_visible(bool visible) override;                                // 0x472d90
    void set_enabled(bool enabled) override;                                    // 0x472dd0

    OwnedHandle<ButtonPanel> m_control;         // +0x1c, deleted with the field
};

// A form (ui::Form, by RTTI; vtable 0x9d8a54): what owns a form layout and
// the fields it makes, the counted list of the fields at +0x8. 0x10 bytes.
// Its deleting destructor is the compiler's (0x6fe8d0, among the scenario
// creation dialog's code, the first that makes one).
class Form : public RefCounted {
public:
    CountedIntrusiveList<FormField, &FormField::m_link> m_fields;  // +0x8
};

// The layout of a form (no RTTI; the name is ours): a counted owner, a
// parent panel, the form's rectangle, the cell of the next field and the
// widths and heights of the cells. 0x40 bytes. The callers zero the object
// before its constructor; the constructor leaves the number of columns a
// row at +0x30 as it was.
class FormLayout {
public:
    // At no rectangle of a parent, with an owner, or none. 0x474940.
    FormLayout(StyledPanel *parent, RefCounted *owner);

    // The form's rectangle: the two widths a row's cells are worked out
    // from (its half at +0x28 and its third at +0x38), and the corner the
    // next field starts at. 0x475350.
    void set_rect(const ui::Rect &rect);

    // A drop-down field at the next cell: its label at the left of the
    // cell, the list at the right; the field made is returned (by value:
    // the callers move it into their members). 0x475170.
    ref_ptr<FormFieldDropDown> createDropDown(const char *label, const char *rollover);
    // The same at the next cell, for a field already made. 0x475280.
    void createDropDownField(FormFieldDropDown *field, const char *label, const char *rollover);

    // A check box field at the next cell, with a rollover help; the last two
    // are the label's side (non-zero: the label at the left) and a
    // background of the label's line; the field made is returned by value
    // (the callers move it into their members). 0x474db0.
    ref_ptr<FormFieldButton> createButton(const char *label, const char *help, bool labelOnLeft,
                                          ui::Drawable *background);
    // The same at the next cell, for a field already made. 0x474ec0.
    void createButtonField(FormFieldButton *field, const char *label, const char *help, bool labelOnLeft,
                           ui::Drawable *background);

    // A heading at the next cell: a text panel of the form's width at its
    // corner, 0x32 high, in the font 1 and the parent's third text style;
    // the cell moves down by 0x32, then to the next. 0x475020.
    std::unique_ptr<TextPanel> createHeading(const char *text);
    // Two buttons of the size 0xaaceb4 by 0xaaceb8 at the bottom right of
    // the form, side by side: the first's text, the second's. 0x474d20.
    void createButtons(std::unique_ptr<ButtonPanel> *first, const char *firstText,
                       std::unique_ptr<ButtonPanel> *second, const char *secondText);

    // The next cell: the next column, or the first column of the next row.
    // 0x4754b0.
    void next();

    ref_ptr<RefCounted> m_owner;    // +0x0, a Form (the list at +0x8)
    StyledPanel *m_parent;          // +0x4
    ui::Rect m_rect;                // +0x8
    int m_x;                        // +0x18, the next field's left
    int m_y;                        // +0x1c, the next field's top
    int m_row;                      // +0x20
    int m_column;                   // +0x24
    int m_columnWidth;              // +0x28, the rectangle's half
    int m_rowHeight;                // +0x2c, 0x18 at first
    int m_columnsPerRow;            // +0x30 (the callers zero it)
    int m_gap;                      // +0x34, between a label and its control
    int m_labelWidth;               // +0x38, the rectangle's third
    int m_rowGap;                   // +0x3c
};

// The columns of a line of a text: 0x475390 sets a column's background and
// 0x475420 its text. textpanel.h has no such methods on its line yet.
class FormLine : public TextPanel::Line {
public:
    void set_column_background(int column, ui::Drawable *background);   // 0x475390
    void set_column_text(int column, const char *text);                 // 0x475420
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FormField, m_label) == 0x8, "");
static_assert(offsetof(FormField, m_link) == 0x14, "");
static_assert(sizeof(FormField) == 0x1c, "");
static_assert(offsetof(FormFieldDropDown, m_control) == 0x1c, "");
static_assert(sizeof(FormFieldDropDown) == 0x28, "");
static_assert(offsetof(FormFieldButton, m_control) == 0x1c, "");
static_assert(sizeof(FormFieldButton) == 0x28, "");
static_assert(offsetof(Form, m_fields) == 0x8, "");
static_assert(sizeof(Form) == 0x10, "");
static_assert(offsetof(FormLayout, m_owner) == 0x0, "");
static_assert(offsetof(FormLayout, m_parent) == 0x4, "");
static_assert(offsetof(FormLayout, m_rect) == 0x8, "");
static_assert(offsetof(FormLayout, m_x) == 0x18, "");
static_assert(offsetof(FormLayout, m_columnsPerRow) == 0x30, "");
static_assert(offsetof(FormLayout, m_rowGap) == 0x3c, "");
static_assert(sizeof(FormLayout) == 0x40, "");
#endif

} // namespace ui
