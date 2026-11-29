// gamescreen.h: the screen a game is played on (GameScreen, by RTTI; the old
// "scr_game"). Partly reconstructed: the class, its layout, its constructor
// and the function that adds its command-line options; the rest of its
// methods are declared (gamescreen.cpp says which it leaves).
//
// Original path: game/ui/gamescreen.cpp is the path the file's checks pass;
// that it has this header is assumed.
//
// The member names are the names the constructor gives the panels
// ("buttons[%d]", "time_panel", "mScorePanels[%d]", ...) where it gives one;
// every other name is ours.

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/screenpanel.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/ui/messagepanel.h"
#include "game/ui/tribepanelbutton.h"
#include "game/ui/tribepanelinven.h"
#include "game/ui/tribepanelobject.h"
#include "game/ui/tribepanelperformance.h"
#include "game/ui/toolboxpanel.h"
#include "game/ui/tribepaneltime.h"
#include "pauserequest.h"
#include "tvw_dmap.h"
#include "tvw_main.h"

class CommandLine;
class DropDownPanel;
class SoundTrigger;
class TDrawArea;
class TextPanel;
class TShape;
class RGE_Static_Object;
class Sound;
class World;
struct TrainableUnit;

namespace ui {
class Font;
}

// Not reconstructed yet.

// 0x10 bytes made with a number (class not known): +0x4 is whether the
// number is not 3.
class WatchingViewOptions {
public:
    WatchingViewOptions(int value);                                             // 0x7d4760

    // 0x6c91d0: the fog of war button's state kept (0 always; another
    // unless +0xc is 3). Its code lies among GameScreen's; 0x6c96b0 does
    // the same with its own lines.
    void setFogState(int state);

    int m_demoLoopState;
    int m_fogState;
    int unk_0x8;
    int m_visibilityMode;
};

// A bar of hit points (HealthBarDrawable, by RTTI; 0x10 bytes): the part
// of its width the value takes of the most in the colour LifeBarHealthy,
// the rest in LifeBarDamaged. Its code lies at the end of gamescreen.cpp's;
// the panel of the selected object draws one.
class HealthBarDrawable : public ui::Drawable {
public:
    HealthBarDrawable(int value, int maximum);                          // 0x6cc6e0
    void Draw(ui::DrawContext *context, const ui::Rect &area) override; // slot 2, 0x6cc760
    // The value and the most it can be. Its code is shared with
    // RGE_Active_Sprite's slot 3 (0x6cc810), which the linker folded with it.
    void setValues(int value, int maximum);                             // 0x6cc810

    int m_value;                                                        // +0x8
    int m_maximum;                                                      // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(HealthBarDrawable) == 0x10, "");
#endif

// 0x1390 bytes, a class /sdl zeroes before its constructor. Its own virtual
// table (0x9d5300) overrides fifteen of Panel's slots and adds none.
class GameScreen : public ScreenPanel {
public:
    // "Game Screen": the views, the panels of the selection, the buttons,
    // the texts and the message panels.
    GameScreen();                                                       // 0x6b35b0
    // Stops the music of the game, keeps the views' flags and the screen's
    // +0x2c4 in the player's profile, and frees what the screen holds.
    ~GameScreen() override;                                             // 0x6b7fc0 (0x6b88c0 deleting)

    void draw() override;                                               // slot 15, 0x6c0de0
    int handle_update() override;                                       // slot 17, 0x6c3310
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 18, 0x6cc590
    void parent_resized(const ui::Rect &area) override;                 // slot 19, 0x6c4470
    int handle_paint() override;                                        // slot 20, 0x6c2e40
    int handle_user_command(WPARAM wParam, LPARAM lParam) override;     // slot 24, 0x6c1b40
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6c2890
    int handle_mouse_up(unsigned char button, int x, int y, int control, int shift) override;   // slot 29, 0x6c2db0
    int handle_mouse_dbl_click(unsigned char button, int x, int y, int control, int shift) override; // slot 30, 0x6c2880
    int handleMouseWheel(const MouseWheel &wheel) override;             // slot 31, 0x6c18f0
    int handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam) override; // slot 33, 0x6c2dc0
    int key_down_action(int key, short count, int alt, int control, int shift) override; // slot 46, 0x6c38a0
    void on_focus(unsigned char focused) override;                               // slot 48, 0x6c3860
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6b8f60

