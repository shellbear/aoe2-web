// tribepanelobject.h: the panel of the selected object at the bottom of the
// game screen (TRIBE_Panel_Object, by RTTI): its picture, its hit points,
// what it carries or makes, the selected group's icons.
//
// Original path: not known; game/ui/tribepanelobject.cpp is provisional,
// after the class. Its code lies from 0x713910 to about 0x719a80, behind
// the inventory panel's (game/ui/tribepanelinven.cpp) and in front of
// ProgressBarPanel's (0x719ab0). Written: the constructor (0x713910), the
// destructor (0x713da0; 0x713ea0, slot 0, is the deleting one), draw
// (slot 15, 0x713f00) and its pieces (the picture 0x715c00, the garrison
// 0x715cd0, the lines of numbers draw_item, slot 52, 0x7167c0, the
// developer's numbers 0x718340 and 0x7184f0, the buttons 0x7197c0), the
// help (0x718640, 0x718fd0, 0x7193d0), handle_update (slot 17, 0x7187b0),
// the left button's down, move and up (slots 36, 38, 39), the numbers read
// (0x719450), setMode, setObject, setPlayer, the selected group's icons
// (0x716360), what a building trains (0x716c50) or does (0x7178a0), the
// players' victory numbers (0x717e90): the whole file.
//
// The layout is read from the constructor and the destructor: Panel (0x130
// bytes), the font and six shapes (the game screen's buttons' and units',
// and its own: hit points, items, sundial, halo) from +0x130, the game
// screen's buildings' shapes at +0x140, sixty-one buttons of 0x2c bytes at
// +0x150 (0x7197c0 fills them), the player at +0xbf0. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/panel.h"

class RGE_Master_Static_Object;
class RGE_Static_Object;
class TDrawArea;
class TShape;
class WorldPlayer;
class WorldPlayerBase;

namespace ui {
class Font;
}

class TRIBE_Panel_Object : public Panel {
public:
    // A button of the panel (0x2c bytes, sixty-one from +0x150): a garrisoned
    // unit's, a queued one's or a group member's (0x7197c0 sets one up): its
    // box in the panel, its picture, four numbers it is given, and whether
    // draw drew it this time (the constructor and draw clear it).
    struct Entry {
        int m_x;                                                        // +0x0
        int m_y;                                                        // +0x4
        int m_width;                                                    // +0x8
        int m_height;                                                   // +0xc
        TShape *m_shape;                                                // +0x10
        int m_frame;                                                    // +0x14
        int m_helpId;                                                   // +0x18
        int m_nameId;                                                   // +0x1c, -2 for none
        // +0x20: what the button is: -3 a unit inside the object, -4 the
        // mill's farms, 0 an ally's unit inside it.
        int m_kind;
        int m_objectId;                                                 // +0x24, the unit's number (1 for the farms)
        bool m_used;                                                    // +0x28
    };

    // At no place yet, in a font, with the game screen's shapes of the
    // buttons, the units and the buildings, for a player. The drawing area
    // is not used.
    TRIBE_Panel_Object(TDrawArea *area, Panel *parent, const ui::Font *font, ref_ptr<TShape> buttons,
                       ref_ptr<TShape> units, ref_ptr<TShape> *buildings, WorldPlayer *player); // 0x713910
    // The destructor is the compiler's own (implicit, see the .cpp).

    void draw() override;                                               // slot 15, 0x713f00
    int handle_update() override;                                       // slot 17, 0x7187b0
    int mouse_left_down_action(int x, int y, int control, int shift) override;  // slot 36, 0x719060
    int mouse_left_move_action(int x, int y, int control, int shift) override;  // slot 38, 0x7190d0
    int mouse_left_up_action(int x, int y, int control, int shift) override;    // slot 39, 0x719110
    // Slot 52: a line of numbers (0 to 3, from the top) drawn: an icon of
    // the item shapes (none with -1), then the numbers in a format (0
    // "value", 1 "value" or "value+bonus" below `limit`, 2 "value/limit", 3
    // "value%", 4 two of format 1 joined by '/', 5 format 1 with
    // "(value2)" after it when value2 is positive, 7 the infinity symbol;
    // 6 and above 7 draw nothing), and the line's help text kept.
    virtual void draw_item(int line, int icon, int format, int value, int limit, int value2, int limit2,
                           int helpId);                                 // slot 52, 0x7167c0

