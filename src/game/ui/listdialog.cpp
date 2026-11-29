// listdialog.cpp: a dialog of a list to choose from (listdialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x6adb60 to 0x6adfb0, behind the context help's dialog
// (helpdialog.cpp): the constructor, the destructor, the deleting destructor
// (0x6adcb0, the compiler's), the action, the two answers and the setting
// up. The scenario menu's dialog (0x6adfb0 to 0x6ae370, not written) comes
// next.

#include "game/ui/listdialog.h"

#include <stddef.h>

#include <functional>

#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"

// 0x6adb60
TListDialog::TListDialog(const char *name, Panel *parent, const ui::Position &size)
    : DialogPanel(name, parent, size), m_title(NULL), m_list(NULL), m_scrollBar(NULL), m_okButton(NULL),
      m_cancelButton(NULL), m_choice(-1), m_choiceText(NULL)
{
}

// 0x6adc10, 0x6adcb0 (deleting)
// The list owns its scroll bar.
TListDialog::~TListDialog()
{
    delete m_title;
    delete m_list;
    delete m_okButton;
    delete m_cancelButton;
}

// 0x6adce0
int TListDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL) {
        if (from == m_okButton) {
            if (action == 1) {
                m_choice = m_list->get_selection();
                m_choiceText = m_list->m_selectedLine != -1 ? m_list->get_line_text(m_list->m_selectedLine, 0) : "";
                if (m_parent != NULL)
                    m_parent->action(this, 1, 0, 0);
                return 1;
            }
        } else if (from == m_cancelButton) {
            if (action == 1) {
                if (m_parent != NULL)
                    m_parent->action(this, 2, 0, 0);
                return 1;
            }
        } else if (from == m_list && action == 3) {
            m_choice = m_list->get_selection();
            m_choiceText = m_list->get_selected_line_text(0);
            if (m_parent != NULL)
                m_parent->action(this, 1, 0, 0);
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6addd0
short TListDialog::getChoice()
{
    return m_choice;
}

// 0x6adde0
const char *TListDialog::getChoiceText()
{
    return m_choiceText;
}

// 0x6addf0
int TListDialog::setup_list(const char *infoFile, int resourceId, int titleX, int titleY, int titleWidth,
                            int titleHeight, const char *title, int listX, int listY, int listWidth,
                            int listHeight, const char **lines, short lineCount, short choice, int okX,
                            int cancelX, int buttonY, int buttonWidth, int buttonHeight)
{
    if (DialogPanel::setup(infoFile, resourceId) == 0)
        return 0;
    if (title != NULL && *title != '\0'
        && !create_text(this, reinterpret_cast<Panel **>(&m_title), title, titleX, titleY, titleWidth, titleHeight,
                        4, true, true, true))
        return 0;
    m_list = create_list(this, listX, listY, listWidth, listHeight, 11);
    m_scrollBar = create_auto_scrollbar(m_list);
    if (lines != NULL)
        m_list->set_text(lines, lineCount);
    m_choice = choice;
    m_list->select_line(TextPanel::SCROLL_TO, m_choice, true);
    m_okButton = create_button(this, 0xfa1, 0, okX, buttonY, buttonWidth, buttonHeight, 0, 0, 0,
                               std::function<void()>());
    ButtonPanel *cancel = create_button(this, 0xfa2, 0, cancelX, buttonY, buttonWidth, buttonHeight, 0, 0, 0,
                                        std::function<void()>());
    m_cancelButton = cancel;
    cancel->m_hotKey = VK_ESCAPE;
    cancel->m_hotKeyShift = 0;
    cancel->m_hotKeyControl = 0;
    cancel->m_hotKeyAlt = 0;
    set_focus_child(m_list);
    return 1;
}