    // Loads a shape of a name and resource into *shape; false when it is not
    // there.
    bool load_shape(ref_ptr<TShape> *shape, const char *name, int resourceId);   // 0x6b88f0
    // The game's title and a text (0x6cbf80); a message of a kind in two
    // colours in the first message panel (0x6cbed0).
    void showWindowTitle(const char *title, const char *text);
    void showColoredMessage(int kind, const char *text, int color1, int color2);
    // Told of a saved game being made (the autosave) and that it is done.
    void showSaveProgress(int saving, const char *name, int done);
    // A scenario's instructions shown in one of the three instruction
    // panels, for a number of seconds (trigger.cpp's effect).
    // 0x6ba370 (a trigger's effect): one of the instruction panels (0 to 2,
    // another does nothing) cleared.
    void clearInstructions(unsigned int panel);
    void showInstructions(const char *text, const char *soundName, int seconds, unsigned int panel); // 0x6bf910
    // 0x6c36e0: refreshes the panels of the selection: when the selected
    // object changed, the editor's frame let go, the game's mode reset and
    // the gather point's flag shown for a building of the player's.
    void updateSelection();
    // 0x6bfc40: what a command button (or the selected object's panel,
    // with `alternate` 1) does: the command and its value the button keeps;
    // `alternate` is set for the right button. While a game is watched,
    // only the commands of the view, the map and the menus.
    void doCommand(int command, int value, int alternate);
    // What the commands do (the command's number after each); written:
    // researchTech (0x11), trainUnit (0x12, 0x71), placeBuilding (0x13),
    // pickOrderTarget (1), deleteSelected (0x14, 0xa7), packSelection
    // (0x6e), unpackSelection (0x6f), marketTrade (0x7f to 0x86 and 0xaf to
    // 0xb6, with 1 and 5), the main view's target modes askPlaceTarget (7),
    // askHealTarget (0x1c), askConvertTarget (0x1d), askAttackTarget
    // (0x1e), askRepairTarget (0x1f), askGuardTarget (0x24),
    // askFollowTarget (0x25), askScoutPlace (0x27), askSiegeTowerUnloadPlace
    // (0xb7), askMoveTarget (2), askWaypoints (0x26), askMode6eTarget
    // (0x4f), askWaypointsAlt (0x5a), and at 0x6ba8e0 (3), 0x6beb80 (5),
    // 0x6bd7c0 (8), 0x6befe0 (9), 0x6bda60 (0xc), 0x6ba710 (0x17), 0x6bf010 (the stances 0x21, 0x22,
    // 0x16, 0x23), at 0x6beca0 (0x19 to 0x1b, 0x96), 0x6bc9c0 (0x9f),
    // 0x6bc990 (0xa0), 0x6bc7b0 (0xd, the chat), 0x6bc900 (0xe, the
    // diplomacy), 0x6bd380 (0x2f), 0x6bd710 (0x30), 0x6bca00 (0x32),
    // 0x6be9d0 (0x33), 0x6beaa0 (0x34), 0x6ba420 (0x50), 0x6bdb20 (0x7d),
    // 0x6bdbd0 (0x7e), 0x6bebb0 (0x95, the tech tree), 0x6bd5e0 (0xa1, the
    // idle villager); with an argument: 0x6cc4a0 (0x4d, 0x4e), at 0x6ba7c0
    // (0x3b, 0x58), 0x6bf5f0 (0x51, 0x52: -45 and 45), 0x6bcc60 (0x53 to
    // 0x57, the formations) and 0x6ba4b0 (0xad, 0xae, the mill's farms).
    // The selection's target picked by the next click (mode 5).
    void pickOrderTarget();
    // The colours of a chat line from its start (a player colour's tag, or
    // "@#"/"@$" and a comm player's number), the text moved past it.
    void chatLineColors(char **text, unsigned char *color, unsigned char *background); // 0x6bf720
    void askMoveTarget();
    void FUN_006ba8e0();
    void stopSelection();
    void askPlaceTarget();
    void FUN_006bd7c0();
    void ungroupSelection();
    void toggleBuildingsPage();
    void showChatDialog();
    void showDiplomacyDialog();
    // The first deletable selected object cancelled.
    void deleteSelected();
    void askAttackGroundTarget();
    void askHealTarget();
    void askConvertTarget();
    void askAttackTarget();
    void askRepairTarget();
    void askGuardTarget();
    void askFollowTarget();
    void askWaypoints();
    void askScoutPlace();
    void sendSelectionToOtherPoint();
    void sendSelectionToRetreatPoint();
    void askSignalPlace();
    void askGatherPoint();
    void FUN_006beaa0();
    void askMode6eTarget();
    void aboutFaceFormation();
    void askWaypointsAlt();
    // The unit orders 1 and 2 of the selection.
    void packSelection();
    void unpackSelection();
    void moveViewToOtherPoint();
    void moveViewToRetreatPoint();
    void showTechTree();
    void dropRelic();
    void FUN_006bc990();
    void nextIdleVillager();
    void askSiegeTowerUnloadPlace();
    // 0x6be390
    void researchTech(unsigned short tech);
    // 0x6becd0
    void trainUnit(int master, short count);
    // 0x6baf30
    void placeBuilding(int master);
    void setStance(unsigned char stance);
    void setSelectionTradeAttribute(int value);
    void ungarrisonBuildings(int command, int value);
    void disbandFormation(int value);
    void rotateFormation(int angle);
    void setFormation(int value);
    // The market's buttons.
    void marketTrade(int command, int count);
    void queueFarms(int count);
    // 0x6c1290: the next idle villager after an object's number (the
    // command 0xa1); 0x6c3640, 0x6b95e0: whether a number is in one of the
    // two lists (+0x2c8, +0x6b4), and one added to it.
    RGE_Static_Object *findIdleVillager(int after);
    // 0x6c10c0: the same for the next idle military unit (the commands
    // 0x2e, 0x2f).
    RGE_Static_Object *findIdleMilitary(int after);
    bool isCarrierFound(int id, int which);
    void addFoundCarrier(int id, int which);
    // 0x6c9670: the diplomacy button's flash on or off.
    void setDiplomacyFlash(bool flash);
    // 0x6c1cf0: its work of a frame: the world's turns (one, or two in a
    // multiplayer game that falls behind; a replay's by its file's times),
    // the end of a game shown, and the panels' clocks.
    void runTurns();
    // 0x6bc610: the game's mode back to 0 (the main view's followed objects
    // let go), or the selection's buttons again (or the selection emptied,
    // 0x6bf210) when it is 0; nothing while the main view may not scroll.
    void cancelCommand();
    // 0x6bf210: the viewed player's selection emptied and its groups
    // cleared, when the main view may scroll (the game screen's, by the
    // global; `this` is not used).
    void clearSelection();
    // 0x6bf260: the viewed player's view moved to the middle of its
    // selection (their carriers for those carried) or to its selected
    // object, when the main view may scroll (`this` is not used).
    void centerViewOnSelection();
    // 0x6c36c0: whether the restart button is there and shown.
    int isRestartButtonShown();
    // Told of a change of the game's mode.
    void onGameModeChanged(int oldMode, int newMode);
    // 0x6ba2e0: whether the player may give orders (every command and view
    // click asks): not while a multiplayer game is held paused.
    bool canTakeOrders();
    // What the constructor calls of the screen's own; 0x6be050: the world
    // seen from another player (the watching player's choice).
    void setTimeDisplayOn(bool value);                                      // 0x6ba390
    void setScoreDisplay(bool value, int kind);                            // 0x6be490
    void viewAsPlayer(WorldPlayerIndexIncludingGaia player);           // 0x6be050
    // 0x6bf250: the map view's +0x1ac.
    void setStatisticsKind(int value);
    // The hot key of a command (a virtual key, with 0x10000000 for shift,
    // 0x40000000 for control and 0x20000000 for alt), its text into `text`.
    // The shapes of the buildings' icons of the viewed player's culture, and
    // of the units' icons (the panel of the selected object's garrison).
    TShape *getBuildingShape();                                         // 0x6c1470
    TShape *getCommandShape();                                          // 0x6c1490, btncmd.shp
    TShape *getTechShape();                                             // 0x6c14a0, btntech.shp
    TShape *getUnitShape();                                             // 0x6c14b0
    unsigned int getCommandHotKey(int command, int id, char *text);         // 0x6c14c0
    // A new line of the chat (by its number) shown in the chat's panels
    // (Game's listener of the chat).
    void showChatLine(int line);                                        // 0x6c15e0
    void onWatchingPlayerChosen(int value);                                       // 0x6c4400
    // 0x6c56b0: the player of an index (none for g_nullWorldPlayerIndex) shown in the
    // views and panels; for a civilization or a width not shown yet, its
    // colours and shapes of the interface.
    void setShownPlayer(WorldPlayerIndexIncludingGaia player);
    // 0x6b9660: the age panel shows the viewed player's age (its
    // attribute 6, kept at +0x11c0), without background or border.
    void refreshAgePanel();
    // 0x6b96f0: whether one of the viewed player's selected objects is of
    // the master types 40 to 80 and its slot 90 is clear.
    int canStopSelection();
    // 0x6b9760: the command button (0 to 13) of a master's button number
    // (1 to 14, or 15 to 28 for the second page), 0 for another.
    short getButtonSlot(unsigned char buttonId);
    // 0x6b9f40: a trainable unit's button text into `text`: the text of
    // `nameId`, followed by its costs in brackets when it has some (of the
    // first four resources); `unused` is not read. Returns `text`.
    char *formatNameWithCost(char *text, TrainableUnit *unit, int unused, int nameId);
    void clearFoundCarriers(int which);                                       // 0x6c5db0
    // A recorded game's chapter read (TCommCommandLog::loadChapter): before
    // it (0x6cc3d0), the screen pushed again, the program set to mode 0
    // (its mode kept, +0x12d8), the views let go of the world and its
    // particles, the clocks' players kept (+0x12dc) and taken off; after it
    // (0x6c5ce0), the views given the new world, the viewed player shown,
    // the clocks given their players back, the recorded game's controls set,
    // the gather point's particle made again and the mode set back.
    void beginChapterLoad();                                            // 0x6cc3d0
    void endChapterLoad();                                              // 0x6c5ce0
    // 0x6c5e00: the top bar's buttons given their hot keys again.
    void refreshHotKeys();
    // 0x6c60e0: +0xd7a cleared, then the commands' buttons (0x6c6490).
    void FUN_006c60e0();
    // 0x6c6040: the first 15 buttons given no command, enabled, without
    // their second text, of the game's look and sound and in state 0; the
    // panels at +0xbd0 and +0xbd4 hidden.
    void clearCommandButtons();
    void refreshCountdownClocks();                                                // 0x6c60f0
    // 0x6c6380: the first message panel cleared.
    void clearMessage();
    void resetHelp();                                                // 0x6c6390
    // 0x6c63e0: while the world's +0x224 is set, the scores of the map
    // view's +0x1ac (0, 1 or 2): 0x6c7aa0, 0x6c6a40 or 0x6c89b0.
    void refreshScores();
    // The in-game menu's answers. Quit, 0x6c5cc0: the window's close asked
    // for (0xaf3d94), the screen deleted and the game's quit (0x639360).
    // Resign, 0x6c6430: +0x11e8 set and the viewed player resigns as this
    // computer's player. Restart, 0x6c6470: the screen deleted and the
    // game's 0x6350c0. Save, 0x6cbbf0 (`quit` to quit after): the save
    // screen, or a multiplayer game's save through the comm handler. Load,
    // 0x6cb9d0 (the question's yes): the open file screen of the saved
    // games.
    void quitGame();
    void resignGame();
    void restartGame();
    void openLoadScreen();
    void openSaveScreen(bool quit);
    // The quick chat dialog (the command 0x14, not while watched), a group
    // of units selected (`replace`) or added (the group keys), the frame
    // rate shown or not (Alt+F5).
    void openQuickChat();                                               // 0x6be150
    void selectGroup(int group, int replace);                           // 0x6be980
    void toggleFrameRate();                                             // 0x6bcfd0
    // What key_down_action's hotkeys ask: the game's speed up or down
    // (0x15, 0x16), the next idle military unit (0x2e, 0x2f), the next
    // building of a kind (the commands 0x1c to 0x33 with a number of their
    // own), the chat a page back or on (0x1f with -1, 0x20 with 1), the
    // hotkeys 0 to 9 (0x6bd7f0, 0 as 10: the viewed player's 0x74f0c0 with
    // it).
    void changeGameSpeed(int faster);                                   // 0x6bd050
    void nextIdleMilitary();                                            // 0x6bd430
    void selectNextBuilding(int key);                                   // 0x6be710
    void scrollChat(int step);                                          // 0x6c6550
    void assignGroup(int value);
    // Whether a player's line of the scores shows its relics (the world's
    // +0x29b set and its attribute 7 above 0), and its wonders (master
    // 0x114; none while the game world's +0x210 is set).
    bool showsRelics(int player);                                       // 0x6c3570
    int wonderCount(int player);                                        // 0x6c35b0
    // 0x6c6a40: the viewed player's military by kind (kind 1).
    void showMilitaryCounts();
    // 0x6ba240: how many finished objects of the masters the viewed
    // player has.
    int countFinished(std::vector<unsigned int> masters);
    // 0x6c7aa0: the scores by player, with their teams' (kind 0).
    void showPlayerScores();
    // 0x6c89b0: the viewed player's units by what they do, and the
    // market's prices (kind 2).
    void showUnitCounts();
    // The commands' buttons for the selection (0x6c6490), by its kind.
    void refreshCommandButtons();
    // 0x6bdc80: the buttons for nothing selected: the first 15 cleared
    // (0x6c6040) and hidden. The buttons of the other kinds: a villager's
    // two pages of buildings (0x6ba900, 0x6bac30), the formations
    // (0x6bcd60), the delete button's page (0x6be230).
    // 0x6c9dc0: the general ones (the units'); 0x6bb100: a building's.
    void showNoSelectionButtons();
    void showEconomicBuildings();
    void showMilitaryBuildings();
    void showFormationButtons();
    void showBuildingButtons();
    void showDeleteButtons();
    // 0x6bdf20: the placement modes' buttons (game modes 7, 0x15, 0x6f).
    void showPlacementButtons();
    void showSelectionButtons();
    // 0x6c9200: a command button (`slot`, of the first 29) given a
    // command: a frame of a shape, the notification (notificationId and
    // Value), its help text and number, the command, +0x618 (colorTable),
    // the button's label (name, nameWithCost: a text or null), disabled;
    // returns the slot. 0x6bf840: the buttons given no command hidden.
    short setCommandButton(TShape *shape, short slot, short frame, int notificationId, int notificationValue, LocalizedString help,
                       int helpId, int command, int colorTable, const char *name, const char *nameWithCost, int disabled);
    void hideUnusedButtons();
    // A button's text and hot key: the game's text of a notification (or
    // the hot key's given), and the command it keeps (+0xb40).
    void setButtonTextAndHotKey(TRIBE_Panel_Button *button, int type, int id, int id2, const char *hotKey,
                      int command);                                     // 0x6c9470
    // 0x6c96b0: the controls of a recorded game (shown, laid out, set).
    void refreshReplayControls();
    // 0x6bca80: the map's fog toggled, as the fog of war button does;
    // 0x6bf490: the map's visibility the same way.
    void toggleFogOfWar();
    void toggleVisibility();
    // What handle_update calls in modes 1 and 3: 0x6c3080, the sound of
    // the terrain most drawn (one of its files at random, every 20 seconds
    // while none plays; one playing is faded out after 6 seconds, checked
    // every second), unless the option NOTERRAINSOUND is given; and
    // 0x6c28f0. Then 0x6c1b50 while +0x1270 is set, and 0x6c1b90.
    void playTerrainSound();
    void updateHelp();
    // The game's commands 0x17a2 and 0x17a3 (Game::action_user_command): the
    // text "paused" (0x2329) shown over the main view (0x6c3030), and hidden
    // again (0x6c3060).
    void showPauseText();
    void hidePauseText();
    // 0x6b9790: what the help is for under a point (+0xda0 to +0xdc0).
    void findHelpAt(int x, int y);
    void flashDiplomacyButton();
    void flashObjectivesButton();
    // What wnd_proc calls for Alt+F10 (0x6bd9c0, the menu; the command
    // 0xf) and Pause (0x6bddd0).
    void showInGameMenu();
    void togglePause();
    void showAdvancedButtons();                                                // 0x6cbf00
    // What Game's slot 15 (the notifications) asks of the screen: a notice
    // into the chat (0x6bfc10: the chat's 0x8037b0 with no sender), two
    // flags (0x6c9650: +0x12c2 and +0x12c1), and what a market price's
    // change shows (0x6cc070).
    void addChatNotice(const char *text, int unk);
    void FUN_006c9650(char unk1, char unk2);
    void refreshMarketButtons(int attribute);