    // Shows a player's objects (and what the player's +0x15c is, none
    // without a player).
    void setPlayer(WorldPlayer *player);                                // 0x719a80
    // Shows an object (the player's selected one; none with NULL): keeps
    // it and its number, and takes its numbers in (0x719450).
    void setObject(RGE_Static_Object *object);                          // 0x719a10
    // Its mode (+0xc04: 1, or 2 for the players' victory numbers), the
    // numbers read again.
    void setMode(char mode);                                            // 0x7199f0
    char getMode();                                                     // 0x7187a0
    // The shown object's numbers read into the panel's members (with the
    // mode 2, the players' victory numbers instead).
    void readObjectValues();                                                // 0x719450

    // The entry the mouse holds let go (Panel::release_mouse) when draw has
    // not kept it.
    void releaseLostEntry();                                            // 0x713ed0
    // A picture of a shape's frame (none without a shape or with -1) in a
    // box of the area, filled with colour 0 first when asked; the area
    // clipped to the box meanwhile, then to the panel.
    void draw_picture(TShape *shape, short frame, int x, int y, int width, int height, char fill); // 0x715c00
    // The units inside the object (an ally's monks with relics too when the
    // object is not the player's) or the farms queued at the player's mill,
    // as buttons in rows from the right (from button 30 on when it is busy:
    // a row, else three), each with its bar of hit points; 0 when there are
    // none.
    int draw_garrison(int busy);                                        // 0x715cd0
    // The selected units as buttons, with their bars of hit points.
    void draw_group();                                                  // 0x716360
    // What a building trains, at a percent of the first: its queue's
    // buttons, a sundial, a label and the name, or why it is held.
    void draw_training(int percent);                                    // 0x716c50
    // What a building does (a research, a promotion, its own building:
    // tasks 0x67, 0x7c and 0x7d, 0x65), of an id (a technology), at a
    // percent: its button, a sundial and a label.
    void draw_research(int task, int id, int percent);                  // 0x7178a0
    // The players' names and victory numbers (the mode 2).
    void draw_scores();                                                 // 0x717e90
    // The developer's numbers (Game's +0x89c): a line (0 to 5) with a label
    // and a number ("%6.2f"), or a formatted text.
    void drawDebugValue(int line, const char *label, float value);      // 0x718340
    void drawDebugText(int line, const char *format, ...);              // 0x7184f0
    // The help text's number under a point (-2 for none) and a button's
    // name's.
    int help_id_at(int x, int y, int advanced, int *nameId);            // 0x718640
    // The button under a point, -1 for none.
    int button_at(int x, int y);                                        // 0x718fd0
    // What the game screen's help asks of the panel (as Panel's slot 12,
    // with a button's name's number too); __TEXT	__DATA	__OBJC	others	dec	hex is not read.
    int pick_help_info(int x, int y, int *text, int *page, int *option, int *id, int *nameId, char *buffer,
                       int size);                                       // 0x7193d0
    // A button set up and drawn: its frame of the game screen's buttons
    // (pressed while the mouse holds it), then its picture in the owner's
    // colour, inside it (one pixel further for the units' shape).
    void setButton(int index, int x, int y, int width, int height, TShape *shape, int frame,
                   WorldPlayerBase *owner, int kind, int objectId, int helpId, int nameId); // 0x7197c0

