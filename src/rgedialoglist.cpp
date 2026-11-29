// rgedialoglist.cpp: the scenario editor's list dialogs (rgedialoglist.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x817e00 to 0x818390, behind the message box's (engine/ui/
// messagedialog.cpp) and in front of the objectives dialog's
// (game/ui/tribeobjectivesdialog.cpp): the constructor, the destructor, the
// deleting destructor (0x817f40, the compiler's), the choice at first, the
// entries, the master placed, the answer, the comparison of two entries, the
// setting up and the sorting.

// strcpy, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "rgedialoglist.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "engine/reflect/pending.h"
#include "engine/ui/styledpanel.h"
#include "game/game.h"
#include "game/ui/listdialog.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"

// 0x817e00
RGE_Dialog_List::RGE_Dialog_List(const char *name, StyledPanel *screen)
    : TListDialog(name, screen, ui::Position(0x136, 0x190))
{
}

// 0x817e70, 0x817f40 (deleting)
RGE_Dialog_List::~RGE_Dialog_List()
{
    if (m_names != NULL) {
        for (int i = 0; i < m_count; i++) {
            if (m_names[i] != NULL)
                free(m_names[i]);
        }
        free(m_names);
        m_names = NULL;
    }
    if (m_entries != NULL) {
        free(m_entries);
        m_entries = NULL;
    }
}

// 0x817f70
void RGE_Dialog_List::find_choice()
{
    m_initialChoice = -1;
    short current = get_current();
    if (current != -1) {
        for (short i = 0; i < m_count; i++) {
            if (m_entries[i].id == current) {
                m_initialChoice = i;
                break;
            }
        }
    }
    if (m_initialChoice == -1)
        m_initialChoice = 0;
}

// 0x817ff0
int RGE_Dialog_List::build_list()
{
    switch (m_kind) {
    case 1:
        return build_master_list();
    }
    return 0;
}

// 0x818010
// The masters the editor hides are left out; a master's name is its text of
// the language, or its own name without one. 0.975: the executable calls
// the template strcpy_s<100> out of line (0x5f8ad0), where this build
// expands it into the CRT's strcpy_s.
int RGE_Dialog_List::build_master_list()
{
    WorldPlayer *player = g_game->getViewedPlayer();
    if (player == NULL)
        return 0;
    m_count = 1;
    short masters = static_cast<short>(player->m_masterObjectCount);
    for (short i = 0; i < masters; i++) {
        RGE_Master_Static_Object *master = player->m_masterObjects[i];
        if (master != NULL && !master->m_hiddenInEditor)
            m_count++;
    }
    if (m_count == 0)
        return 0;
    m_entries = static_cast<Entry *>(calloc(m_count, sizeof(Entry)));
    if (m_entries == NULL)
        return 0;
    m_entries[0].id = -1;
    strcpy_s(m_entries[0].name, " <None> ");
    short entry = 1;
    for (short i = 0; i < masters; i++) {
        RGE_Master_Static_Object *master = player->m_masterObjects[i];
        if (master != NULL && !master->m_hiddenInEditor) {
            m_entries[entry].id = i;
            m_entries[entry].name[0] = '\0';
            int textId = player->m_masterObjects[i]->m_nameStringId;
            if (textId > 0)
                g_game->getTypedString(2, textId, m_entries[entry].name, 100);
            if (m_entries[entry].name[0] == '\0')
                strcpy_s(m_entries[entry].name, player->m_masterObjects[i]->m_name.cString());
            entry++;
        }
    }
    return 1;
}

// 0x818190
short RGE_Dialog_List::get_current()
{
    switch (m_kind) {
    case 1:
        return g_game->placed_master_id;
    }
    return -1;
}

// 0x8181b0
short RGE_Dialog_List::getChoice()
{
    if (m_choice == -1)
        return -1;
    return m_entries[m_choice].id;
}

// 0x8181e0
// Two entries by their texts, ignoring case.
static int __cdecl compareEntries(const void *first, const void *second)
{
    int order = CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE, static_cast<const char *>(first), -1,
                               static_cast<const char *>(second), -1);
    if (order == CSTR_LESS_THAN)
        return -1;
    return order == CSTR_GREATER_THAN;
}

// 0x818210
int RGE_Dialog_List::setup(const char *infoFile, int resourceId, int kind, const char *title)
{
    m_kind = kind;
    m_entries = NULL;
    m_names = NULL;
    if (!build_list())
        return 0;
    sort_list();
    find_choice();
    m_names = static_cast<char **>(calloc(m_count, sizeof(char *)));
    if (m_names == NULL)
        return 0;
    for (int i = 0; i < m_count; i++) {
        m_names[i] = static_cast<char *>(calloc(strlen(m_entries[i].name) + 1, 1));
        if (m_names[i] == NULL)
            return 0;
        strcpy(m_names[i], m_entries[i].name);
    }
    if (!setup_list(infoFile, resourceId, 10, 10, 0x122, 0x19, title, 10, 0x2d, 0x122, 0x131,
                    const_cast<const char **>(m_names), m_count, m_initialChoice, 10, 0xa0, 0x168, 0x8c, 0x1e))
        return 0;
    return 1;
}

// 0x818370
void RGE_Dialog_List::sort_list()
{
    qsort(m_entries, m_count, sizeof(Entry), compareEntries);
}
