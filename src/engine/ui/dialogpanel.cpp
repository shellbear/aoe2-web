// dialogpanel.cpp: a dialog of the interface (dialogpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x47a3e0 to 0x47a5d0: ControlPanel's file lies in front, DrawablePanel's
// constructor (0x47a5d0) starts the next. In the order of their decorated
// names: the constructor, the destructor, the deleting destructor (0x47a550,
// compiler-written, not written here), the copy of StyledPanel's inline
// slot 13 the linker kept (0x47a580, the first file to make a styled
// panel's virtual table), and setup.

#include "engine/ui/dialogpanel.h"

#include <stddef.h>

#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/styledpanel.h"
#include "keptoutofline.h"

// 0x47a3e0
DialogPanel::DialogPanel(const char *name, Panel *parent, const ui::Position &size)
    : StyledPanel(parent, PanelPosition(PanelPosition::Centred(), size), name),
      unk_0x234(0),
      unk_0x238(11),
      unk_0x23c(11),
      unk_0x240(11),
      unk_0x244(0)
{
}

// 0x47a500, 0x47a550 (deleting)
DialogPanel::~DialogPanel()
{
}

// 0x47a580
// StyledPanel::scales_children (slot 13, inline in styledpanel.h): the copy
// kept for the virtual tables.
KEPT_OUT_OF_LINE(StyledPanel::scales_children);

// 0x47a590
int DialogPanel::setup(const char *infoFile, int resourceId)
{
    set_info_file(infoFile, resourceId, 0);
    set_draw_bevel(true);
    move_to_top();
    get_screen()->push_modal(this);
    return 1;
}
