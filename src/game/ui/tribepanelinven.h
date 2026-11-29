// tribepanelinven.h: the panel of the player's resources and population at
// the top of the game screen (TRIBE_Panel_Inven, by RTTI; the "inventory").
//
// Original path: not known; game/ui/tribepanelinven.cpp is provisional,
// after the class. Its code lies from 0x712b70 to 0x713910, between the
// button's (game/ui/tribepanelbutton.cpp) and the object panel's
// (game/ui/tribepanelobject.cpp). The file's functions are:
//   0x712b70   the constructor
//   0x712db0   the destructor
//   0x712e50   slot 0, the deleting destructor
//   0x712e80   slot 15, draw
//   0x713150   a resource's amount drawn
//   0x713310   slot 9, get_help_info
//   0x713510   slot 17, handle_update
//   0x7134b0   the help's text under a point
//   0x713710   slot 12, pick_help_info
//   0x713780   refresh
//   0x7138c0   setPlayer
//   0x7138e0   setTextColors
// The game screen keeps the one panel in g_inventoryPanel (0xaf4170).
//
// The layout is read from the constructor: Panel (0x130 bytes), the
// resources' icons at +0x130, the player at +0x134, the font at +0x15c,
// the text's colours at +0x160 and +0x168, five rectangles at +0x180 and the
// population's icon at +0x1d0. The names are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/ui/panel.h"
#include "engine/ui/uicolor.h"

class TDrawArea;
class TShape;
class WorldPlayer;

namespace ui {
class Font;
}

class TRIBE_Panel_Inven : public Panel {
public:
    // At no place yet, in a font, for a player, white on black, with the
    // resources' icons ("resico.shp") and the population's ("pocap.shp").
    // The drawing area is not used.
    TRIBE_Panel_Inven(TDrawArea *area, Panel *parent, const ui::Font *font, WorldPlayer *player); // 0x712b70
    // Lets the two shapes and the font go.
    ~TRIBE_Panel_Inven() override;                                      // 0x712db0 (0x712e50 deleting)

    bool get_help_info(PanelHelp &help, int x, int y) override;         // slot 9, 0x713310
    bool pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2, int size) override; // slot 12, 0x713710
    void draw() override;                                               // slot 15, 0x712e80
    int handle_update() override;                                       // slot 17, 0x713510

    // Shows a player's resources.
    void setPlayer(WorldPlayer *player);                                // 0x7138c0
    // The text's colour and its shadow's.
    void setTextColors(ui::Color text, ui::Color shadow);              // 0x7138e0
    // Reads the player's resources again.
    void refresh();                                                     // 0x713780
    // A resource's blink on or off (0x713870: +0x170 by resource, +0x17c
    // while any blinks; Game's slot 15 asks it).
    void setResourceBlink(unsigned char resource, char on);
    // A resource's amount at (x, y) in the panel (kind 1: "%ld"; kind 2:
    // "%ld/%d", the population and its limit; 0: a space), shadowed, right
    // aligned; its help rectangle (index) kept to the left of it.
    void drawAmount(int index, int x, int y, char kind, int value, int limit); // 0x713150
    // The help's text of the resource under a point (-2 for none).
    int getHelpTextAt(int x, int y, int option);                        // 0x7134b0

    TShape *m_resourceIcons;                                            // +0x130
    WorldPlayer *m_player;                                              // +0x134
    float m_resources[7];                                               // +0x138, refresh's attributes
    int m_lastRefreshCheck;                                                      // +0x154
    int m_refreshInterval;                                                      // +0x158, 500
    ref_ptr<const ui::Font> m_font;                                     // +0x15c
    ui::Color m_textColor;                                              // +0x160
    ui::Color m_shadowColor;                                            // +0x168
    char m_resourceBlinks[7];                                           // +0x170, a resource's blink by resource
    int m_blinkToggleTime;                                                      // +0x178
    bool m_isBlinking;                                                     // +0x17c, blinking
    bool m_blinkOn;                                                     // +0x17d, the blink's state
    RECT m_rects[5];                                                    // +0x180
    TShape *m_populationIcon;                                           // +0x1d0
};

// The game screen's panel (0xaf4170): the constructor sets it, the
// destructor clears it.
extern TRIBE_Panel_Inven *g_inventoryPanel;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Panel_Inven, m_player) == 0x134, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_font) == 0x15c, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_shadowColor) == 0x168, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_resourceBlinks) == 0x170, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_blinkToggleTime) == 0x178, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_rects) == 0x180, "");
static_assert(offsetof(TRIBE_Panel_Inven, m_populationIcon) == 0x1d0, "");
static_assert(sizeof(TRIBE_Panel_Inven) == 0x1d4, "");
#endif
