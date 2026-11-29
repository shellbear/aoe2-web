// scenarioeditorscreen.h: the scenario editor's screen (TRIBE_Screen_Sed, by
// RTTI; vtable 0x9d1abc, 59 slots).
//
// Original path: not known; game/ui/scenarioeditorscreen.h is provisional
// (game/ui/scenarioeditorscreen1.cpp, a source path the executable keeps,
// is another of the editor's files, at 0x66ea40). The class's code runs from
// 0x664f60 to about 0x685000: scenarioeditorscreen.cpp holds what lies in
// front of 0x66ea40, scenarioeditorscreen1.cpp the rest (its end is not
// known). Partly reconstructed: the members are named as the functions that
// are written show them; the rest are gaps.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>
#include <vector>

#include "engine/core/callback.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/screenpanel.h"
#include "engine/render/shape.h"
#include "game/settings/difficulty.h"
#include "engine/ui/textstyle.h"
#include "game/filetypes/gamefiletype.h"
#include "game/settings/mapinfo.h"

class ScenarioCreateOptions;
class TRIBE_Main_View;
class TRIBE_Diamond_Map_View;
class TMessagePanel;
class TRIBE_Panel_Performance;
class DropDownPanel;
class World;
class WorldPlayer;
class TribeScenario;
class GameScope;
class FilePath;
class Result;
class ButtonPanel;
class RGE_Static_Object;
class ListPanel;
class ScrollBarPanel;
class TextPanel;
class TShape;
class Difficulty;
class DlcPackageUnit;
class TriggerCondition;
class TriggerEffect;
class TRIBE_Scenario_Editor_Panel_Object;
struct ScenarioText;
class MapInfo;
class GameFileInfo;
enum class StoragePoint : unsigned int;

class DlcOptions;

// 0x6835e0 (__cdecl, not reconstructed yet): a list of the random map
// locations (unk 1) or of the AI map types (0) of the content.
void FUN_006835e0(ref_ptr<const DlcOptions> options, DropDownPanel *list, bool customMaps);

class EditPanel;

// 0x678bd0 (__cdecl): a string id field's text (a number, not 0) looked up
// in the game's strings and put in a text field, empty when it has none.
void showStringIdText(EditPanel *idField, EditPanel *textField);

// The screen's name (0xaae080): "Scenario Editor Screen".
extern const char *s_scenarioEditorScreenName;
// The player name field's title (0xaae084, static initialiser 420).
extern LocalizedString s_playerNameFieldText;

// A line of the editor's lists of maps (ScenarioEditorMapDropDownInfo, by
// RTTI; vtable 0x9d2dd8, its deleting destructor the compiler's, folded at
// 0x5ba180): a custom map's file or a map of the content. 0x10 bytes.
class ScenarioEditorMapDropDownInfo : public RefCounted {
public:
    explicit ScenarioEditorMapDropDownInfo(const ref_ptr<MapInfo> &map) : m_map(map) {}
    explicit ScenarioEditorMapDropDownInfo(const ref_ptr<GameFileInfo> &file) : m_file(file) {}

    // A line added to a list for it: the map's package's icon and the
    // map's name, or the file's name; the line stands for the info.
    void addLine(DropDownPanel *list);                                      // 0x6831f0
    // 0x683440: the files of the map: a custom map's script, and the real
    // world scenario its content has for it (none when it has none); or a
    // map of the content's script and scenario in the content's data set.
    void getMapFiles(const DlcOptions *options, FilePath *scriptFile, FilePath *scenarioFile);

    ref_ptr<GameFileInfo> m_file;               // +0x8
    ref_ptr<MapInfo> m_map;                     // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioEditorMapDropDownInfo, m_map) == 0xc, "");
static_assert(sizeof(ScenarioEditorMapDropDownInfo) == 0x10, "");
#endif

class TRIBE_Screen_Sed : public ScreenPanel {
public:
    // The editor on a scenario's file (null or empty for a new map), with
    // the options of a new scenario; `result` says whether it could be made.
    // The options are passed by reference (the constructor hands their
    // address on). With unk2 clear, a scenario's file gives the scenario
    // its name. TODO(decomp): the meaning of unk1 and unk3 (not read).
    TRIBE_Screen_Sed(Result *result, const char *file, const ref_ptr<ScenarioCreateOptions> &options, bool unk1,
                     bool keepScenarioName, int unk3);                                  // 0x665150
    ~TRIBE_Screen_Sed() override;                                           // 0x665d50 (0x665ec0 deleting)

    void draw() override;                                                   // slot 15, 0x66ac30
    int handle_update() override;                                           // slot 17, 0x66b2d0
    void parent_resized(const ui::Rect &area) override;                     // slot 19, 0x66bfd0
    int handle_paint() override;                                            // slot 20, 0x66b2b0
    int handle_mouse_move(int x, int y, int control, int shift) override;   // slot 28, 0x66b180
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x66b8f0
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6663f0
    void on_focus(unsigned char focused) override;                                   // slot 48, 0x67cb70
    void object_deleted(int unk) override;                                        // slot 51, 0x66b120

    // The game's world (g_game's +0xc8). 0x66b110.
    World *getWorld();
    // The world's scenario (its +0x1e4). 0x66ae50.
    TribeScenario *getScenario();
    // The player the world is seen from (the game's). 0x66ae40.
    WorldPlayer *getViewedPlayer();

    // 0x6754c0: every panel pointer and the other members the editor's
    // panels use emptied (the constructor's first call).
    void clearPanelPointers();
    // 0x67c150: the scenario's world: a new map with the options of a new
    // scenario, or the scenario of `file`, made with the comm handler set up
    // for its game options; the players' civilizations and ages shown.
    Result loadOrCreateScenario(const char *file, const ref_ptr<ScenarioCreateOptions> &options, bool unused1,
                                unsigned int seed, int unused2);
    // 0x67d5e0: a world player given the master objects of a civilization
    // (its index among the world's master players), unless it has it; 0
    // when nothing changed.
    int setPlayerCivilization(int player, int civilization);
    // 0x67c850: the name a new scenario gets: "default<profile's unique
    // id><the scenarios' extension>" among the scenarios.
    FilePath getDefaultScenarioPath();
    // 0x67d390: a world player's objects made those of an age (2 to 6),
    // unless it is in it; 0 when nothing changed.
    int setPlayerStartingAge(int player, int age);
    // 0x66f1f0: the players' lists made again for the number of players
    // the list of players has chosen (the scenario's active players, then
    // Gaia and Player 1 on), each list's choice the present player's; the
    // testing difficulty's the game options'.
    void refreshPlayerLists();

