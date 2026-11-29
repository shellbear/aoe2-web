// rgedialoglist.h: the scenario editor's list dialogs (RGE_Dialog_List, by
// RTTI): a list dialog (TListDialog) of the objects of the player the world
// is seen from that the editor shows, their names in the language sorted,
// with " <None> " first; the one placed at the moment is chosen at first.
// The tool box's "Obj" button opens it (game/ui/toolboxpanel.cpp).
//
// Original path: not known; rgedialoglist.cpp is provisional, after the
// class (an RGE_ class of the old engine, whose files lie directly in src/).
// The member names are ours.

#pragma once

#include <stddef.h>

#include "game/ui/listdialog.h"

class StyledPanel;

// 0x274 bytes.
class RGE_Dialog_List : public TListDialog {
public:
    // An entry of the list: its text, and the index of its master (-1 for
    // none). 0x66 bytes.
    struct Entry {
        char name[100];         // +0x0
        short id;               // +0x64
    };

    RGE_Dialog_List(const char *name, StyledPanel *screen);                    // 0x817e00
    ~RGE_Dialog_List() override;                                                // 0x817e70 (0x817f40 deleting)

    // The master of the line chosen, -1 for none.
    short getChoice() override;                                                 // slot 60, 0x8181b0

    // Makes the entries of the kind (1: the masters); false for another
    // kind or none.
    virtual int build_list();                                                   // slot 62, 0x817ff0
    // The master placed at the moment for the kind 1, -1 otherwise.
    virtual short get_current();                                                // slot 63, 0x818190

    // The line of the master placed (get_current), the first when it is not
    // in the list.
    void find_choice();                                                         // 0x817f70
    // The entries of the kind 1: the masters.
    int build_master_list();                                                    // 0x818010
    // Sets the dialog up from an interface file, with the entries of a kind
    // under a title.
    int setup(const char *infoFile, int resourceId, int kind, const char *title); // 0x818210
    // Sorts the entries by their texts.
    void sort_list();                                                           // 0x818370

    int m_kind;                     // +0x264
    short m_count;                  // +0x268
    short m_initialChoice;          // +0x26a
    Entry *m_entries;               // +0x26c, calloc'd
    char **m_names;                 // +0x270, calloc'd: the entries' texts, for the list
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Dialog_List::Entry) == 0x66, "");
static_assert(offsetof(RGE_Dialog_List, m_kind) == 0x264, "");
static_assert(offsetof(RGE_Dialog_List, m_entries) == 0x26c, "");
static_assert(sizeof(RGE_Dialog_List) == 0x274, "");
#endif