    int unk_0x27c;                                      // +0x27c
    int unk_0x280;                                      // +0x280
    int unk_0x284;                                      // +0x284
    int unk_0x288[5];                                   // +0x288
    int unk_0x29c[5];                                   // +0x29c
    char unk_0x2b0[0x14];                               // +0x2b0
    int m_scoreMode;                                      // +0x2c4, the kind 0x6be490 takes (0, 2, 3); the profile keeps it as mScoreMode
    int m_idleVillagerCarriers[250];                                 // +0x2c8, emptied by 0x6c5db0(0)
    int m_idleVillagerCarrierWriteIndex;                                      // +0x6b0
    int m_idleMilitaryCarriers[250];                                 // +0x6b4, emptied by 0x6c5db0(1)
    int m_idleMilitaryCarrierWriteIndex;                                      // +0xa9c
    ref_ptr<TShape> m_interfaceShape;                          // +0xaa0, game_b%d.slp of the player's civilization
    ref_ptr<TShape> m_buttonBorderShapeA;                          // +0xaa4, btnbrda2.shp
    ref_ptr<TShape> unk_0xaa8;                          // +0xaa8
    ref_ptr<TShape> m_buttonBorderShapeB;                          // +0xaac, btnbrdb2.shp
    ref_ptr<TShape> m_buttonBorderShapeC;                          // +0xab0, btnbrdc2.shp
    ref_ptr<TShape> m_commandShape;                     // +0xab4, btncmd.shp
    ref_ptr<TShape> m_techShape;                        // +0xab8, btntech.shp
    ref_ptr<TShape> m_unitShape;                        // +0xabc, ico_unit.shp
    ref_ptr<TShape> m_buildingShapes[6];                // +0xac0, ico_bld2.shp in the last five, the first the second's
    ref_ptr<TShape> unk_0xad8;                          // +0xad8
    ref_ptr<TShape> m_gameButtonShape;                  // +0xadc, btngame.shp
    ref_ptr<TShape> m_gameButtonShape2x;                // +0xae0, btngame2x.shp
    ref_ptr<TShape> m_gameShape;                        // +0xae4, ico_game.shp
    ref_ptr<TShape> m_cursorShape;                      // +0xae8, mcursors.shp
    ref_ptr<TShape> m_meetShape;                        // +0xaec, meet.shp
    ref_ptr<TShape> m_miscShape;                        // +0xaf0, ico_misc.shp
    ref_ptr<TShape> m_mapShapeB;                        // +0xaf4, icomap_b.slp
    ref_ptr<TShape> m_mapShapeC;                        // +0xaf8, icomap_c.slp
    ref_ptr<TShape> m_mapShapeD;                        // +0xafc, icomap_d.slp
    ref_ptr<TShape> m_logoShape;                        // +0xb00, c_logo.slp
    TRIBE_Main_View *m_mainView;                        // +0xb04, "TRIBE_Main_View"
    TRIBE_Diamond_Map_View *m_mapView;                  // +0xb08, "Diamond_Map_View"
    TRIBE_Panel_Inven *m_inventoryPanel;                // +0xb0c, "Panel_Inven"
    TRIBE_Panel_Object *m_objectPanel;                  // +0xb10, "Panel_Object"
    TRIBE_Panel_Button *m_buttons[29];                  // +0xb14, "buttons[%d]"
    WatchingViewOptions *m_watchingViewOptions;                             // +0xb88
    TRIBE_Panel_Button *m_restartButton;                // +0xb8c
    TRIBE_Panel_Button *m_viewlockButton;               // +0xb90
    TRIBE_Panel_Button *m_fogOfWarButton;               // +0xb94
    TRIBE_Panel_Button *m_demoloopButton;               // +0xb98
    TRIBE_Panel_Button *m_pauseButton;                  // +0xb9c
    TRIBE_Panel_Button *m_speedupButton;                // +0xba0
    TRIBE_Panel_Button *m_extraSpeedupButton;           // +0xba4
    TRIBE_Panel_Button *m_slowdownButton;               // +0xba8
    TRIBE_Panel_Button *m_defaultSpeedButton;           // +0xbac
    TRIBE_Panel_Button *m_prevChapterButton;            // +0xbb0
    TRIBE_Panel_Button *m_nextChapterButton;            // +0xbb4
    int unk_0xbb8;                                      // +0xbb8
    ref_ptr<TShape> m_recordButtonsShape;               // +0xbbc, RECOBUTT.SLP
    int unk_0xbc0;                                      // +0xbc0
    Panel *m_viewlockTitle;                             // +0xbc4
    Panel *m_fogOfWarTitle;                             // +0xbc8
    Panel *m_demoloopTitle;                             // +0xbcc
    Panel *m_sellLabel;                                   // +0xbd0
    Panel *m_buyLabel;                                   // +0xbd4
    Handle<DropDownPanel> m_watchingPlayerDrop;         // +0xbd8
    TMessagePanel *m_textLinePanel;                     // +0xbe4
    int unk_0xbe8;                                      // +0xbe8
    Panel *m_rolloverHelpPanel;                         // +0xbec
    Panel *m_quitMessagePanel;                          // +0xbf0
    TRIBE_Panel_Time *m_timePanel;                      // +0xbf4
    TRIBE_Panel_Performance *m_perfPanel;               // +0xbf8
    TRIBE_Panel_Time *m_countdownClocks[10];            // +0xbfc, "countdown_clock[%d]"
    TextPanel *m_treatyCountdown;                       // +0xc24
    TMessagePanel *m_messagePanels[6];                  // +0xc28, "message_panel" to "message_panel6"
    TMessagePanel *m_chatPanels[8];                     // +0xc40, "chat_panel[%d]"
    TextPanel *m_chatWordWrapPanel;                     // +0xc60
    int m_chatPanelCount;                               // +0xc64, 8
    ToolBoxPanel *m_toolBox;                            // +0xc68
    TextPanel *m_agePanel;                              // +0xc6c
    Panel *m_pauseText;                                 // +0xc70
    TextPanel *m_fpsPanel;                              // +0xc74
    std::array<Handle<TMessagePanel>, 15> m_scorePanels; // +0xc78, "mScorePanels[%d]"
    char unk_0xd2c[0x8];                                // +0xd2c
    TMessagePanel *m_instructionsPanels[3];             // +0xd34, "instructions_panel[%d]"
    Panel *m_objectivesChangedText;                     // +0xd40
    World *m_world;                                     // +0xd44
    int unk_0xd48;                                      // +0xd48
    unsigned int m_lastWorldUpdateTime;                             // +0xd4c, the time it was made
    int unk_0xd50;                                      // +0xd50, 333
    unsigned int unk_0xd54;                             // +0xd54, the time it was made
    int m_needsRedraw;                                      // +0xd58
    RGE_Static_Object *m_selectedObject;                       // +0xd5c, the selected object of the player shown
    short m_selectionCount;                                    // +0xd60, the selection's count of the player shown
    // +0xd64, +0xd68: what the selected building researches and trains
    // (calloc'd; WorldPlayer::getResearchableTechs, getTrainableUnits),
    // their counts at +0xd78 and +0xd76.
    TrainableUnit *m_researchableTechs;                 // +0xd64
    TrainableUnit *m_buildingUnits;                     // +0xd68
    TrainableUnit *m_trainableUnits;                    // +0xd6c, malloc'd (WorldPlayer::getTrainableUnits)
    void *unk_0xd70;                                    // +0xd70, malloc'd
    // +0xd74: the constructor clears it as a word; the trainable units'
    // count is its low half, the building's units' its high half.
    union {
        int unk_0xd74;                                  // +0xd74
        struct {
            short m_trainableCount;                     // +0xd74
            short m_buildingUnitCount;                  // +0xd76
        };
    };
    // +0xd78: the constructor clears it as a word (0x6b3fe6), like +0xd74:
    // the count of m_researchableTechs is its low half; its high half only
    // 0x6c60e0 clears (nothing written reads it).
    union {
        int unk_0xd78;                                  // +0xd78
        struct {
            short m_researchableTechCount;              // +0xd78
            short unk_0xd7a;                            // +0xd7a
        };
    };
    short unk_0xd7c;                                    // +0xd7c
    // The terrains' sounds (0x6c3080): how long between two (20 seconds),
    // when last checked, whether one plays and since when.
    unsigned int m_terrainSoundInterval;                // +0xd80
    unsigned int m_terrainSoundChecked;                 // +0xd84
    int m_terrainSoundPlaying;                          // +0xd88
    unsigned int m_terrainSoundStarted;                 // +0xd8c
    int m_helpMouseX;                                      // +0xd90
    int m_helpMouseY;                                      // +0xd94
    int m_helpRestStartTime;                                      // +0xd98
    int unk_0xd9c;                                      // +0xd9c, a help is shown
    Panel *m_helpPanel;                                   // +0xda0, the panel the help is for
    int unk_0xda4;                                      // +0xda4
    int unk_0xda8;                                      // +0xda8
    int m_isRolloverHelp;                                      // +0xdac
    int m_helpUnitOrTechId;                                      // +0xdb0
    bool m_helpIsTech;                                     // +0xdb4
    int m_helpStringId;                                      // +0xdb8
    int m_helpNameStringId;                                      // +0xdbc
    char m_helpText[0x400];                             // +0xdc0, the help shown (findHelpAt)
    int m_shownAge;                                     // +0x11c0
    int m_shownCulture;                                     // +0x11c4
    int m_interfaceWidth;                                     // +0x11c8
    int m_gameEndTime;                                     // +0x11cc
    int m_isEndRevealPending;                                     // +0x11d0
    int m_shownChatLineCount;                                     // +0x11d4
    int unk_0x11d8;                                     // +0x11d8, 100
    unsigned int unk_0x11dc;                            // +0x11dc
    int unk_0x11e0;                                     // +0x11e0, 1000
    unsigned int unk_0x11e4;                            // +0x11e4
    int m_hasResigned;                                     // +0x11e8
    int m_statisticsKind;                                     // +0x11ec
    int unk_0x11f0;                                     // +0x11f0
    int unk_0x11f4;                                     // +0x11f4
    int unk_0x11f8;                                     // +0x11f8
    int unk_0x11fc;                                     // +0x11fc
    int unk_0x1200;                                     // +0x1200
    int unk_0x1204;                                     // +0x1204
    int unk_0x1208;                                     // +0x1208
    int unk_0x120c;                                     // +0x120c
    int unk_0x1210;                                     // +0x1210
    int m_typedCheatLength;                                     // +0x1214
    // +0x1218: the letters typed with Ctrl, Alt and Shift held, the last 50
    // (key_down_action), each time tried as a cheat (Game's 0x634550).
    char m_typedCheat[0x34];                            // +0x1218
    int m_countdownClocksChanged;                                     // +0x124c, 1 from the constructor only
    int m_scoreRefreshInterval;                                     // +0x1250, 1000
    unsigned int m_lastScoreRefreshTime;                            // +0x1254
    int m_isFollowingSelection;                                     // +0x1258, nothing sets it yet (0)
    int m_isGameOver;                                     // +0x125c, the world's turn returned 1 or 4
    int m_isReplayFinished;                                     // +0x1260, set by the comm handler's callback
    ref_ptr<Sound> m_endSound;                          // +0x1264, won.wav or lost.wav at a game's end
    int m_lastSpeedChangeTime;                                     // +0x1268
    int m_lastPauseTime;                                     // +0x126c
    bool m_isDiplomacyFlashing;                                    // +0x1270
    int m_diplomacyFlashTime;                                     // +0x1274
    int m_objectivesFlashTime;                                     // +0x1278
    int m_groupKeyTime;                                     // +0x127c
    int m_lastGroupKeyTime;                                     // +0x1280
    int m_lastGroupKey;                                     // +0x1284
    int m_commandButtonsKind;                                     // +0x1288
    int unk_0x128c;                                     // +0x128c, 1 from the constructor: showChatLine's first-time branch is dead
    int m_hasNewChatLine;                                     // +0x1290
    int unk_0x1294;                                     // +0x1294
    int m_lastChatLine;                                     // +0x1298
    int unk_0x129c;                                     // +0x129c
    int unk_0x12a0;                                     // +0x12a0
    int m_chatScrollTopLine;                                     // +0x12a4
    int m_chatScrollBottomLine;                                     // +0x12a8
    bool m_resetChatScroll;                                    // +0x12ac
    int unk_0x12b0;                                     // +0x12b0
    int m_lastIdleVillagerId;                                     // +0x12b4
    int m_lastIdleMilitaryId;                                     // +0x12b8
    int unk_0x12bc;                                     // +0x12bc
    // +0x12c0: the constructor clears its two bytes as one; 0x6c9650 sets
    // +0x12c1 alone.
    union {
        short unk_0x12c0;                               // +0x12c0
        struct {
            char unk_0x12c0_low;
            char unk_0x12c1;                            // +0x12c1
        };
    };
    char unk_0x12c2;                                    // +0x12c2
    int unk_0x12c4;                                     // +0x12c4
    unsigned int unk_0x12c8;                            // +0x12c8
    ref_ptr<Sound> m_terrainSound;                      // +0x12cc, the terrain's sound playing (0x6c3080)
    int unk_0x12d0;                                     // +0x12d0
    int unk_0x12d4;                                     // +0x12d4
    int m_savedProgramMode;                                     // +0x12d8
    int m_clockPlayers[10];                             // +0x12dc, each countdown clock's player across a chapter's load
    int m_topBarHeight;                                     // +0x1304, the height of m_interfaceShape's frame 0
    int m_bottomBarHeight;                                     // +0x1308, and of its frame 1
    // The screen's three bands, set by parent_resized: the top bar, the
    // bottom bar and the main view's band between them.
    RECT m_topBarRect;                                    // +0x130c, the top bar
    RECT m_bottomBarRect;                                    // +0x131c, the bottom bar
    RECT m_viewBandRect;                                    // +0x132c, between them; what handle_paint clears
    float m_replayTimeLeft;                                   // +0x133c, the replay's time left over (0x6c1cf0)
    PauseRequest m_pauseRequest;                             // +0x1340
    Callback<void> m_replayEndedCallback;                          // +0x1358, on the comm handler's +0x34
};