    // The panel makers 0x66f4e0 calls (written elsewhere): a text button of
    // a text's number (the last number not read) and of two texts with the
    // texts of its states 2 and 3, a text of a number and of a text, an
    // input field, a list and its scroll bar, a drop-down list, a check box,
    // a picture button. The panels are hidden and on top.
    int make_button(Panel *parent, ButtonPanel **out, int textId, int unused);                 // 0x6694f0
    int make_button(Panel *parent, ButtonPanel **out, const char *text, const char *text2, int text3,
                    int text4);                                                                // 0x669540
    int make_drop_down(Panel *parent, DropDownPanel **out);                                    // 0x6695b0
    int make_input(Panel *parent, Panel **out, const char *text, int maxLength, int kind, bool useIme,
                   bool imeOpen);                                                                 // 0x66aaf0
    void make_list(Panel *parent, ListPanel **out, ScrollBarPanel **scrollBar);                 // 0x66ab40
    int make_text(Panel *parent, TextPanel **out, int textId);                                 // 0x66ab90
    int make_text(Panel *parent, TextPanel **out, const char *text);                           // 0x66abe0
    int make_check_box(Panel *parent, ButtonPanel **out);                                      // 0x675440
    ButtonPanel *make_picture_button(Panel *parent, int unk);                                  // 0x675480

    // 0x66ef70: a drop-down list given the files of a storage point with an
    // extension (the whole names, or their bases), after "<None>" and
    // "Random" when asked, each of a value (its number from 1 when -1),
    // the list emptied first when asked; the number of files.
    int fill_file_list(DropDownPanel *list, StoragePoint point, const char *extension, bool clear, int value,
                       bool addNone, bool addRandom, bool fullNames);
    // 0x66f450: the list of starting ages (+0x470) made (Dark Age to
    // Post-Imperial Age, 2 to 6) with its first chosen, and hidden; 1.
    int fill_starting_ages(int unused);
    // 0x67dea0: the list of units of a category (scenarioeditorscreen1.cpp).
    void fillUnitList(ListPanel *list, int category);
    // 0x665ef0 (not reconstructed yet): whether a package's unit belongs to
    // a category of the units' list (the viewed player's master of it).
    bool isUnitInCategory(int category, DlcPackageUnit *unit);
    // 0x67ea60 (not reconstructed yet): the units sorted (0x67ad60 over the
    // whole vector).
    void sortUnitsByName(std::vector<ref_ptr<DlcPackageUnit>> *units);

