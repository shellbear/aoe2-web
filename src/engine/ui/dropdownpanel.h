// dropdownpanel.h: a drop-down list of the interface (DropDownPanel, by RTTI):
// a text panel that shows the chosen line, a button that opens the list, and
// the list (a ListPanel) with its scroll bar, which open over the screen as
// its modal panels; and the button (DropDownButtonPanel, by RTTI), a
// ButtonPanel that knows its drop-down list.
//
// Original path: not known; engine/ui/dropdownpanel.h is provisional, after
// the class. The functions of both classes lie in engine/ui/dropdownpanel.cpp
// (0x47a820 to 0x47cc50), between DrawablePanel's file and LabelPanel's. The
// names are ours. Partly reconstructed: dropdownpanel.cpp says what is
// written.

#pragma once

#include <stddef.h>

#include <array>
#include <functional>
#include <memory>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawable.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"

class DropDownPanel;

// Defined here.

class DropDownButtonPanel : public ButtonPanel {
public:
    // The button of a drop-down list, at a rectangle of it. The destructor
    // is the compiler's.
    DropDownButtonPanel(DropDownPanel *dropDown, const ui::Rect &rect, const ButtonLook &style,
                        ref_ptr<SoundTrigger> sound, int notifyId);                    // 0x47a890

    // While it holds the mouse, the list or its scroll bar under the mouse
    // takes the move as its own press.
    int handle_mouse_move(int x, int y, int control, int shift) override;               // slot 28, 0x47c650

    DropDownPanel *m_dropDown;                      // +0x600
    int unk_0x604;                                  // +0x604
};

class DropDownPanel : public Panel {
public:
    // How the list is (m_state): closed, or open over the screen.
    enum State {
        NONE = 0,
        CLOSED = 1,
        OPEN = 2,
    };

    // A drop-down list at a rectangle of its parent, of a look, with a
    // button of a size; the last three are the most lines its list shows,
    // and two values for its scroll bar.
    DropDownPanel(Panel *parent, const ui::Rect &rect, const DropDownLook &style, const ui::Position &buttonSize,
                  int unk_0x250, int unk_0x254, int unk_0x258);                         // 0x47a930
    // Tells a function the drop-down list runs that it is gone.
    ~DropDownPanel() override;                                                          // 0x47af10 (0x47b3e0 deleting)

    void set_rect(const ui::Rect &rect) override;                                       // slot 1, 0x47cba0
    void set_tab_order(Panel *previous, Panel *next) override;                          // slot 5, 0x47cc20
    int handle_key_down(int key, short count, int alt, int control, int shift) override; // slot 21, 0x47c490
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x47c5c0
    int handle_mouse_move(int x, int y, int control, int shift) override;               // slot 28, 0x47c750
    int handle_mouse_up(unsigned char button, int x, int y, int control, int shift) override; // slot 29, 0x47c760
    // A line chosen in the list closes it and becomes the choice.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x47c370

