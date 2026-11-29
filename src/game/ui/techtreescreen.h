// techtreescreen.h: the tech tree screen (TechTreeScreen, by RTTI; 0xe50
// bytes, "Tech Tree Screen"): the ages down the screen, the buildings and
// under each its units and technologies, in the colours of what the viewed
// player has, scrolled sideways, with a pop-up help (TribePopUpHelp, by RTTI;
// 0x1c4 bytes) over what the mouse rests on and a list of the civilizations.
//
// Original path: not known; game/ui/techtreescreen.cpp is provisional, after
// the class. Its code lies from 0x704ab0 to 0x711e50 (0x711e50 on is
// game/ui/tribepanelbutton.cpp's). Member names are ours, read from what the
// functions do with them; the layout is read from the constructor and from
// the copies 0x7072f0, 0x707c40.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class CommPlayerDroppedMessage;
class DropDownPanel;
class GameOptions;
class TDrawArea;
class TShape;
class TechTreeLayout;
struct TechTreeAge;
struct TechTreeBuilding;
struct TechTreeCommon;
struct TechTreeResearch;
struct TechTreeUnit;
class WorldPlayer;

namespace ui {
class Border;
class Drawable;
class Font;
}

// What an entry leads to or needs: the numbers and the kind of each, and each
// one's place on the screen once there is one. 0x40 bytes.
struct TechTreeItemLinks {
    unsigned char count;            // +0x0
    int ids[5];                     // +0x4
    int modes[5];                   // +0x18: 0 none, 1 a building, 3 a unit, 4 a technology
    struct TechTreeItem *items[5];  // +0x2c
};

// What the screen shows of a building, a unit or a technology: 0x2a0 bytes,
// in the tables of calloc'd memory below. The compiler's default constructor
// (0x707530), copy (0x7072f0), assignment (0x707c40) and destructor (0x707ab0).
struct TechTreeItem {
    int m_index;                    // +0x0
    int m_number;                   // +0x4, the running number
    int m_id;                       // +0x8, of the building, unit or technology
    int m_groupId;                  // +0xc, its building's (a building: its own)
    int m_iconFrame;                // +0x10
    char m_name[0x78];              // +0x14
    char m_fullName[0x78];          // +0x8c, the name with its line break
    char m_line1[0x78];             // +0x104, the name's first line
    char m_line2[0x78];             // +0x17c, the second
    int m_row;                      // +0x1f4, in its age
    int m_age;                      // +0x1f8
    int m_status;                   // +0x1fc: 2 to 5 as TechTreeLayout's
    int m_lineMode;                 // +0x200
    int m_type;                     // +0x204: 1 a building, 3 a unit, 4 a technology
    int unk_0x208;                  // +0x208: 1 a building, 2 the others
    TechTreeItemLinks m_links;      // +0x20c
    int m_hasPrevious;              // +0x24c, a line goes up to the one before
    int m_prevSlot;                 // +0x250, its slot in the column
    int m_prevAge;                  // +0x254, its age there
    int m_prevId;                   // +0x258, its number
    int m_hasBuilding;              // +0x25c, a line goes up to its building
    int m_buildingId;               // +0x260
    int m_buildingAge;              // +0x264
    int m_requiredResearch;         // +0x268
    int unk_0x26c;                  // +0x26c
    int m_nameId;                   // +0x270
    int m_creationId;               // +0x274
    LocalizedString m_help;         // +0x278
    int m_helpId;                   // +0x28c, the text of the help's page
    int m_x;                        // +0x290, on the screen
    int m_y;                        // +0x294
    int unk_0x298;                  // +0x298
    int unk_0x29c;                  // +0x29c
};

// A building on the screen, 0x2f8 bytes.
struct TechTreeBuildingEntry {
    int m_index;                    // +0x0
    int m_id;                       // +0x4
    int m_age;                      // +0x8
    int m_row;                      // +0xc
    TechTreeItem m_item;            // +0x10
    int m_shown;                    // +0x2b0
    int m_hasLines;                 // +0x2b4
    int m_lines[5];                 // +0x2b8, the buildings the lines go to
    int unk_0x2cc;                  // +0x2cc
    int unk_0x2d0[6];               // +0x2d0
    int m_section;                  // +0x2e8
    int m_left;                     // +0x2ec
    int m_right;                    // +0x2f0
    int m_group;                    // +0x2f4
};

