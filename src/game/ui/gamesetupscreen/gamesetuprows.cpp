// gamesetuprows.cpp: the lobby's columns and rows of the game setup screen
// (GameSetupRows, gamesetupscreen.h), the rest of the class.
//
// Original path: not known (provisional). The class's code lies among the
// interface's (0x473860 to 0x4742a0, behind the lists' code at 0x472e10):
// its constructor and addPanel (0x473860, 0x473cf0) are written here
// too, its destructor is the
// screen's 0x648cd0, in gamesetupscreen.cpp. Its members
// as these functions use them: +0x0 the gap between two rows (1), +0x4 a
// row's height (0x18), +0x8 the screen that makes and places the panels,
// +0xc the columns; a column's +0x0 is its width and +0x4 its title.

#include "game/ui/gamesetupscreen/gamesetupscreen.h"

#include <stdlib.h>

#include <algorithm>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/handleobject.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"
#include "engine/ui/textpanel.h"
#include "keptoutofline.h"

// The text of a number in the player's language, "" for none (-2) or when
// there is no such text. Inline: the binary expands it.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A localized text as a text: the text itself, its number's, its key's, or
// "".
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// A cell's vector's push_back, 0x4748a0, the library's instance the
// executable calls (lever bb).
extern template void std::vector<Handle<Panel> >::push_back(Handle<Panel> &&);

// 0x473860
GameSetupRows::GameSetupRows(GameSetupScreen *screen) : m_rowGap(1), m_rowHeight(0x18), m_screen(screen)
{
}

// 0x4738d0
// A handle's destructor (handleobject.h), the copy the compiler kept out of
// line for arrays and vectors of handles; one copy serves every Handle<T>.
KEPT_OUT_OF_LINE_CALLED(Handle<Panel>::~Handle);

// 0x473cf0
// Exact: the vector's push_back (0x4748a0) called as
// the executable calls it.
void GameSetupRows::addPanel(int row, int column, Panel *panel)
{
    ensureCell(row, column);
    m_columns[column].m_rows[row].push_back(Handle<Panel>(panel));
}

// 0x473da0
// 0.87: the same loops, calls and stores; the frame and the registers differ.
void GameSetupRows::layout(int x, int y)
{
    for (unsigned int column = 0; column < m_columns.size(); column++) {
        m_columns[column].m_title.get()->set_fixed_position(
            m_screen->scale_rect(ui::Rect(x, y, m_columns[column].m_width, m_rowHeight)));
        int rowY = m_rowGap + m_rowHeight + y;
        for (unsigned int row = 0; row < m_columns[column].m_rows.size(); row++) {
            for (unsigned int i = 0; i < m_columns[column].m_rows[row].size(); i++) {
                if (Panel *panel = m_columns[column].m_rows[row][i].get())
                    panel->set_fixed_position(
                        m_screen->scale_rect(ui::Rect(x, rowY, m_columns[column].m_width, m_rowHeight)));
            }
            rowY += m_rowGap + m_rowHeight;
        }
        x += m_columns[column].m_width;
    }
}

// 0x473fa0
void GameSetupRows::ensureCell(int row, int column)
{
    int columns = static_cast<int>(m_columns.size());
    m_columns.resize(Max(column + 1, columns));
    std::vector<std::vector<Handle<Panel> > > &rows = m_columns[column].m_rows;
    int count = static_cast<int>(rows.size());
    rows.resize(Max(count, row + 1));
}

// 0x474040
// The title is shown or hidden once for each row (none without rows).
void GameSetupRows::setColumnVisible(int column, bool visible)
{
    GameSetupRowEntry &entry = m_columns[column];
    for (unsigned int row = 0; row < entry.m_rows.size(); row++) {
        if (Panel *title = entry.m_title.get())
            title->set_visible(visible);
        for (unsigned int i = 0; i < entry.m_rows[row].size(); i++) {
            if (Panel *panel = entry.m_rows[row][i].get())
                panel->set_visible(visible);
        }
    }
}

// 0x474150
// 0.982: FontSet's fill is std::array::fill in
// textpanel.h (the executable's count-down loop, which lifts the
// in-game dialogs' constructors); here the compiler expands
// FontSet(int) where the executable calls its out-of-line copy
// (0x472500): the inliner's choice, not the source.
// The executable has no stack cookie here: __declspec(safebuffers)
// (lever ak).
__declspec(safebuffers) void GameSetupRows::setColumnTitle(int column, const LocalizedString &title, int width)
{
    ensureCell(0, column);
    GameSetupRowEntry &entry = m_columns[column];
    FontSetOf fonts(11);
    entry.m_title = m_screen->create_text(m_screen, localizedText(title), 0, 0, 1, 1, fonts, false, true, false, -1,
                                         false);
    entry.m_width = width;
}

// 0x4742a0
// Exact: the vector's push_back (0x4748a0) called as
// the executable calls it, the cell read again for each use.
void GameSetupRows::setPanel(int row, int column, Panel *panel)
{
    ensureCell(row, column);
    m_columns[column].m_rows[row].clear();
    m_columns[column].m_rows[row].push_back(Handle<Panel>(panel));
}
