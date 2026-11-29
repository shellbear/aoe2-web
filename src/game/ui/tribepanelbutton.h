// tribepanelbutton.h: a button of the game screen's interface
// (TRIBE_Panel_Button, by RTTI): the command buttons of the selected units,
// and the game screen's own (menu, chat, diplomacy, the recorded game's).
//
// Original path: not known; game/ui/tribepanelbutton.cpp is provisional,
// after the class. Its code lies from 0x711e50 to 0x712b70, in front of
// the inventory panel's (game/ui/tribepanelinven.cpp). The file's
// functions are:
//   0x711e50   the constructor
//   0x712020   slot 0, its deleting destructor
//   0x7120b0   slot 15, draw
//   0x712700   setHighlighted
//   0x712710   slot 17, handle_update (not reconstructed yet)
//   0x712790   slot 3, is_inside (not reconstructed yet)
//   0x712910   slot 53, is_inside_picture (not reconstructed yet)
//   0x7129b0   slot 48, on_focus (not reconstructed yet)
//   0x712a50   setNumbers
//   0x712a80   setText2
//   0x712af0   setTextId
//   0x712b30   setText
//
// The layout is read from the constructor: ButtonPanel (0x600 bytes), then
// the button's own members from +0x600 to +0xb68. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/buttonpanel.h"

class SoundTrigger;
class TDrawArea;
class TShape;

namespace ui {
class Font;
}

class TRIBE_Panel_Button : public ButtonPanel {
public:
    // A button at no place yet, of the default look, with a sound, telling
    // its parent nothing (-1), in a font, drawn from a shape. The drawing
    // area is not used.
    TRIBE_Panel_Button(TDrawArea *area, Panel *parent, ref_ptr<SoundTrigger> sound, const ui::Font *font,
                       TShape *shape);                                  // 0x711e50
    // The destructor is the compiler's own (implicit, see the .cpp).

    bool is_inside(int x, int y, bool needInput) override;              // slot 3, 0x712790
    void draw() override;                                               // slot 15, 0x7120b0
    int handle_update() override;                                       // slot 17, 0x712710
    void on_focus(unsigned char focused) override;                               // slot 48, 0x7129b0
    int is_inside_picture(int x, int y) override;                       // slot 53, 0x712910

    // Draws it highlighted.
    void setHighlighted();                                              // 0x712700
    // Its label: a text of the string tables (none for 0 and -1).
    void setTextId(int textId);                                         // 0x712af0
    // 0x7126f0: m_usesFocusFace set.
    void useFocusFace();
    // 0x7129f0: the face of its focus, its rest's for a negative one.
    void setFocusFace(int face);
    // 0x712ac0: the face of its rest, and its current.
    void setRestFace(int face);
    // Its label, 255 characters at most (none for NULL).
    void setText(const char *text);                                     // 0x712b30
    // Applies the focus state on_focus passes: m_focused, and m_face set to
    // m_focusFace or m_restFace (setFocusFace sets the focus face).
    void applyFocus(int focused);                                     // 0x7129c0
    // The shape's frame it draws (m_face), and its +0x604.
    void setFace(int face);                                             // 0x712a10
    void setNumberMode(int value);                                          // 0x712a30
    // Its two numbers at +0x608 and +0x60c (the market's buttons: a price,
    // and the player's stock), each set when it differs.
    void setNumbers(int value, int other);                               // 0x712a50
    // Its second text (+0x728, 1023 characters at most; none for NULL).
    void setText2(const char *text);                                    // 0x712a80

    bool m_highlighted;                                                 // +0x600
    int m_numberMode;                                                      // +0x604
    int m_number;                                                      // +0x608
    int m_stockAmount;                                                      // +0x60c, not set by the constructor
    unsigned char m_drawStyle;                                            // +0x610, 100 for the game screen's
    TShape *m_shape;                                                    // +0x614, the game screen clears it
    int m_colorTable;                                                      // +0x618
    int m_face;                                                      // +0x61c
    char m_text[0x100];                                                 // +0x620
    int m_hasCommand;                                                      // +0x720
    int m_commandDisabled;                                                      // +0x724
    char m_text2[0x400];                                              // +0x728, its first character 0
    bool m_animated;                                                     // +0xb28, animated
    bool unk_0xb29;                                                     // +0xb29
    bool m_animating;                                                     // +0xb2a
    int m_restFace;                                                      // +0xb2c, -1
    int unk_0xb30;                                                      // +0xb30
    int m_animationStep;                                                      // +0xb34
    int m_animationInterval;                                                      // +0xb38, 100
    int m_lastAnimationTime;                                                      // +0xb3c
    int m_hotKeyCommand;                                                      // +0xb40
    int m_focused;                                                      // +0xb44
    int m_usesFocusFace;                                                      // +0xb48
    int m_focusFace;                                                      // +0xb4c, -1
    bool m_hasHitArea;                                                     // +0xb50, m_hitArea is its area
    RECT m_hitArea;                                                     // +0xb54, left, top, right, bottom
    char unk_0xb64[0xb68 - 0xb64];
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Panel_Button, m_highlighted) == 0x600, "");
static_assert(offsetof(TRIBE_Panel_Button, m_drawStyle) == 0x610, "");
static_assert(offsetof(TRIBE_Panel_Button, m_text) == 0x620, "");
static_assert(offsetof(TRIBE_Panel_Button, m_text2) == 0x728, "");
static_assert(offsetof(TRIBE_Panel_Button, m_animated) == 0xb28, "");
static_assert(offsetof(TRIBE_Panel_Button, m_hotKeyCommand) == 0xb40, "");
static_assert(offsetof(TRIBE_Panel_Button, m_hasHitArea) == 0xb50, "");
static_assert(sizeof(TRIBE_Panel_Button) == 0xb68, "");
#endif