// The units and technologies under a building, 0x41ec bytes.
struct TechTreeColumn {
    int m_index;                    // +0x0
    int m_buildingIndex;            // +0x4
    int unk_0x8;                    // +0x8
    int m_buildingId;               // +0xc
    int m_age;                      // +0x10
    int m_row;                      // +0x14
    int m_empty;                    // +0x18
    int m_firstAge;                 // +0x1c
    int m_firstSlot;                // +0x20
    TechTreeItem m_items[5][5];     // +0x24, by age and slot
    int m_kind;                     // +0x41c4
    int unk_0x41c8[6];              // +0x41c8
    int m_section;                  // +0x41e0
    int m_right;                    // +0x41e4
    int m_left;                     // +0x41e8
};

struct TechTreeColumnNode;

// A building while the screen is being laid out, 0x60 bytes, calloc'd.
struct TechTreeBuildingNode {
    int m_number;                   // +0x0
    int m_id;                       // +0x4
    int m_age;                      // +0x8
    int m_columnCount;              // +0xc
    int m_row;                      // +0x10
    int m_shown;                    // +0x14
    int m_status;                   // +0x18
    int m_lineMode;                 // +0x1c
    int m_hasLines;                 // +0x20
    int m_lines[5];                 // +0x24
    int m_hasParent;                // +0x38
    int m_parentAge;                // +0x3c
    int m_parent;                   // +0x40
    int m_group;                    // +0x44
    TechTreeColumnNode *m_columns[5];   // +0x48
    TechTreeBuildingNode *m_next;   // +0x5c
};

// A column under a building while the screen is being laid out, 0x538 bytes,
// calloc'd. Its tables are by age and slot.
struct TechTreeColumnNode {
    int m_index;                    // +0x0
    int m_buildingNumber;           // +0x4
    int m_buildingIndex;            // +0x8
    int m_buildingId;               // +0xc
    int m_age;                      // +0x10
    int m_row;                      // +0x14
    int m_ids[5][5];                // +0x18
    int m_statuses[5][5];           // +0x7c
    int m_types[5][5];              // +0xe0
    int unk_0x144[5][5];            // +0x144
    int m_requiredResearches[5][5]; // +0x1a8
    int m_lineModes[5][5];          // +0x20c
    int m_hasNext[5][5];            // +0x270
    int m_nextParents[5][5];        // +0x2d4
    int m_nextSlots[5][5];          // +0x338
    int m_nextIds[5][5];            // +0x39c
    int m_isChild[5][5];            // +0x400
    int m_childOf[5][5];            // +0x464
    int m_childNumbers[5][5];       // +0x4c8
    int m_kind;                     // +0x52c: 3 units, 4 technologies, 5 both
    TechTreeBuildingNode *m_building;   // +0x530
    TechTreeColumnNode *m_next;     // +0x534
};

// What the pop-up help shows of the items a building or a unit needs.
struct TribePopUpHelpItem {
    int m_id;                       // +0x0
    int m_mode;                     // +0x4
    TechTreeItem *m_item;           // +0x8
    int m_x;                        // +0xc
    int m_y;                        // +0x10
};

class TribePopUpHelp : public Panel {
public:
    TribePopUpHelp(Panel *parent);                                  // 0x7075a0
    ~TribePopUpHelp() override;                                     // slot 0, 0x707b10

    void set_fixed_position(const ui::Rect &rect) override;         // slot 2, 0x7112a0
    void draw() override;                                           // slot 15, 0x70a8d0

    // The panel's text and places: a text panel in a font, with `text`.
    void setup(int x, int y, int width, int height, ui::Font *font, int unk1, int unk2, int unk3, int unk4,
               const char *text);                                   // 0x711a40
    void setTextColors(ui::Color foreground, ui::Color background); // 0x711450
    // The last two (both 0x24 at the one call) are not read: the icon's
    // size is set to 0x24 by 0x24 whatever they are.
    void setShapes(TShape *buildings, TShape *units, TShape *technologies, TShape *frames, int iconWidth,
                   int iconHeight);                                 // 0x711470
    void setText(const char *text, int id, bool isTech);            // 0x7113c0
    // At a place and of a size, with `links` (null for none) drawn under the
    // text.
    void place(int x, int y, int width, int height, TechTreeItemLinks *links);  // 0x7114e0
    void deleteChild(TextPanel **panel);                            // 0x6adfb0