    ref_ptr<const ui::Font> m_font;                                     // +0x130
    ref_ptr<TShape> m_healthShape;                                      // +0x134, health.shp
    ref_ptr<TShape> m_itemShape;                                        // +0x138, itemicon.shp
    ref_ptr<TShape> m_unitShape;                                        // +0x13c
    ref_ptr<TShape> *m_buildingShapes;                                  // +0x140
    ref_ptr<TShape> m_buttonShape;                                      // +0x144
    ref_ptr<TShape> m_sundialShape;                                     // +0x148, sundial.shp
    ref_ptr<TShape> m_haloShape;                                        // +0x14c, unithalo.shp
    Entry m_entries[61];                                                // +0x150
    int m_pressedEntry;                                                      // +0xbcc, -1
    int m_pressedInside;                                                      // +0xbd0
    int m_itemCount;                                                    // +0xbd4, the lines draw_item drew
    int m_itemHelpIds[5];                                               // +0xbd8, their help texts
    int m_pictureDrawn;                                                      // +0xbec, set once draw drew the picture
    WorldPlayer *m_player;                                              // +0xbf0
    RGE_Static_Object *m_object;                                       // +0xbf4, the object shown
    int m_shownObjectId;                                                      // +0xbf8, -1, its number
    unsigned int m_lastUpdate;                                          // +0xbfc, when handle_update last looked (ms)
    int m_updateInterval;                                               // +0xc00, how often it looks (ms), 500
    char m_mode;                                                     // +0xc04, 1 (0x719450 tests 2)
    RGE_Master_Static_Object *m_shownMaster;                                // +0xc08, the object's master
    int unk_0xc0c;                                                      // +0xc0c
    short m_shownHeldAttribute;                                                    // +0xc10, -1
    float m_shownHeldAmount;                                                    // +0xc14, the amount it holds
    unsigned char m_shownBuildingState;                                                   // +0xc18, a building's state
    float m_shownBuiltPercent;                                                    // +0xc1c, a building's percent built
    short m_shownCarriedCount;                                                    // +0xc20, its slot 138
    char unk_0xc22[0xc2c - 0xc22];
    float m_shownHitPoints;                                                    // +0xc2c, its hit points
    // +0xc30: the constructor zeroes it as one word; a combat object's
    // slot 213 fills both halves.
    union {
        int unk_0xc30;
        struct {
            short m_shownMeleeArmor;                                        // +0xc30
            short m_shownPierceArmor;                                            // +0xc32
        };
    };
    short m_shownAttack;                                                    // +0xc34, its slot 214
    float m_shownRange;                                                    // +0xc38, its range (slot 215)
    float m_shownReloadTime;                                                    // +0xc3c, its slot 216
    // +0xc40: the constructor zeroes it as one word; a building's slot 225
    // fills its halves and +0xc44 (what it does, and two numbers).
    union {
        int unk_0xc40;
        struct {
            short m_shownActivity;                                        // +0xc40
            short m_shownActivityItem;                                            // +0xc42
        };
    };
    short m_shownProgressPercent;                                                    // +0xc44
    char unk_0xc46[100];                                                // +0xc46, a text
    unsigned char m_shownFrame;                                                   // +0xcaa
    float m_shownFacing;                                                    // +0xcac, its facing
    float m_shownLineOfSight;                                                    // +0xcb0, its master's line of sight
    int m_shownPopulation;                                                      // +0xcb4
    int m_shownPopulationHeadroom;                                                      // +0xcb8
    short m_shownGroups;                                                    // +0xcbc
    WorldPlayerBase *m_shownOwner;                                         // +0xcc0, its owner
    int unk_0xcc4;                                                      // +0xcc4
    char m_shownIsIdle;                                                     // +0xcc8, its slot 90
    int unk_0xccc[9];                                                   // +0xccc
    int m_shownFoodLeft;                                                      // +0xcf0
    // +0xcf4: the constructor zeroes it as a short; 0x719450 sets its
    // bytes apart.
    union {
        short unk_0xcf4;
        struct {
            unsigned char m_shownUnitAIState;                                // +0xcf4, its unit AI's +0x171
            unsigned char m_shownActionCount;                                    // +0xcf5, a building's +0x1e9
        };
    };
    unsigned char m_shownUnqueuedCount;                                                   // +0xcf6, a building's +0x224
    short m_shownQueueWaitReason;                                                    // +0xcf8, -1
    int m_shownUnitGroupId;                                                      // +0xcfc, -1
    float m_shownStone;                                                    // +0xd00, its player's attribute 3
    short m_shownObjectClass;                                                    // +0xd04, -1
    int m_shownGateLocked;                                                      // +0xd08
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Panel_Object::Entry) == 0x2c, "");
static_assert(offsetof(TRIBE_Panel_Object, m_buildingShapes) == 0x140, "");
static_assert(offsetof(TRIBE_Panel_Object, m_haloShape) == 0x14c, "");
static_assert(offsetof(TRIBE_Panel_Object, m_entries) == 0x150, "");
static_assert(offsetof(TRIBE_Panel_Object, m_pressedEntry) == 0xbcc, "");
static_assert(offsetof(TRIBE_Panel_Object, m_player) == 0xbf0, "");
static_assert(offsetof(TRIBE_Panel_Object, unk_0xc46) == 0xc46, "");
static_assert(offsetof(TRIBE_Panel_Object, unk_0xccc) == 0xccc, "");
static_assert(offsetof(TRIBE_Panel_Object, m_shownGateLocked) == 0xd08, "");
static_assert(sizeof(TRIBE_Panel_Object) == 0xd0c, "");
#endif