// The game's screen while a game is on (0xaf3d90).
extern GameScreen *g_gameScreen;
// The flag of the selected building's gather point among the world's
// particles (0xaf3d98; master 0xb92, made by the game screen); none while
// no building with one is selected.
extern struct SpriteParticle *g_gatherPointFlag;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ToolBoxPanel) == 0x15c, "");
static_assert(offsetof(GameScreen, unk_0x27c) == 0x27c, "");
static_assert(offsetof(GameScreen, m_idleVillagerCarriers) == 0x2c8, "");
static_assert(offsetof(GameScreen, m_idleMilitaryCarrierWriteIndex) == 0xa9c, "");
static_assert(offsetof(GameScreen, m_interfaceShape) == 0xaa0, "");
static_assert(offsetof(GameScreen, m_buildingShapes) == 0xac0, "");
static_assert(offsetof(GameScreen, m_mainView) == 0xb04, "");
static_assert(offsetof(GameScreen, m_buttons) == 0xb14, "");
static_assert(offsetof(GameScreen, m_watchingViewOptions) == 0xb88, "");
static_assert(offsetof(GameScreen, m_recordButtonsShape) == 0xbbc, "");
static_assert(offsetof(GameScreen, m_watchingPlayerDrop) == 0xbd8, "");
static_assert(offsetof(GameScreen, m_textLinePanel) == 0xbe4, "");
static_assert(offsetof(GameScreen, m_countdownClocks) == 0xbfc, "");
static_assert(offsetof(GameScreen, m_chatPanels) == 0xc40, "");
static_assert(offsetof(GameScreen, m_scorePanels) == 0xc78, "");
static_assert(offsetof(GameScreen, m_instructionsPanels) == 0xd34, "");
static_assert(offsetof(GameScreen, m_world) == 0xd44, "");
static_assert(offsetof(GameScreen, m_researchableTechCount) == 0xd78, "");
static_assert(offsetof(GameScreen, unk_0xd7a) == 0xd7a, "");
static_assert(offsetof(GameScreen, unk_0xd7c) == 0xd7c, "");
static_assert(offsetof(GameScreen, unk_0xd9c) == 0xd9c, "");
static_assert(offsetof(GameScreen, m_helpText) == 0xdc0, "");
static_assert(offsetof(GameScreen, m_shownAge) == 0x11c0, "");
static_assert(offsetof(GameScreen, m_typedCheat) == 0x1218, "");
static_assert(offsetof(GameScreen, m_countdownClocksChanged) == 0x124c, "");
static_assert(offsetof(GameScreen, m_endSound) == 0x1264, "");
static_assert(offsetof(GameScreen, unk_0x12c0) == 0x12c0, "");
static_assert(offsetof(GameScreen, m_terrainSound) == 0x12cc, "");
static_assert(offsetof(GameScreen, m_replayTimeLeft) == 0x133c, "");
static_assert(offsetof(GameScreen, m_pauseRequest) == 0x1340, "");
static_assert(offsetof(GameScreen, m_replayEndedCallback) == 0x1358, "");
static_assert(sizeof(GameScreen) == 0x1390, "");
#endif

// Adds the category "GameScreen" and its options to the command line
// (0x6c36a0). The name is ours (game/ui/gamescreen.cpp says what it must
// sort between).
void installGameScreenOptions(CommandLine *commandLine);