    int m_hasLinks;                     // +0x130
    int m_linkCount;                    // +0x134
    TribePopUpHelpItem m_links[4];      // +0x138
    TShape *m_buildingShape;            // +0x188
    TShape *m_unitShape;                // +0x18c
    TShape *m_techShape;                // +0x190
    TShape *m_frames;                   // +0x194
    int m_frameWidth;                   // +0x198
    int m_frameHeight;                  // +0x19c
    int m_iconWidth;                    // +0x1a0
    int m_iconHeight;                   // +0x1a4
    int m_iconX;                        // +0x1a8
    int m_iconY;                        // +0x1ac
    int m_textWidth;                    // +0x1b0
    TextPanel *m_text;                  // +0x1b4
    ref_ptr<const ui::Font> m_font;     // +0x1b8
    ref_ptr<ui::Border> m_border;       // +0x1bc
    ref_ptr<ui::Drawable> m_background; // +0x1c0
};

class TechTreeScreen : public ScreenPanel {
public:
    // What to do when it closes, the game's options, the player and two
    // numbers: a civilization's colour (out of range for the first) and a
    // civilization to show when there is no player (-1 for 15).
    TechTreeScreen(std::function<void()> onClose, GameOptions *options, WorldPlayer *player, int colorIndex,
                   int civilization);                               // 0x704ab0
    ~TechTreeScreen() override;                                     // slot 0, 0x707810

    void draw() override;                                           // slot 15, 0x709e40
    int handle_update() override;                                   // slot 17, 0x70c800
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 18, 0x711e00
    void parent_resized(const ui::Rect &area) override;             // slot 19, 0x70fc20
    int handle_user_command(WPARAM wParam, LPARAM lParam) override; // slot 24, 0x70c4b0
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x70c710
    int handle_mouse_move(int x, int y, int control, int shift) override;   // slot 28, 0x70c770
    int key_down_action(int key, short count, int alt, int control, int shift) override;    // slot 46, 0x70fbc0
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x707f70

    // Deletes the screen, then does what it was told to on closing.
    void close();                                                   // 0x700e60
    // A player dropped out of the game: the screen closes.
    void onPlayerDropped(const CommPlayerDroppedMessage &message);  // 0x70fc10

