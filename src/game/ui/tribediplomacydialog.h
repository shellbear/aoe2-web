// tribediplomacydialog.h: the diplomacy dialog over the game's screen
// (TribeDiplomacyDialog, by RTTI; "Diplomacy Dialog", in "dlg_dip"): a line
// for each other player (its name, civilization and stance toward the
// viewed player, the viewed player's stance toward it as three radio
// buttons, and four tribute buttons, one by resource), the resources the
// viewed player has left after the tributes chosen, allied victory, and
// OK, clear and cancel. The game screen's command 0xe opens it.
//
// Original path: not known; game/ui/tribediplomacydialog.cpp is
// provisional, after the class. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class GameScreen;
class Panel;
class TShape;

// 0x4b4 bytes; /sdl zeroes it before its constructor runs. The resources
// are those of the players' attributes: food (0), wood (1), stone (2) and
// gold (3).
class TribeDiplomacyDialog : public DialogPanel {
public:
    // Shows itself in the middle of a panel.
    TribeDiplomacyDialog(GameScreen *parent);                           // 0x6a8630
    // The compiler's: the request and the three shapes let go, then the
    // dialog's (0x6aad60, the deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).

    // Each other player's colour beside its line ("colbar.slp", the frame
    // 8 on without a market).
    void draw() override;                                               // slot 15, 0x6ac240
    // OK, the help button, clear and the tribute buttons.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6aae50

    // The tribute buttons of a resource enabled when the viewed player has
    // some of it left (not on its own line, nor in the program mode 2) and
    // shown when it has a market. Whether none is left.
    int updateFoodButtons();                                            // 0x6abfc0
    int updateGoldButtons();                                            // 0x6ac060
    int updateStoneButtons();                                           // 0x6ac100
    int updateWoodButtons();                                            // 0x6ac1a0

    Panel *m_title;                     // +0x248, the text 0x267b
    Panel *m_nameTitle;                 // +0x24c, 0x2686
    Panel *m_civilizationTitle;         // +0x250, 0x267c
    Panel *m_stanceTitle;               // +0x254, 0x268a
    Panel *m_allyTitle;                 // +0x258, 0x267d
    Panel *m_neutralTitle;              // +0x25c, 0x267e
    Panel *m_enemyTitle;                // +0x260, 0x267f
    Panel *m_feeText;                   // +0x264, the tribute's fee (0x2680)
    Panel *m_tributeTitle;              // +0x268, 0x2681
    Panel *m_theirStanceTitle;          // +0x26c, 0x2689
    Panel *m_ourStanceTitle;            // +0x270, 0x2688
    // +0x274 to +0x2f3, by line (the world's player less one).
    Panel *m_names[8];                  // +0x274
    Panel *unk_0x294[8];                // +0x294, never made
    Panel *m_civilizations[8];          // +0x2b4
    Panel *m_stances[8];                // +0x2d4, the player's stance toward the viewed one
    Panel *m_needMarket;                // +0x2f4, the text 0x2687: no market, no tribute
    ButtonPanel *m_goldButtons[8];      // +0x2f8
    ButtonPanel *m_woodButtons[8];      // +0x318
    ButtonPanel *m_foodButtons[8];      // +0x338
    ButtonPanel *m_stoneButtons[8];     // +0x358
    // +0x378: the viewed player's stance toward each, three by line: ally,
    // neutral, enemy (radio buttons).
    ButtonPanel *m_stanceButtons[24];
    ButtonPanel *m_alliedVictory;       // +0x3d8, a box
    ButtonPanel *m_okButton;            // +0x3dc, 0xfa1
    ButtonPanel *m_clearButton;         // +0x3e0, 0x2683
    ButtonPanel *m_cancelButton;        // +0x3e4, 0xfa2 (Escape)
    ButtonPanel *m_helpButton;          // +0x3e8, 0xfa9
    ref_ptr<TShape> m_tributeShape;     // +0x3ec, "tradicon.shp"
    ref_ptr<TShape> m_playerButtonShape; // +0x3f0, "dlg_plbn.shp"
    ref_ptr<TShape> m_colorBar;         // +0x3f4, "colbar.slp"
    // +0x3f8: what the tributes chosen take of each resource, fees
    // included.
    float m_foodSpent;                  // +0x3f8
    float m_woodSpent;                  // +0x3fc
    float m_goldSpent;                  // +0x400
    float m_stoneSpent;                 // +0x404
    // +0x408: what is left of each.
    Panel *m_foodLeft;                  // +0x408
    Panel *m_goldLeft;                  // +0x40c
    Panel *m_woodLeft;                  // +0x410
    Panel *m_stoneLeft;                 // +0x414
    // +0x418: the tributes chosen, by line.
    float m_goldTributes[8];            // +0x418
    float m_foodTributes[8];            // +0x438
    float m_stoneTributes[8];           // +0x458
    float m_woodTributes[8];            // +0x478
    int m_viewedLine;                   // +0x498, the viewed player's line (-1 for none)
    int m_hasMarket;                    // +0x49c
    PauseRequest m_pause;                // +0x4a0, holds a multiplayer game
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TribeDiplomacyDialog, m_title) == 0x248, "");
static_assert(offsetof(TribeDiplomacyDialog, m_names) == 0x274, "");
static_assert(offsetof(TribeDiplomacyDialog, m_needMarket) == 0x2f4, "");
static_assert(offsetof(TribeDiplomacyDialog, m_stanceButtons) == 0x378, "");
static_assert(offsetof(TribeDiplomacyDialog, m_tributeShape) == 0x3ec, "");
static_assert(offsetof(TribeDiplomacyDialog, m_foodLeft) == 0x408, "");
static_assert(offsetof(TribeDiplomacyDialog, m_goldTributes) == 0x418, "");
static_assert(offsetof(TribeDiplomacyDialog, m_viewedLine) == 0x498, "");
static_assert(offsetof(TribeDiplomacyDialog, m_pause) == 0x4a0, "");
static_assert(sizeof(TribeDiplomacyDialog) == 0x4b4, "");
#endif
