// toolboxpanel.h: the tool box of the game screen (ToolBoxPanel, by RTTI): a
// developer's row of seven buttons over the main view, "Game", "Obj",
// "Move", "Del", " Turn", "Elev" and "Cmd", that set the game's mode of
// editing (the object and terrain list dialogs, moving, deleting, turning
// and raising the land) and show which one is on.
//
// Original path: not known; game/ui/toolboxpanel.cpp is provisional, after
// the class. Its code lies from 0x686cf0 to 0x687de3, behind the scenario
// editor's screens (game/ui/scenarioeditorscreen1.cpp) and in front of the
// world's functions (game/world.cpp) that follow its last method. Its slots:
// 0 the deleting destructor (0x6876d0), 15 draw (0x687ae0), 46
// key_down_action (0x687c50) and 49 action (0x687700).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/panel.h"

class ButtonPanel;
class RGE_Dialog_List;
class SoundTrigger;
class StyledPanel;
class TDrawArea;
class TRIBE_Diamond_Map_View;
class TRIBE_Main_View;

namespace ui {
class Font;
}

// 0x15c bytes.
class ToolBoxPanel : public Panel {
public:
    // The area is not used: the panel draws into its parent's.
    ToolBoxPanel(TDrawArea *area, Panel *parent, int x, int y, int width, int height, const ui::Font *font,
                 ref_ptr<SoundTrigger> sound, StyledPanel *screen, TRIBE_Main_View *view,
                 TRIBE_Diamond_Map_View *map);                          // 0x686cf0
    ~ToolBoxPanel() override;                                           // 0x687600 (slot 0, 0x6876d0 deleting)

    void draw() override;                                               // slot 15, 0x687ae0
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x687c50
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x687700

    // 0x687b20: the game's mode changes from one to another: what the old
    // one had going is let go (the selection, the view's frame), and the
    // button of the new one is pressed.
    void setMode(int oldMode, int newMode);

    StyledPanel *m_screen;                          // +0x130, the game screen
    TRIBE_Main_View *m_view;                        // +0x134
    TRIBE_Diamond_Map_View *m_map;                  // +0x138
    ButtonPanel *m_gameButton;                      // +0x13c, "Game"
    ButtonPanel *m_objectButton;                    // +0x140, "Obj"
    ButtonPanel *m_deleteButton;                    // +0x144, "Del"
    ButtonPanel *m_moveButton;                      // +0x148, "Move"
    ButtonPanel *m_turnButton;                      // +0x14c, " Turn"
    ButtonPanel *m_elevationButton;                 // +0x150, "Elev", hidden
    ButtonPanel *m_commandButton;                   // +0x154, "Cmd"
    RGE_Dialog_List *m_dialog;                      // +0x158, the object or terrain list open
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ToolBoxPanel, m_screen) == 0x130, "");
static_assert(offsetof(ToolBoxPanel, m_dialog) == 0x158, "");
static_assert(sizeof(ToolBoxPanel) == 0x15c, "");
#endif
