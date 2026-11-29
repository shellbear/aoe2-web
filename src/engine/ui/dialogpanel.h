// dialogpanel.h: a dialog of the interface (DialogPanel, by RTTI): a styled
// panel of a size, centred in its parent, that is put over the screen as its
// topmost modal panel once it is set up (the message boxes are dialogs).
//
// Original path: not known; engine/ui/dialogpanel.h is provisional, after the
// class. Its functions lie in their own file, engine/ui/dialogpanel.cpp
// (0x47a3e0 to 0x47a5d0), between ControlPanel's file and DrawablePanel's.
// Partly reconstructed: the members are not named yet.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"
#include "engine/ui/styledpanel.h"

class DialogPanel : public StyledPanel {
public:
    // A dialog of a name and a size, centred in its parent.
    DialogPanel(const char *name, Panel *parent, const ui::Position &size);    // 0x47a3e0
    ~DialogPanel() override;                                                    // 0x47a500 (0x47a550 deleting)

    // Reads the look of the dialog from an interface file (a .sin file of a
    // name, or of the resources by number), puts it on top of its brothers
    // and makes it the screen's topmost modal panel.
    virtual int setup(const char *infoFile, int resourceId);                    // slot 59, 0x47a590

    int unk_0x234;              // +0x234, 0
    int unk_0x238;              // +0x238, 11
    int unk_0x23c;              // +0x23c, 11
    int unk_0x240;              // +0x240, 11
    int unk_0x244;              // +0x244, 0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DialogPanel, unk_0x234) == 0x234, "");
static_assert(sizeof(DialogPanel) == 0x248, "");
#endif