    // The constructor's other calls, in its order. TODO(decomp): what each
    // part of the interface is.
    // The editor's panels made, hidden (24 KB; 0x66f4e0).
    void createPanels();
    // 0x676290: the editor's panels placed (parent_resized calls it too).
    void placePanels();
    // 0x66cb20: the view and the map given the world and the viewed player.
    void setViewsWorld();
    // 0x66c210, 0x66c380: the panels of the mode at +0x314 (+0x318) hidden
    // and those of a new mode shown when `show` is set.
    void setMapKind(int mode, int show);
    void setVictoryKind(int mode, int show);
    // 0x66c110: the brush size (+0x31c) and the game's +0xd4 that goes
    // with it.
    void setBrushSize(int size);
    void setTerrainTool(int mode, int show);                                  // 0x66c560
    // 0x66cb70: the players' tab: the shown player's fields applied to the
    // scenario and to its world player when asked, then another player
    // (its world index) shown, its fields filled from the scenario when
    // asked.
    void setPlayersTabPlayer(int player, bool apply, bool show);
    // 0x66ee00: the player the editor works for (+0x330 and the game's
    // viewed player), who takes the last one's view; the units' list of the
    // category at +0x328 for it, emptied for none.
    void setUnitsTabPlayer(int player);
    // 0x66c4f0: the game's mode for placing the master chosen.
    void setPlacingMode();
    // 0x67e4f0: not reconstructed yet; told of the terrain tool shown.
    void fillTerrainToolList(int tool);
    // 0x66e9e0: a text of the string tables into a buffer of a size.
    int copyStringText(char *buffer, int id, int size);
    // 0x66ea00: the terrain painted (+0xd1).
    void setPaintedTerrain(unsigned char terrain);
    // 0x66c1e0: the height painted (+0xd2).
    void setPaintedHeight(short height);
    // 0x66c360: the panel at +0x600 shown or hidden.
    void setMessageEditVisible(int unused, int show);
    void showTab(int unk);                                             // 0x66d4d0
    // 0x66ea40: a line of the units' list (+0x508) selected, -1 for none;
    // the unit selected before it becomes the one to place, with a random
    // frame or facet of its standing sprite.
    void selectUnitToPlace(short line);
    // 0x66c020: the whole map shown, without fog, the players' vision bits
    // set, then the world's slot 15.
    void revealWholeMap();
    // 0x67e210, 0x67ea20: not reconstructed yet; called when the viewed
    // player's selected object changed.
    void fillGarrisonList();
    void FUN_0067ea20();
    // Not reconstructed yet (helper H3's range), called by make_drop_down:
    // 0x67dc10 fills a list of the triggers' objects, 0x680cd0 and
    // 0x680d10 the lists of conditions and effects.
    void fillObjectList(DropDownPanel *list, int unk);
    void fillConditionTypeList();
    void fillEffectTypeList();
    // The triggers' tab's work (action's triggers case): the chosen
    // trigger's chosen condition or effect moved down (0x67ff40) or up
    // (0x680050) in its order, deleted (0x680160: the trigger, the line);
    // a condition and an effect of a kind shown (0x680dd0, 0x680e40: its
    // kind, its place, the trigger); a new trigger (0x681340: its number);
    // the chosen trigger moved down (0x682170) or up (0x682210) the list.
    int moveConditionEffectDown();
    int moveConditionEffectUp();
    int deleteConditionEffect(int trigger, int line);
    int showTriggerCondition(int type, int index, int trigger);
    int showTriggerEffect(int type, int index, int trigger);
    int addTrigger();
    int moveTriggerDown();
    int moveTriggerUp();
    // A condition's panels shown with its settings (0x67ea90) and an
    // effect's (0x67f110); the category of the objects' list a unit's
    // master is in (0x680250); the lists of the source player (0x680d50)
    // and the target player (0x680ec0), each with a none line first when
    // asked; the list of the triggers, one chosen by its line (0x680f40).
    void showConditionFields(TriggerCondition *condition);
    void showEffectFields(TriggerEffect *effect);
    int getObjectListCategory(int unit);
    void fillSourcePlayerList(int withNone);
    void fillTargetPlayerList(int withNone);
    void fillTriggerChoiceList(int line);
    // Not reconstructed yet, called by the tab switch (0x66d4d0) as the
    // tabs are hidden and shown: the players' tab's lists (0x67e340), the
    // diplomacy's (0x675f70 shown, 0x678890 hidden), the victory's (0x6760b0
    // shown, 0x6789b0 hidden), the options' disabled lists (0x67d220), the
    // units' tab's object (0x683130), the triggers' (0x6822b0, 0x681dd0,
    // 0x681450, 0x681010, 0x6803f0, 0x681ed0).
    void setPlayerFieldsVisible(int shown);
    void fillDiplomacyTab(int player);
    void applyDiplomacyTab(int player);
    void fillVictoryTab();
    void applyVictoryTab();
    int applyDisabledList(int list, int player);
    void hideSelectedObjectPanels();
    void hideTriggerFields();
    int applyTriggerFields(int trigger);
    int applyConditionEffectFields(int trigger, int line);
    // 0x681590 and 0x681850: a condition's and an effect's settings taken
    // from the fields (each its kind uses); 0 for none, else 1.
    int applyConditionFields(TriggerCondition *condition);
    int applyEffectFields(TriggerEffect *effect);
    int refreshTriggerList(int trigger);
    // 0x6803f0: the second list made again from a trigger's conditions
    // and effects (each in its order, valid or not), a line chosen (the
    // value of a condition, kind 2, or of an effect, kind 1; none for a
    // value below 0) and its condition or effect shown.
    int refreshConditionEffectList(int trigger, int kind, int value);
    int showTrigger(int trigger);
    // 0x66ae60: the scenario's message of an index (instructions, hints,
    // victory, loss, history, scout), its help text given to `help`.
    ScenarioText *getScenarioMessage(int index, String *help);
    // 0x67b6d0: the objects of the map's copy
    // given to a player (1 to the number of players) while it is pasted
    // with No Change Player off.
    int setMapCopyPlayer(int player);
    // 0x66b360: the map's tab's Generate Map: a
    // map made of the kind chosen.
    void generateMap();
    // In the units' tab (written in action): the object panel told of the
    // master placed (inline), an empty function (0x43a3d0, folded), and
    // the select tool's (0x683190, scenarioeditorscreen1.cpp).
    void showPlacedMaster();
    void FUN_0043a3d0(int unk);
    void showGarrisonPanels();
    // 0x67ba30: the menu's Save (and the save questions' yes): the scenario
    // saved under its name (Save As without one), then the function.
    void saveScenario(std::function<void()> then);
    // The menu's other work (TRIBE_Dialog_Sed_Menu's action): Save As
    // (0x67bee0), Edit Scenario (0x67b820), Create Scenario (0x6694c0), the
    // scenario to test (0x67d7e0, its file empty when none; not
    // reconstructed yet) and what a New or Open dialog's answer 0 runs
    // first (0x67b850).
    void saveScenarioAs(std::function<void()> then);
    void editScenario();
    void createScenario();
    FilePath saveTestScenario();
    void saveBeforeNewOrOpen();
    // 0x669420: Escape: the viewed player's selection emptied, its first
    // groups cleared.
    void deselectViewedPlayer();
    // 0x6828e0, 0x6826e0: Control+Z and Control+Y in the developer mode.
    // Not an undo and a redo: both write the world's triggers to a text
    // file, 0x6826e0 their names to "trigger_info.txt", 0x6828e0 more of
    // each (descriptions, the chat and instruction effects) to one of the
    // scenario's name; 1 when written.
    int writeTriggerDetails();
    int writeTriggerNames();
    // 0x67cba0: the options' tab's full and disabled lists of a kind (1 to
    // 3) filled for a player (the list's choice).
    int fillDisabledLists(int list, int player);
    // 0x669440: the scenario menu dialog opened (the menu button).
    void showMenuDialog();
    // 0x67b960: the menu's Quit to Main Menu (a request to join a lobby
    // calls it too, once the menu dialog is gone).
    void quitToMainMenu();
    // 0x67cb60: whether the scenario changed since it was saved (+0x33c).
    bool isChanged();

