// listdialog.h: a dialog of a list to choose from (TListDialog, by RTTI): a
// title, a list of texts with its scroll bar, and OK and Cancel. OK (or a
// double click in the list) keeps the chosen line and tells the parent 1;
// Cancel tells it 2. The scenario editor's list of objects is one
// (RGE_Dialog_List, rgedialoglist.h).
//
// Original path: not known; game/ui/listdialog.cpp is provisional, after the
// class. The member names are ours.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/ui/dialogpanel.h"

class ButtonPanel;
class ListPanel;
class Panel;
class ScrollBarPanel;
class TextPanel;

// 0x264 bytes.
class TListDialog : public DialogPanel {
public:
    TListDialog(const char *name, Panel *parent, const ui::Position &size);     // 0x6adb60
    ~TListDialog() override;                                                    // 0x6adc10 (0x6adcb0 deleting)

    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6adce0

    // The line chosen (-1 for none), and its text.
    virtual short getChoice();                                                  // slot 60, 0x6addd0
    virtual const char *getChoiceText();                                        // slot 61, 0x6adde0

    // Sets the dialog up from an interface file: the title's text (none for
    // a null or empty one) and rectangle, the list's rectangle and lines
    // (when there are any) and the line chosen at first, and the two
    // buttons' places and size. False when the interface file or the title
    // can not be made.
    int setup_list(const char *infoFile, int resourceId, int titleX, int titleY, int titleWidth, int titleHeight,
                   const char *title, int listX, int listY, int listWidth, int listHeight, const char **lines,
                   short lineCount, short choice, int okX, int cancelX, int buttonY, int buttonWidth,
                   int buttonHeight);                                           // 0x6addf0

    TextPanel *m_title;                 // +0x248
    ListPanel *m_list;                  // +0x24c
    ScrollBarPanel *m_scrollBar;        // +0x250, the list's
    ButtonPanel *m_okButton;            // +0x254
    ButtonPanel *m_cancelButton;        // +0x258
    short m_choice;                     // +0x25c, -1
    const char *m_choiceText;           // +0x260
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TListDialog, m_title) == 0x248, "");
static_assert(offsetof(TListDialog, m_choice) == 0x25c, "");
static_assert(offsetof(TListDialog, m_choiceText) == 0x260, "");
static_assert(sizeof(TListDialog) == 0x264, "");
#endif