    // Places the pieces whose places are worked out from the rest.
    void fixColumnLines();                                          // 0x708290
    // Scrolls sideways by an amount, held inside the tree; what it moved.
    int scrollBy(int amount);                                       // 0x708a30
    void computeAgeLines();                                         // 0x708aa0
    // The height a building's group takes.
    void getLinkIconPlace(int width, int height, int count, int *x, int *y); // 0x708ba0
    int countAgeColumns(TechTreeAge *age);                          // 0x708bd0
    // How many items a column holds: 1. Called on the screen out of line
    // (folded at 0x43eb40 with the other functions that return 1).
    int getItemsPerColumn();
    int countBuildingColumns(int id);                               // 0x708c20
    unsigned short getAgeHeight(TechTreeAge *age, TechTreeColumn *column);  // 0x708c70
    // Shows the pop-up help of what lies at a place; whether it has one.
    int showHelpAt(int x, int y);                                   // 0x708d50
    int isResearchPlaced(int id);                                   // 0x709120
    int isUnitPlaced(int id);                                       // 0x709160
    int canPlaceResearch(int unk1, int unk2, int unk3, int slot, TechTreeColumnNode *column,
                          TechTreeBuilding *building, TechTreeAge *age, TechTreeResearch *research);  // 0x7091a0
    int canPlaceUnit(int unk1, int unk2, int unk3, int slot, TechTreeColumnNode *column,
                      TechTreeBuilding *building, TechTreeAge *age, TechTreeUnit *unit);  // 0x709310
    // Forgets what the tree shows.
    int clearTree();                                                // 0x7094a0
    TechTreeBuildingNode *makeBuildingNode(int group, int number, TechTreeBuilding *building, int shown,
                                           TechTreeAge *age);                       // 0x7095c0
    static int makePopUpHelp(TechTreeScreen *parent, TribePopUpHelp **out, int x, int y, int width, int height,
                             int font, TShape *buildings, TShape *technologies, TShape *frames, TShape *units,
                             int unk1, int unk2);                   // 0x7096e0
    TechTreeColumnNode *makeColumnNode(int index, TechTreeBuilding *building, TechTreeBuildingNode *owner,
                                       int kind);                   // 0x709940
    // The limits of the scrolling and the screen's places from its size.
    void layoutToScreen();                                          // 0x709a70
    // Both scrolls return whether they moved (the mouse's: its +0x8a4).
    int scrollByMouse();                                            // 0x709b70
    void drawBackgroundArt();                                       // 0x70acf0
    void drawHighlight();                                           // 0x70af70
    void drawLines();                                               // 0x70b560
    void drawNodePicture(TechTreeItem item);                        // 0x70bcf0
    void drawNodeText(TechTreeItem item);                           // 0x70bfe0
    static int clampScroll(int value, int minimum, int maximum);    // 0x70c210
    TechTreeItem *findItem(int id, int type);                       // 0x70c230
    int getAgeIndex(TechTreeAge *age);                              // 0x70c460
    int scrollByKeyboard();                                         // 0x70c4e0
    // The tree of the player or civilization: whether there is one.
    int buildTree();                                                // 0x70c920
    void insertBuildingNode(TechTreeBuildingNode *after, TechTreeBuildingNode *node);   // 0x70ca20
    void markBuildingPlaced(int id);                                // 0x70ca80
    TechTreeBuildingNode *addBuilding(int group, int *number, TechTreeBuildingNode *after, TechTreeBuilding *building,
                                      TechTreeAge *age);            // 0x70cac0
    void addColumnToBuilding(TechTreeBuildingNode *building, TechTreeColumnNode *column);    // 0x70cb60
    void markResearchPlaced(int id);                                // 0x70cb80
    void markUnitPlaced(int id);                                    // 0x70cbc0
    void insertColumnNode(TechTreeColumnNode *after, TechTreeColumnNode *node);         // 0x70cc00
    int makeTables();                                               // 0x70cc70
    int placeBuildings();                                           // 0x70e3a0
    int placeColumns();                                             // 0x70ee80
    void markEmptyColumns();                                        // 0x70f7c0
    TechTreeItem *findItemAt(int x, int y);                         // 0x70f990
    void placeItems();                                              // 0x70fc30
    void splitNames();                                              // 0x710050
    int placeResearch(int fromSlot, int fromAge, int fromId, int slot, TechTreeColumnNode *first,
                      TechTreeColumnNode *last, TechTreeColumnNode *column, TechTreeBuilding *building,
                      TechTreeAge *age, TechTreeResearch *research);        // 0x710240
    int placeUnit(int fromSlot, int fromAge, int fromId, int slot, TechTreeColumnNode *first,
                  TechTreeColumnNode *last, TechTreeColumnNode *column, TechTreeBuilding *building,
                  TechTreeAge *age, TechTreeUnit *unit);            // 0x710660
    // Moves the panels that scroll with the tree.
    void placePanels();                                             // 0x710de0
    void setScrollX(int value);                                     // 0x711320
    int setScrollY(int value);                                      // 0x711370
    // Scrolls to the selected object or the first villager (all the way back
    // when told to).
    void scrollToSelection(int reset);                              // 0x711640
    // The tree of the civilization chosen: its name and the tables.
    int showCivilization();                                         // 0x711cd0

