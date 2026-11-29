// modmanagerscreen.h: the mods' and the Workshop's screen (ModManagerScreen,
// by RTTI; "Mod Manager Dialog"; 0x390 bytes), which the main menu's Workshop
// button opens. The executable's constructor (0x6ee030) has its own way for
// Steam being off: the title "Mod Manager (Offline Mode)" (MODMGR_TITLE_OFFLINE,
// chosen on the flag at 0xaf5890 + 0x463) over the same lists and buttons.
//
// The browser is offline and has no mods (docs/reconstruction.md), so it has
// its own version in platform/web/modmanagerscreen.cpp: that title and a back
// button, on the executable's background and design size.

#pragma once

#include "engine/ui/screenpanel.h"

class ModManagerScreen : public ScreenPanel {
public:
    ModManagerScreen(Panel *parent);
    ~ModManagerScreen() override;
    char unk_0x27c[0x390 - 0x27c];
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ModManagerScreen) == 0x390, "");
#endif