    // Makes a line of the list, puts it at the end of its lines and gives it
    // back, for a caller that fills it in itself (0x47b410).
    TextPanel::Line *CreateLine();
    // The same at an index of the list (0x47ba90).
    TextPanel::Line *CreateLine(int index);
    // Adds a line of a text and a value.
    void AddLine(const char *text, int value);                                          // 0x47b690
    // The same of a text's number of the string tables.
    void AddLine(int textId, int value);                                                // 0x47b700
    // Adds a line of an icon (in the first column), a text (in the second)
    // and a value.
    void AddIconLine(ui::Drawable *icon, const char *text, int value);                  // 0x47b480
    // Adds a line of a text and the data it stands for (the line's m_data).
    void AddDataLine(String text, ref_ptr<RefCounted> data);                            // 0x47b5a0
    // The choice changed from a line to another: the parent hears of it
    // (action 0), then the line's own function runs, then m_onSelect with
    // the line's value or m_onChange with both lines.
    void ChoiceChanged(int previous, int choice);                                       // 0x47b7f0
    // The chosen line, -1 for none.
    int GetChoice();                                                                    // 0x47b9c0
    // The value of the chosen line, -1 for none (0x47b9d0).
    int GetChoiceValue();
    // A line of the list.
    TextPanel::Line *GetLine(int index);                                                // 0x47ba20
    int GetLineCount();                                                                 // 0x47ba50
    // A line's text in a column, and its value: the list's.
    const char *GetLineText(int line, int column);                                      // 0x47ba30
    // The text of a column of the line the list has selected, "" for none.
    const char *GetListSelectionText(int column);                                       // 0x47b710
    // The index of the first line whose first column has a text, -1 for
    // none.
    int GetLineIndexByText(const char *text);                                           // 0x47ba00
    int GetLineValue(int line);                                                         // 0x47ba40
    // The line whose value is `value`, -1 for none (0x47b9f0: the list's
    // search, engine/ui/textpanel.h's get_line_index_by_value).
    int GetLineIndexByValue(int value);
    // The chosen line, null for none.
    TextPanel::Line *GetChosenLine();                                                   // 0x47ba70
    // The first line of the list a predicate takes, -1 for none (the list's
    // find_line_if).
    int FindLine(std::function<bool(const TextPanel::Line *)> predicate);     // 0x47c400
    // The data of a line of the list, and of the chosen line (null for
    // none): the list's own. Function templates; the game setup screen's
    // instances for RefCounted are 0x6471a0 and 0x647200.
    template <class T>
    ref_ptr<T> GetLineData(int index);
    template <class T>
    ref_ptr<T> GetChosenLineData();
    // Puts a line in at an index.
    void InsertLine(int index, const char *text, int value);                            // 0x47bb00
    // The same of a text's number of the string tables.
    void InsertLine(int index, int textId, int value);                                  // 0x47b740
    // Brings the list and its scroll bar over their brothers.
    void MoveListToTop();                                                               // 0x47bb80
    // Run a function the drop-down list may not survive (with a value, with
    // two); true when the drop-down list is gone.
    bool NotifyValue(std::function<void(int)> function, int value);                    // 0x47bbb0
    bool NotifyChange(std::function<void(int, int)> function, int previous, int choice); // 0x47bc70
    bool Notify(std::function<void()> function);                                        // 0x47bd30
    // Whether the drop-down list takes no input: its button hides, its text
    // is disabled.
    void SetDisabled(bool disabled);                                                    // 0x47be80
    // Takes every line out of the list and of the text and forgets the
    // choice (0x47bde0).
    void ClearChoice();
    // The number of columns of the text and of the list.
    void SetColumnCount(int count);                                                     // 0x47bec0
    // Sets a column of the text and of the list: its width, untitled
    // (0x47be10).
    void SetColumn(int column, int width);
    // Chooses the line whose value is `value`; a value no line has leaves the
    // choice as it is (0x47bf20).
    void SetChoiceByValue(int value);
    // The same, true when a line has the value.
    bool ChooseValue(int value);                                                        // 0x47b7c0
    // Chooses the first line whose column has a text; none leaves the choice
    // as it is.
    void SetChoiceByText(const char *text, int column);                                 // 0x47c0c0
    // Chooses a line: the list selects it, the text shows it.
    void SetChoice(int line);                                                           // 0x47bfe0
    // The same by the line (0x47bef0).
    void SetChoice(TextPanel::Line *line);
    // Chooses the first line a predicate takes and returns its index, -1 for
    // none (0x47c090).
    int ChoiceFromListSelection(const std::function<bool(const TextPanel::Line *)> &predicate);
    // The most lines the list shows (the list's unk_0x194).
    void SetListLimit(int limit);                                                       // 0x47c0f0
    // Gives the text, the button, the list and the scroll bar the look.
    void SetStyle(const DropDownLook &style);                                            // 0x47c110
    // One of the look's three text styles (the normal one, the third), then
    // the look given again.
    void SetNormalTextStyle(const ui::TextStyle &style);                                // 0x47c2b0
    void SetThirdTextStyle(const ui::TextStyle &style);                                 // 0x47be50
    // The line the list has selected, -1 for none.
    int get_list_selection();                                                           // 0x47c480
    // Opens the list, when it is closed (the button's function).
    void open();                                                                        // 0x47c790
    // Lays the drop-down list out closed (its height, the list hidden) or
    // open (the list under it, or over it when there is no room below,
    // as the screen's modal panel).
    void set_state(int state);                                                          // 0x47c7b0

    DropDownLook m_style;                            // +0x130
    std::unique_ptr<TextPanel> m_text;              // +0x224, the chosen line's text
    std::unique_ptr<DropDownButtonPanel> m_button;  // +0x228
    std::unique_ptr<ListPanel> m_list;              // +0x22c
    std::unique_ptr<Panel> m_scrollBar;             // +0x230, a ScrollBarPanel
    int m_state;                                    // +0x234, a State
    int m_choice;                                   // +0x238, the chosen line, -1 for none
    int m_textWidth;                                // +0x23c, the rectangle's width less the button's and 1
    int m_closedHeight;                             // +0x240
    ui::Position m_buttonSize;                      // +0x244
    int m_listHeight;                               // +0x24c, 0 for as many lines as fit
    int unk_0x250;                                  // +0x250
    int unk_0x254;                                  // +0x254
    int unk_0x258;                                  // +0x258
    // +0x25c: set when the list opens over the text; when it closes, it is
    // flipped (closing a list that opened upwards moves the drop-down list
    // back down by the list's height).
    bool m_openUpwards;
    int m_buttonSide;                               // +0x260, 1: the button on the left
    bool m_disabled;                                // +0x264
    std::function<void(int)> m_onSelect;            // +0x268, with the line's value
    std::function<void(int, int)> m_onChange;       // +0x290, with the old and the new line
    bool m_notifySame;                              // +0x2b8, a choice of the same line is told too
    // +0x2bc: while a function the drop-down list runs runs, the flag the
    // destructor sets.
    bool *m_destroyed;
};

template <class T>
ref_ptr<T> DropDownPanel::GetLineData(int index)
{
    ref_ptr<T> data = m_list->get_line_data<T>(index);
    return data;
}

template <class T>
ref_ptr<T> DropDownPanel::GetChosenLineData()
{
    ref_ptr<T> data = m_list->get_selected_line_data<T>();
    return data;
}

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DropDownButtonPanel, m_dropDown) == 0x600, "");
static_assert(sizeof(DropDownButtonPanel) == 0x608, "");
static_assert(offsetof(DropDownPanel, m_style) == 0x130, "");
static_assert(offsetof(DropDownPanel, m_text) == 0x224, "");
static_assert(offsetof(DropDownPanel, m_state) == 0x234, "");
static_assert(offsetof(DropDownPanel, m_buttonSize) == 0x244, "");
static_assert(offsetof(DropDownPanel, unk_0x258) == 0x258, "");
static_assert(offsetof(DropDownPanel, m_disabled) == 0x264, "");
static_assert(offsetof(DropDownPanel, m_onSelect) == 0x268, "");
static_assert(offsetof(DropDownPanel, m_onChange) == 0x290, "");
static_assert(offsetof(DropDownPanel, m_destroyed) == 0x2bc, "");
static_assert(sizeof(DropDownPanel) == 0x2c0, "");
#endif