    std::function<void()> m_onClose;    // +0x280
    char unk_0x2a8[0x14];               // +0x2a8
    int m_buildingCount;                // +0x2bc
    TechTreeBuildingEntry *m_buildings; // +0x2c0, calloc'd
    int m_columnCount;                  // +0x2c4
    TechTreeColumn *m_columns;          // +0x2c8, calloc'd
    TechTreeLayout *m_layout;           // +0x2cc
    TechTreeLayout *m_newLayout;        // +0x2d0, while it is being made
    WorldPlayer *m_player;              // +0x2d4
    int m_civilization;                 // +0x2d8
    int m_playerColor;                  // +0x2dc
    TechTreeBuildingNode *m_firstBuilding;  // +0x2e0
    TechTreeBuildingNode *m_lastBuilding;   // +0x2e4
    TechTreeColumnNode *m_firstColumn;  // +0x2e8
    TechTreeColumnNode *m_lastColumn;   // +0x2ec
    int unk_0x2f0;                      // +0x2f0
    int unk_0x2f4;                      // +0x2f4
    int m_placedBuildings[50];          // +0x2f8
    int m_placedUnits[150];             // +0x3c0
    int m_placedResearches[150];        // +0x618
    int m_areaWidth;                    // +0x870
    int m_areaHeight;                   // +0x874
    int m_areaX;                        // +0x878
    int m_areaY;                        // +0x87c
    int unk_0x880;                      // +0x880
    int unk_0x884;                      // +0x884
    int m_treeWidth;                    // +0x888
    int m_treeHeight;                   // +0x88c
    float m_scale;                      // +0x890
    int m_closeDialogShown;             // +0x894
    int m_keyScrolling;                 // +0x898
    DWORD m_keyScrollTime;              // +0x89c
    DWORD m_mouseScrollTime;            // +0x8a0
    int m_mouseScrolling;               // +0x8a4
    float unk_0x8a8;                    // +0x8a8
    float m_scrollStep;                 // +0x8ac
    float m_scrollInterval;             // +0x8b0
    int unk_0x8b4;                      // +0x8b4
    int m_scrolled;                     // +0x8b8
    int m_scrollDirection;              // +0x8bc
    int unk_0x8c0;                      // +0x8c0
    float m_playerViewX;                // +0x8c4, the player's view to put back
    float m_playerViewY;                // +0x8c8
    TechTreeItem *m_helpItem;           // +0x8cc
    int m_helpShown;                    // +0x8d0
    int m_helpVisible;                  // +0x8d4
    DWORD m_helpTime;                   // +0x8d8
    int m_helpWaiting;                  // +0x8dc
    int m_helpWidth;                    // +0x8e0
    int m_helpMinHeight;                // +0x8e4
    int m_mouseX;                       // +0x8e8
    int m_mouseY;                       // +0x8ec
    DWORD unk_0x8f0;                    // +0x8f0, when it was made
    int m_highlight;                    // +0x8f4
    TechTreeItem *m_highlightItem;      // +0x8f8
    int m_buildingHeight;               // +0x8fc
    int m_buildingWidth;                // +0x900
    int m_itemHeight;                   // +0x904
    int m_itemWidth;                    // +0x908
    int unk_0x90c;                      // +0x90c
    int unk_0x910;                      // +0x910
    int m_iconX;                        // +0x914
    int m_iconY;                        // +0x918
    int m_backFrame;                    // +0x91c
    int m_backWidth;                    // +0x920
    int m_agesFrame;                    // +0x924
    int m_agesWidth;                    // +0x928
    int m_agesEndWidth;                 // +0x92c
    int m_legendX;                      // +0x930
    int m_legendY;                      // +0x934
    int m_legendLine;                   // +0x938
    int m_legendTextX;                  // +0x93c
    int m_legendTextY;                  // +0x940
    int m_legendTextWidth;              // +0x944
    int m_legendTextHeight;             // +0x948
    int m_legendTextStep;               // +0x94c
    int m_legendLastY;                  // +0x950
    int m_legendLastX;                  // +0x954
    int m_civNameWidth;                 // +0x958
    int m_civNameHeight;                // +0x95c
    int m_civNameX;                     // +0x960
    int m_civNameY;                     // +0x964
    int m_labelWidth;                   // +0x968
    int m_labelHeight;                  // +0x96c
    int m_labelX;                       // +0x970
    int m_labelY;                       // +0x974
    int m_dropDownWidth;                // +0x978
    int m_dropDownHeight;               // +0x97c
    int m_dropDownX;                    // +0x980
    int m_dropDownY;                    // +0x984
    int m_ageTextX;                     // +0x988
    int m_ageTextEnd;                   // +0x98c
    int m_ageTextY;                     // +0x990
    int m_scrollX;                      // +0x994
    int m_scrollMaximum;                // +0x998
    int m_scrollMinimum;                // +0x99c
    int m_scrollY;                      // +0x9a0
    int m_ageLines[6];                  // +0x9a4
    int m_lineGap;                      // +0x9bc
    int m_treeLeft;                     // +0x9c0
    int m_treeRight;                    // +0x9c4
    int m_valid;                        // +0x9c8
    char m_ageNames[6][0x78];           // +0x9cc
    int m_age;                          // +0xc9c, the player's, -1 for none
    int m_fontWidth;                    // +0xca0
    int m_fontHeight;                   // +0xca4
    int m_font;                         // +0xca8
    TShape *m_techShape;                // +0xcac
    TShape *m_unitShape;                // +0xcb0
    TShape *m_buildingShape;            // +0xcb4
    TShape *m_frames;                   // +0xcb8
    ref_ptr<TShape> m_backShape;        // +0xcbc
    ref_ptr<TShape> m_agesShape;        // +0xcc0
    TShape *m_arrows;                   // +0xcc4
    TShape *unk_0xcc8;                  // +0xcc8
    ButtonPanel *m_backButton;          // +0xccc
    ButtonPanel *m_scrollRight;         // +0xcd0
    ButtonPanel *m_scrollLeft;          // +0xcd4
    TribePopUpHelp *m_help_;            // +0xcd8
    std::unique_ptr<TextPanel> m_ageLeft[5][2];     // +0xcdc
    std::unique_ptr<TextPanel> m_ageRight[5][2];    // +0xd04
    TextPanel *m_civLabel;              // +0xd2c
    std::unique_ptr<DropDownPanel> m_civDropDown;   // +0xd30
    std::unique_ptr<TextPanel> m_civName;   // +0xd34
    TextPanel *m_legend[5];             // +0xd38
    TextPanel *m_legendTexts[2];        // +0xd4c
    int m_colors[0x2a];                 // +0xd54, palette indices
    int m_screenSizeClass;              // +0xdfc
    ref_ptr<GameOptions> m_options;     // +0xe00
    PauseRequest m_pause;                // +0xe04
    Callback<void, const CommPlayerDroppedMessage &> m_playerDropped;   // +0xe18
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TechTreeItemLinks) == 0x40, "");
static_assert(offsetof(TechTreeItem, m_row) == 0x1f4, "");
static_assert(offsetof(TechTreeItem, m_help) == 0x278, "");
static_assert(sizeof(TechTreeItem) == 0x2a0, "");
static_assert(offsetof(TechTreeBuildingEntry, m_shown) == 0x2b0, "");
static_assert(sizeof(TechTreeBuildingEntry) == 0x2f8, "");
static_assert(offsetof(TechTreeColumn, m_kind) == 0x41c4, "");
static_assert(sizeof(TechTreeColumn) == 0x41ec, "");
static_assert(sizeof(TechTreeBuildingNode) == 0x60, "");
static_assert(offsetof(TechTreeColumnNode, m_kind) == 0x52c, "");
static_assert(sizeof(TechTreeColumnNode) == 0x538, "");
static_assert(offsetof(TribePopUpHelp, m_buildingShape) == 0x188, "");
static_assert(sizeof(TribePopUpHelp) == 0x1c4, "");
static_assert(offsetof(TechTreeScreen, m_onClose) == 0x280, "");
static_assert(offsetof(TechTreeScreen, m_placedBuildings) == 0x2f8, "");
static_assert(offsetof(TechTreeScreen, m_areaWidth) == 0x870, "");
static_assert(offsetof(TechTreeScreen, m_buildingHeight) == 0x8fc, "");
static_assert(offsetof(TechTreeScreen, m_scrollX) == 0x994, "");
static_assert(offsetof(TechTreeScreen, m_age) == 0xc9c, "");
static_assert(offsetof(TechTreeScreen, m_civLabel) == 0xd2c, "");
static_assert(offsetof(TechTreeScreen, m_colors) == 0xd54, "");
static_assert(offsetof(TechTreeScreen, m_screenSizeClass) == 0xdfc, "");
static_assert(offsetof(TechTreeScreen, m_playerDropped) == 0xe18, "");
static_assert(sizeof(TechTreeScreen) == 0xe50, "");
#endif
