// scenarioeditorpanelobject.h: the scenario editor's panel of the selected
// object (TRIBE_Scenario_Editor_Panel_Object, by RTTI; vtable 0x9ebf58,
// 54 slots), a TRIBE_Panel_Object of 0xd14 bytes.
//
// Original path: not known; provisional. Its code lies from 0x8d24d0 to
// about 0x8d3030 (scenarioeditorpanelobject.cpp). Partly reconstructed: the
// constructor and the destructor; its draw, slot 39 and slot 53 are not
// written yet.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "game/ui/tribepanelobject.h"

class TDrawArea;
class RGE_Master_Static_Object;
class TShape;
class WorldPlayer;
namespace ui {
class Font;
}

class TRIBE_Scenario_Editor_Panel_Object : public TRIBE_Panel_Object {
public:
    // TRIBE_Panel_Object's with the buttons' shape and no units' shape; the
    // two members zeroed.
    TRIBE_Scenario_Editor_Panel_Object(TDrawArea *area, Panel *parent, const ui::Font *font, TShape *buttons,
                                       ref_ptr<TShape> *buildings, WorldPlayer *player); // 0x8d24d0
    ~TRIBE_Scenario_Editor_Panel_Object() override;                     // 0x8d2580 (0x8d25d0 deleting)

    void draw() override;                                               // slot 15, 0x8d2600
    // The object shown (+0xd0c) and its player (+0xbf0), with the player's
    // byte at +0x34 (+0xd10, 0 for none). 0x8d3020.
    void setMaster(RGE_Master_Static_Object *master, class WorldPlayer *player);
    int mouse_left_up_action(int x, int y, int control, int shift) override;    // slot 39, 0x8d3010
    // Its own slot 53: a line of numbers (an item's icon and a value in a
    // format), the editor's draw_item.
    virtual void draw_item_value(int line, int icon, int format, int value, int value2); // slot 53, 0x8d2d30
    // 0x8d2fd0: the armour of class 3 of the master (the last listed), 0 for
    // a master that is not a living unit.
    short getMasterPierceArmor();

    RGE_Master_Static_Object *m_placedMaster; // +0xd0c, the master shown (the one to place)
    int m_culture;                      // +0xd10, its player's culture
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Scenario_Editor_Panel_Object, m_placedMaster) == 0xd0c, "");
static_assert(sizeof(TRIBE_Scenario_Editor_Panel_Object) == 0xd14, "");
#endif