    int unk_0x27c;                              // +0x27c
    Panel *unk_0x280;                           // +0x280
    int unk_0x284;                              // +0x284
    int unk_0x288;                              // +0x288
    int unk_0x28c;                              // +0x28c
    int unk_0x290;                              // +0x290
    // +0x294 to +0x2a0: two objects (as numbers) and an id each, which
    // slot 51 forgets (0 and -1) when it is told the object is deleted.
    int m_pickedObject;                              // +0x294
    int m_pickedObjectId;                              // +0x298
    int m_pickedNextObject;                              // +0x29c
    int m_pickedNextObjectId;                              // +0x2a0
    int m_pickedAreaAndLocation[6];                           // +0x2a4, -1 each
    std::vector<int> m_pickedObjectIds;                 // +0x2bc, of plain values (destructor 0x43c4c0)
    short unk_0x2c8;                            // +0x2c8
    char unk_gap_0x2ca[0x2cc - 0x2ca];
    // +0x2cc to +0x2d8: the triggers' tab's choices (the trigger, its
    // condition or effect...), -1 for none.
    int m_chosenTriggerLine;                              // +0x2cc
    int m_chosenConditionEffectLine;                              // +0x2d0
    int m_chosenEffectType;                              // +0x2d4
    int m_chosenConditionType;                              // +0x2d8
    // +0x2dc, +0x2f4: outlined texts in the editor's colours of a valid
    // and an invalid choice.
    ui::TextStyle m_validTextStyle;
    ui::TextStyle m_invalidTextStyle;
    int m_pickMode;                              // +0x30c, the selection tool of the main view's picks
    int m_currentTab;                              // +0x310
    int m_mapKind;                              // +0x314
    int m_victoryKind;                              // +0x318, 2
    int m_brushSize;                              // +0x31c
    int m_terrainTool;                              // +0x320, 1
    int m_disabledListKind;                              // +0x324, the options' disabled list
    int m_unitCategory;                              // +0x328, 1
    int m_objectListCategory;                              // +0x32c, 1
    int m_currentPlayer;                              // +0x330, -1 then 1
    ref_ptr<const Difficulty> m_savedDifficulty;        // +0x334, the game options' difficulty when the editor opened (Quit to Main Menu restores it)
    int unk_0x338;                              // +0x338
    bool m_isChanged;                             // +0x33c
    bool m_isTabReady;                             // +0x33d
    char unk_gap_0x33e[0x340 - 0x33e];
    RefCounted *unk_0x340;                      // +0x340, deleted with the screen (0x6754c0 clears it)
    TRIBE_Main_View *m_mainView;                // +0x344
    TRIBE_Diamond_Map_View *m_diamondMap;       // +0x348
    TMessagePanel *m_messagePanel;              // +0x34c
    Panel *m_tabAreaPanel;                           // +0x350, a 0x130-byte panel (0x482aa0)
    ButtonPanel *m_mapTabButton;                     // +0x354, the tabs, Map to Triggers (a radio group)
    ButtonPanel *m_terrainTabButton;                     // +0x358
    ButtonPanel *m_playersTabButton;                     // +0x35c
    ButtonPanel *m_unitsTabButton;                     // +0x360
    ButtonPanel *m_diplomacyTabButton;                     // +0x364
    ButtonPanel *m_globalVictoryTabButton;                     // +0x368
    ButtonPanel *m_optionsTabButton;                     // +0x36c
    ButtonPanel *m_messagesTabButton;                     // +0x370
    ButtonPanel *m_cinematicsTabButton;                     // +0x374
    ButtonPanel *m_triggersTabButton;                     // +0x378
    ButtonPanel *m_menuButton;                     // +0x37c, Menu
    ButtonPanel *m_helpButton;                     // +0x380, ?
    TRIBE_Panel_Performance *m_performancePanel;         // +0x384
    ButtonPanel *m_blankMapButton;                     // +0x388, the kinds of map: blank, random, seed
    ButtonPanel *m_randomMapButton;                     // +0x38c
    ButtonPanel *m_seedMapButton;                     // +0x390
    TextPanel *m_blankMapLabel;                       // +0x394, Blank Map
    TextPanel *m_randomMapLabel;                       // +0x398, Random Map
    TextPanel *m_seedMapLabel;                       // +0x39c, Seed Map
    TextPanel *m_mapTitle;                       // +0x3a0, Map
    TextPanel *m_defaultTerrainLabel;                       // +0x3a4, Default Terrain
    DropDownPanel *m_defaultTerrainDropDown;                   // +0x3a8
    TextPanel *m_mapSizeLabel;                       // +0x3ac, Map Size
    DropDownPanel *m_mapSizeDropDown;                   // +0x3b0
    TextPanel *m_randomMapLocationLabel;                       // +0x3b4, Random Map location
    DropDownPanel *m_randomMapLocationDropDown;                   // +0x3b8
    TextPanel *m_seedLabel;                       // +0x3bc, Seed
    Panel *m_seedEdit;                           // +0x3c0
    TextPanel *m_usedSeedLabel;                       // +0x3c4, Seed
    TextPanel *m_usedSeedText;                       // +0x3c8
    ButtonPanel *m_generateMapButton;                     // +0x3cc, Generate Map
    TextPanel *m_generatingMapText;                       // +0x3d0, "~ Generating Map ~" over the main view
    TextPanel *m_brushSizeTitle;                       // +0x3d4, Brush Size
    ButtonPanel *m_tinyBrushButton;                     // +0x3d8, the brush sizes
    ButtonPanel *m_smallBrushButton;                     // +0x3dc
    ButtonPanel *m_mediumBrushButton;                     // +0x3e0
    ButtonPanel *m_largeBrushButton;                     // +0x3e4
    ButtonPanel *m_hugeBrushButton;                     // +0x3e8
    TextPanel *m_tinyBrushLabel;                       // +0x3ec, Tiny
    TextPanel *m_smallBrushLabel;                       // +0x3f0, Small
    TextPanel *m_mediumBrushLabel;                       // +0x3f4, Medium
    TextPanel *m_largeBrushLabel;                       // +0x3f8, Large
    TextPanel *m_hugeBrushLabel;                       // +0x3fc, Huge
    TextPanel *m_brushTypeTitle;                       // +0x400, Brush Type
    ButtonPanel *m_paintTerrainButton;                     // +0x404, the terrain tools
    ButtonPanel *m_elevationButton;                     // +0x408
    ButtonPanel *m_cliffsButton;                     // +0x40c
    ButtonPanel *m_mapCopyButton;                     // +0x410
    ButtonPanel *m_eraseButton;                     // +0x414
    TextPanel *m_paintTerrainLabel;                       // +0x418, Map
    TextPanel *m_elevationLabel;                       // +0x41c, Elevation
    TextPanel *m_cliffsLabel;                       // +0x420, Cliffs
    TextPanel *m_mapCopyLabel;                       // +0x424, Map Copy
    TextPanel *m_eraseLabel;                       // +0x428, Erase
    TextPanel *m_terrainListTitle;                       // +0x42c, Terrain
    ListPanel *m_terrainList;                       // +0x430
    ScrollBarPanel *m_terrainScrollBar;                  // +0x434
    ButtonPanel *m_copyAreaButton;                     // +0x438, the map copy's button (toggle map copy mode)
    ButtonPanel *m_rotateLeftButton;                     // +0x43c, Rotate Left
    ButtonPanel *m_rotateRightButton;                     // +0x440, Rotate Right
    ButtonPanel *m_flipLeftRightButton;                     // +0x444, Flip Left/Right
    ButtonPanel *m_flipUpDownButton;                     // +0x448, Flip Up/Down
    TextPanel *m_copyModeTitle;                       // +0x44c, Paint Mode
    ButtonPanel *m_changePlayerButton;                     // +0x450, No Change Player
    DropDownPanel *m_changeToPlayerDropDown;                   // +0x454
    TextPanel *m_changeToPlayerLabel;                       // +0x458, Player to Change to
    TextPanel *m_aiMapTypeLabel;                       // +0x45c, AI Map Type
    DropDownPanel *m_aiMapTypeDropDown;                   // +0x460
    TextPanel *m_playerCountLabel;                       // +0x464, Number of Players
    DropDownPanel *m_playersTabPlayerDropDown;                   // +0x468
    DropDownPanel *m_playerCountDropDown;                   // +0x46c
    DropDownPanel *m_startingAgeDropDown;                   // +0x470
    char unk_gap_0x474[0x478 - 0x474];
    TextPanel *m_foodLabel;                       // +0x478, Food
    TextPanel *m_woodLabel;                       // +0x47c, Wood
    TextPanel *m_stoneLabel;                       // +0x480, Stone
    TextPanel *m_goldLabel;                       // +0x484, Gold
    TextPanel *m_popLimitLabel;                       // +0x488, Pop Limit
    Panel *m_foodEdit;                           // +0x48c, the food, wood, stone, gold and population limit
    Panel *m_woodEdit;                           // +0x490
    Panel *m_stoneEdit;                           // +0x494
    Panel *m_goldEdit;                           // +0x498
    Panel *m_popLimitEdit;                           // +0x49c
    TextPanel *m_tribeNameLabel;                       // +0x4a0, Tribe Name
    Panel *m_tribeNameEdit;                           // +0x4a4
    TextPanel *m_playerTypeLabel;                       // +0x4a8, Player Type
    TextPanel *m_civilizationLabel;                       // +0x4ac, Civilization
    TextPanel *m_startingAgeLabel;                       // +0x4b0, Starting Age
    DropDownPanel *m_playerTypeDropDown;                   // +0x4b4, the player type and the civilization
    DropDownPanel *m_civilizationDropDown;                   // +0x4b8
    DropDownPanel *m_personalityDropDown;                   // +0x4bc
    TextPanel *m_personalityLabel;                       // +0x4c0, Personality
    TextPanel *m_playerNameIdLabel;                       // +0x4c4
    Panel *m_playerNameIdEdit;                           // +0x4c8
    DropDownPanel *m_colorDropDown;                   // +0x4cc
    TextPanel *m_colorLabel;                       // +0x4d0, Color
    TextPanel *m_basePriorityLabel;                       // +0x4d4, Base Priority
    Panel *m_basePriorityEdit;                           // +0x4d8
    DropDownPanel *m_unitsPlayerDropDown;                   // +0x4dc
    ButtonPanel *m_placeButton;                     // +0x4e0, the unit tools
    ButtonPanel *m_deleteUnitButton;                     // +0x4e4
    ButtonPanel *m_moveButton;                     // +0x4e8
    ButtonPanel *m_rotateButton;                     // +0x4ec
    ButtonPanel *m_selectButton;                     // +0x4f0
    TextPanel *m_placeLabel;                       // +0x4f4, Place
    TextPanel *m_deleteUnitLabel;                       // +0x4f8, Delete
    TextPanel *m_moveLabel;                       // +0x4fc, Move
    TextPanel *m_rotateLabel;                       // +0x500, Rotate
    TextPanel *m_selectLabel;                       // +0x504, Select
    ListPanel *m_unitList;                       // +0x508
    ScrollBarPanel *m_unitScrollBar;                  // +0x50c
    TextPanel *m_garrisonTitle;                       // +0x510, Garrison
    ListPanel *m_garrisonList;                       // +0x514
    ButtonPanel *m_garrisonDeleteButton;                     // +0x518
    TextPanel *m_garrisonDeleteLabel;                       // +0x51c, Garrison Delete
    ScrollBarPanel *m_garrisonScrollBar;                  // +0x520
    ButtonPanel *unk_0x524;                     // +0x524
    ButtonPanel *unk_0x528;                     // +0x528
    ButtonPanel *unk_0x52c;                     // +0x52c
    ButtonPanel *unk_0x530;                     // +0x530
    ButtonPanel *unk_0x534;                     // +0x534
    ButtonPanel *unk_0x538;                     // +0x538
    ButtonPanel *unk_0x53c;                     // +0x53c
    ButtonPanel *unk_0x540;                     // +0x540
    ButtonPanel *unk_0x544;                     // +0x544
    ButtonPanel *m_unitsCategoryButton;                     // +0x548
    ButtonPanel *m_buildingsCategoryButton;                     // +0x54c
    ButtonPanel *m_heroesCategoryButton;                     // +0x550
    ButtonPanel *m_otherCategoryButton;                     // +0x554
    // +0x558: the viewed player's selected object as the last frame saw
    // it.
    RGE_Static_Object *m_selectedObject;
    ref_ptr<TShape> m_unitButtonShape;                  // +0x55c, btnunit.shp
    // +0x560: the array's constructor and destructor are the out-of-line
    // copies of ref_ptr's (0x452310 folded, 0x430cb0); ico_bld%d.shp in the
    // last five, the first the second's.
    ref_ptr<TShape> m_buildingIconShapes[6];
    TRIBE_Scenario_Editor_Panel_Object *m_selectedObjectPanel;// +0x578, the selected object's panel
    short unk_0x57c;                            // +0x57c
    char unk_gap_0x57e[0x580 - 0x57e];
    ButtonPanel *m_conquestCheckBox;                     // +0x580, a check box
    ButtonPanel *m_explorationCheckBox;                     // +0x584, a check box
    ButtonPanel *m_relicsCheckBox;                     // +0x588, a check box
    ButtonPanel *m_anyOneButton;                     // +0x58c
    ButtonPanel *m_allButton;                     // +0x590
    TextPanel *m_victoryConditionTitle;                       // +0x594, Victory Condition
    TextPanel *m_victoryQuantityLabel;                       // +0x598, Quantity
    TextPanel *m_whichConditionsLabel;                       // +0x59c, Which Conditions
    TextPanel *m_anyOneLabel;                       // +0x5a0, Any One
    TextPanel *m_allLabel;                       // +0x5a4, All
    TextPanel *m_conquestConditionLabel;                       // +0x5a8, Conquest
    TextPanel *m_explorationConditionLabel;                       // +0x5ac, Exploration
    TextPanel *unk_0x5b0;                       // +0x5b0, Standard
    TextPanel *m_relicsConditionLabel;                       // +0x5b4, Relics
    Panel *m_explorationEdit;                           // +0x5b8
    Panel *m_relicsEdit;                           // +0x5bc
    TextPanel *m_standardVictoryLabel;                       // +0x5c0, Standard
    TextPanel *m_conquestVictoryLabel;                       // +0x5c4, Conquest
    TextPanel *m_scoreVictoryLabel;                       // +0x5c8, Score
    TextPanel *m_timeLimitVictoryLabel;                       // +0x5cc, Time Limit
    TextPanel *m_customVictoryLabel;                       // +0x5d0, Custom
    TextPanel *m_suddenDeathLabel;                       // +0x5d4, the sudden death's title
    ButtonPanel *m_standardVictoryButton;                     // +0x5d8, the victories: standard, conquest, score, time, custom
    ButtonPanel *m_conquestVictoryButton;                     // +0x5dc
    ButtonPanel *m_scoreVictoryButton;                     // +0x5e0
    ButtonPanel *m_timeLimitVictoryButton;                     // +0x5e4
    ButtonPanel *m_customVictoryButton;                     // +0x5e8
    ButtonPanel *m_suddenDeathButton;                     // +0x5ec, the sudden death
    TextPanel *m_scoreLabel;                       // +0x5f0, Score
    DropDownPanel *m_scoreDropDown;                   // +0x5f4
    TextPanel *m_timeLimitLabel;                       // +0x5f8, Time Limit
    DropDownPanel *m_timeLimitDropDown;                   // +0x5fc
    Panel *m_messageEdit;                           // +0x600
    ButtonPanel *m_instructionsButton;                     // +0x604, the messages: instructions to scout
    ButtonPanel *m_hintsButton;                     // +0x608
    ButtonPanel *m_victoryMessageButton;                     // +0x60c
    ButtonPanel *m_lossMessageButton;                     // +0x610
    ButtonPanel *m_historyButton;                     // +0x614
    ButtonPanel *m_scoutButton;                     // +0x618
    TextPanel *m_instructionsLabel;                       // +0x61c, Scenario Instructions
    TextPanel *m_hintsLabel;                       // +0x620, Hints
    TextPanel *m_victoryMessageLabel;                       // +0x624, Victory
    TextPanel *m_lossMessageLabel;                       // +0x628, Loss
    TextPanel *m_historyLabel;                       // +0x62c, History
    TextPanel *m_scoutLabel;                       // +0x630, Scout
    TextPanel *m_messageStringIdLabel;                       // +0x634, String Table
    Panel *m_messageStringIdEdit;                           // +0x638
    TextPanel *m_pregameCinematicLabel;                       // +0x63c, Pregame Cinematic
    TextPanel *m_victoryCinematicLabel;                       // +0x640, Victory Cinematic
    TextPanel *m_lossCinematicLabel;                       // +0x644, Loss Cinematic
    TextPanel *m_instructionMapLabel;                       // +0x648, Scenario Instruction Map
    DropDownPanel *m_pregameCinematicDropDown;                   // +0x64c, the cinematics
    DropDownPanel *m_victoryCinematicDropDown;                   // +0x650
    DropDownPanel *m_lossCinematicDropDown;                   // +0x654
    DropDownPanel *m_instructionMapDropDown;                   // +0x658
    TextPanel *m_fullTechTreeLabel;                       // +0x65c, Full Tech Tree
    ButtonPanel *m_fullTechTreeCheckBox;                     // +0x660, a check box
    DropDownPanel *m_optionsPlayerDropDown;                   // +0x664
    TextPanel *m_testingDifficultyLabel;                       // +0x668, Testing Difficulty
    DropDownPanel *m_testingDifficultyDropDown;                   // +0x66c
    ButtonPanel *m_disableBuildingsButton;                     // +0x670, the disabled lists: buildings, units, technologies
    ButtonPanel *m_disableUnitsButton;                     // +0x674
    ButtonPanel *m_disableTechsButton;                     // +0x678
    TextPanel *m_disableKindLabels[3];                    // +0x67c, the captions beside the three kind buttons
    TextPanel *m_disabledKindTitle;                       // +0x688
    TextPanel *m_disabledListLabel;                       // +0x68c, Disabled List
    TextPanel *m_fullListLabel;                       // +0x690, Full List
    ListPanel *m_disabledList;                       // +0x694
    ScrollBarPanel *m_disabledListScrollBar;                  // +0x698
    ListPanel *m_fullList;                       // +0x69c
    ScrollBarPanel *m_fullListScrollBar;                  // +0x6a0
    ButtonPanel *m_disableAllButton;                     // +0x6a4, <<
    ButtonPanel *m_enableAllButton;                     // +0x6a8, >>
    ButtonPanel *m_disableButton;                     // +0x6ac, <
    ButtonPanel *m_enableButton;                     // +0x6b0, >
    ButtonPanel *m_setViewButton;                     // +0x6b4, Set View
    ButtonPanel *m_goToViewButton;                     // +0x6b8, Go to View
    char unk_gap_0x6bc[0x6dc - 0x6bc];
    TextPanel *m_player1NumberText;                       // +0x6dc, the players' numbers
    TextPanel *m_player2NumberText;                       // +0x6e0
    TextPanel *m_player3NumberText;                       // +0x6e4
    TextPanel *m_player4NumberText;                       // +0x6e8
    TextPanel *m_player5NumberText;                       // +0x6ec
    TextPanel *m_player6NumberText;                       // +0x6f0
    TextPanel *m_player7NumberText;                       // +0x6f4
    TextPanel *m_player8NumberText;                       // +0x6f8
    DropDownPanel *m_diplomacyPlayerDropDown;                   // +0x6fc
    TextPanel *m_allyLabel;                       // +0x700, Ally
    TextPanel *m_neutralLabel;                       // +0x704, Neutral
    TextPanel *m_enemyLabel;                       // +0x708, Enemy
    TextPanel *m_alliedVictoryLabel;                       // +0x70c, Allied Victory
    ButtonPanel *m_player1AllyButton;                     // +0x710, three stances a player
    ButtonPanel *m_player1NeutralButton;                     // +0x714
    ButtonPanel *m_player1EnemyButton;                     // +0x718
    ButtonPanel *m_player2AllyButton;                     // +0x71c
    ButtonPanel *m_player2NeutralButton;                     // +0x720
    ButtonPanel *m_player2EnemyButton;                     // +0x724
    ButtonPanel *m_player3AllyButton;                     // +0x728
    ButtonPanel *m_player3NeutralButton;                     // +0x72c
    ButtonPanel *m_player3EnemyButton;                     // +0x730
    ButtonPanel *m_player4AllyButton;                     // +0x734
    ButtonPanel *m_player4NeutralButton;                     // +0x738
    ButtonPanel *m_player4EnemyButton;                     // +0x73c
    ButtonPanel *m_player5AllyButton;                     // +0x740
    ButtonPanel *m_player5NeutralButton;                     // +0x744
    ButtonPanel *m_player5EnemyButton;                     // +0x748
    ButtonPanel *m_player6AllyButton;                     // +0x74c
    ButtonPanel *m_player6NeutralButton;                     // +0x750
    ButtonPanel *m_player6EnemyButton;                     // +0x754
    ButtonPanel *m_player7AllyButton;                     // +0x758
    ButtonPanel *m_player7NeutralButton;                     // +0x75c
    ButtonPanel *m_player7EnemyButton;                     // +0x760
    ButtonPanel *m_player8AllyButton;                     // +0x764
    ButtonPanel *m_player8NeutralButton;                     // +0x768
    ButtonPanel *m_player8EnemyButton;                     // +0x76c
    ButtonPanel *m_player1AlliedVictoryCheckBox;                     // +0x770, the players' allied victories
    ButtonPanel *m_player2AlliedVictoryCheckBox;                     // +0x774
    ButtonPanel *m_player3AlliedVictoryCheckBox;                     // +0x778
    ButtonPanel *m_player4AlliedVictoryCheckBox;                     // +0x77c
    ButtonPanel *m_player5AlliedVictoryCheckBox;                     // +0x780
    ButtonPanel *m_player6AlliedVictoryCheckBox;                     // +0x784
    ButtonPanel *m_player7AlliedVictoryCheckBox;                     // +0x788
    ButtonPanel *m_player8AlliedVictoryCheckBox;                     // +0x78c
    ButtonPanel *m_lockTeamsCheckBox;                     // +0x790, a check box
    TextPanel *m_lockTeamsLabel;                       // +0x794, Lock Teams
    ButtonPanel *m_playersChooseTeamsCheckBox;                     // +0x798, a check box
    TextPanel *m_playersChooseTeamsLabel;                       // +0x79c, Players Choose Teams
    ButtonPanel *m_randomStartPointsCheckBox;                     // +0x7a0, a check box
    TextPanel *m_randomStartPointsLabel;                       // +0x7a4, Random Start Points
    TextPanel *m_maxTeamsLabel;                       // +0x7a8, Max Number of Teams
    DropDownPanel *m_maxTeamsDropDown;                   // +0x7ac
    ListPanel *m_triggerList;                       // +0x7b0
    ScrollBarPanel *m_triggerScrollBar;                  // +0x7b4
    TextPanel *m_triggersTitle;                       // +0x7b8, Scenario Triggers
    ButtonPanel *m_triggerInfoButton;                     // +0x7bc, Info
    ButtonPanel *m_newTriggerButton;                     // +0x7c0, New
    ButtonPanel *m_deleteTriggerButton;                     // +0x7c4, Delete
    ButtonPanel *m_triggerUpButton;                     // +0x7c8, ^
    ButtonPanel *m_triggerDownButton;                     // +0x7cc, v
    ListPanel *m_conditionEffectList;                       // +0x7d0
    ScrollBarPanel *m_conditionEffectScrollBar;                  // +0x7d4
    TextPanel *m_conditionsEffectsTitle;                       // +0x7d8, Conditions && Effects
    ButtonPanel *m_conditionEffectUpButton;                     // +0x7dc, ^
    ButtonPanel *m_conditionEffectDownButton;                     // +0x7e0, v
    ButtonPanel *m_newConditionButton;                     // +0x7e4, New Cond
    ButtonPanel *m_newEffectButton;                     // +0x7e8, New Effect
    ButtonPanel *m_deleteConditionEffectButton;                     // +0x7ec, Delete
    TextPanel *m_sourcePlayerLabel;                       // +0x7f0, Source Player
    DropDownPanel *m_sourcePlayerDropDown;                   // +0x7f4
    TextPanel *m_triggerDescriptionLabel;                       // +0x7f8, Trigger Description
    Panel *m_triggerDescriptionEdit;                           // +0x7fc
    TextPanel *m_descriptionStringIdLabel;                       // +0x800, String Table ID
    Panel *m_descriptionStringIdEdit;                           // +0x804
    TextPanel *m_triggerNameLabel;                       // +0x808, Trigger Name
    Panel *m_triggerNameEdit;                           // +0x80c
    TextPanel *m_triggerStateLabel;                       // +0x810, Trigger Starting State
    ButtonPanel *m_triggerOnButton;                     // +0x814
    ButtonPanel *m_triggerOffButton;                     // +0x818
    TextPanel *m_triggerLoopingLabel;                       // +0x81c, Trigger Looping
    ButtonPanel *m_loopingYesButton;                     // +0x820
    ButtonPanel *m_loopingNoButton;                     // +0x824
    Panel *m_descriptionOrderEdit;                           // +0x828
    TextPanel *m_descriptionOrderLabel;                       // +0x82c, Description Order
    TextPanel *m_objectiveLabel;                       // +0x830, Display as Objective
    ButtonPanel *m_objectiveYesButton;                     // +0x834
    ButtonPanel *m_objectiveNoButton;                     // +0x838
    TextPanel *m_conditionTypeLabel;                       // +0x83c, Conditions List
    DropDownPanel *m_conditionTypeDropDown;                   // +0x840
    TextPanel *m_effectTypeLabel;                       // +0x844, Effects List
    DropDownPanel *m_effectTypeDropDown;                   // +0x848
    TextPanel *m_timerLabel;                       // +0x84c, Timer
    Panel *m_timerEdit;                           // +0x850
    ButtonPanel *m_setAreaButton;                     // +0x854, Set Area
    ButtonPanel *m_goToAreaButton;                     // +0x858, Go to Area
    ButtonPanel *m_setLocationButton;                     // +0x85c, Set Location
    ButtonPanel *m_goToLocationButton;                     // +0x860, Go to Location
    ButtonPanel *m_setObjectButton;                     // +0x864, Set Object
    ButtonPanel *m_goToObjectButton;                     // +0x868, Go to Object
    ButtonPanel *m_setObjectsButton;                     // +0x86c, Set Objects
    ButtonPanel *m_goToObjectsButton;                     // +0x870, Go to Objects
    ButtonPanel *m_setNextObjectButton;                     // +0x874, Set Next Object
    ButtonPanel *m_goToNextObjectButton;                     // +0x878, Go to Next Object
    TextPanel *m_objectListTypeLabel;                       // +0x87c, Object List Type
    DropDownPanel *m_objectListTypeDropDown;                   // +0x880
    TextPanel *m_objectListLabel;                       // +0x884, Object List
    DropDownPanel *m_objectListDropDown;                   // +0x888
    TextPanel *m_quantityLabel;                       // +0x88c, Quantity
    Panel *m_quantityEdit;                           // +0x890
    TextPanel *m_panelNumberLabel;                       // +0x894, Number
    Panel *m_panelNumberEdit;                           // +0x898
    TextPanel *m_technologyLabel;                       // +0x89c, Technologies
    DropDownPanel *m_technologyDropDown;                   // +0x8a0
    TextPanel *m_targetPlayerLabel;                       // +0x8a4, Target Player
    DropDownPanel *m_targetPlayerDropDown;                   // +0x8a8
    TextPanel *m_attributeLabel;                       // +0x8ac, Attributes List
    DropDownPanel *m_attributeDropDown;                   // +0x8b0
    TextPanel *m_tributeLabel;                       // +0x8b4, Tribute List
    DropDownPanel *m_tributeDropDown;                   // +0x8b8
    TextPanel *m_triggerChoiceLabel;                       // +0x8bc, Trigger List
    DropDownPanel *m_triggerChoiceDropDown;                   // +0x8c0
    TextPanel *m_soundFileLabel;                       // +0x8c4, Sound File
    DropDownPanel *m_soundFileDropDown;                   // +0x8c8
    DropDownPanel *m_wavFileDropDown;                   // +0x8cc
    TextPanel *m_soundIdLabel;                       // +0x8d0, Sound Resource ID
    Panel *m_soundIdEdit;                           // +0x8d4
    TextPanel *m_effectMessageLabel;                       // +0x8d8, Message
    Panel *m_effectMessageEdit;                           // +0x8dc
    TextPanel *m_effectMessageIdLabel;                       // +0x8e0, String Table ID
    Panel *m_effectMessageIdEdit;                           // +0x8e4
    TextPanel *m_diplomacyStateLabel;                       // +0x8e8, Diplomacy State
    DropDownPanel *m_diplomacyStateDropDown;                   // +0x8ec
    TextPanel *m_aiTriggerLabel;                       // +0x8f0, AI Trigger Number
    DropDownPanel *m_aiTriggerDropDown;                   // +0x8f4
    TextPanel *m_aiSignalLabel;                       // +0x8f8, AI Signal Value
    DropDownPanel *m_aiSignalDropDown;                   // +0x8fc
    TextPanel *m_objectGroupLabel;                       // +0x900, Object Group
    DropDownPanel *m_objectGroupDropDown;                   // +0x904
    TextPanel *m_objectTypeLabel;                       // +0x908, Object Type
    DropDownPanel *m_objectTypeDropDown;                   // +0x90c
    TextPanel *m_difficultyLevelLabel;                       // +0x910, Difficulty Level
    DropDownPanel *m_difficultyLevelDropDown;                   // +0x914
    TextPanel *m_inverseConditionLabel;                       // +0x918, Inverse Condition
    ButtonPanel *m_inverseConditionCheckBox;                     // +0x91c, a check box
    TextPanel *m_attackStanceLabel;                       // +0x920, Set Attack Stance
    DropDownPanel *m_attackStanceDropDown;                   // +0x924
    int unk_0x928;                              // +0x928, 200
    unsigned long unk_0x92c;                    // +0x92c, a time
    int unk_0x930;                              // +0x930, 1000
    unsigned long unk_0x934;                    // +0x934, a time
    int unk_0x938;                              // +0x938
    int unk_0x93c;                              // +0x93c
    int unk_0x940;                              // +0x940
    char unk_gap_0x944[0x948 - 0x944];
    // +0x948: a request to join a lobby (the lobbies' +0x30) closes the
    // editor's menu dialog (a lambda of the constructor).
    Callback<void, unsigned long long> m_lobbyJoinRequest;
    int m_messageIndex;                              // +0x980, 0 from 0x66f4e0
    // +0x984: the comm handler set up for the editor's game options while
    // the editor lives.
    std::shared_ptr<GameScope> m_gameScope;
    char unk_gap_0x98c[0x990 - 0x98c];
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x27c) == 0x27c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_pickedAreaAndLocation) == 0x2a4, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_pickedObjectIds) == 0x2bc, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_validTextStyle) == 0x2dc, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_invalidTextStyle) == 0x2f4, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_savedDifficulty) == 0x334, "");
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x340) == 0x340, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_currentTab) == 0x310, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_isChanged) == 0x33c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_mainView) == 0x344, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_performancePanel) == 0x384, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_playerCountDropDown) == 0x46c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_selectedObject) == 0x558, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_pickedObjectId) == 0x298, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_pickedNextObjectId) == 0x2a0, "");
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x928) == 0x928, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_unitButtonShape) == 0x55c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_buildingIconShapes) == 0x560, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_messageEdit) == 0x600, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_lobbyJoinRequest) == 0x948, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_gameScope) == 0x984, "");
// The members 0x6754c0 empties (the first and last of each run).
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x280) == 0x280, "");
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x2c8) == 0x2c8, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_chosenTriggerLine) == 0x2cc, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_disabledListKind) == 0x324, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_mapTabButton) == 0x354, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_helpButton) == 0x380, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_blankMapButton) == 0x388, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_playersTabPlayerDropDown) == 0x468, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_startingAgeDropDown) == 0x470, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_foodLabel) == 0x478, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_otherCategoryButton) == 0x554, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_selectedObjectPanel) == 0x578, "");
static_assert(offsetof(TRIBE_Screen_Sed, unk_0x57c) == 0x57c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_conquestCheckBox) == 0x580, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_customVictoryLabel) == 0x5d0, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_standardVictoryButton) == 0x5d8, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_customVictoryButton) == 0x5e8, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_scoreLabel) == 0x5f0, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_timeLimitDropDown) == 0x5fc, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_instructionsButton) == 0x604, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_disableTechsButton) == 0x678, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_suddenDeathLabel) == 0x5d4, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_suddenDeathButton) == 0x5ec, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_disableKindLabels) == 0x67c, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_disabledKindTitle) == 0x688, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_goToViewButton) == 0x6b8, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_player1NumberText) == 0x6dc, "");
static_assert(offsetof(TRIBE_Screen_Sed, m_attackStanceDropDown) == 0x924, "");
static_assert(sizeof(TRIBE_Screen_Sed) == 0x990, "");
#endif
