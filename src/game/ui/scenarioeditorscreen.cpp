// scenarioeditorscreen.cpp: the scenario editor's screen (TRIBE_Screen_Sed),
// its functions in front of 0x66ea40.
//
// Original path: not known; game/ui/scenarioeditorscreen.cpp is provisional
// (game/ui/scenarioeditorscreen1.cpp, a source path the executable keeps,
// is another of the editor's files, at 0x66ea40). Partly reconstructed: the
// screen's name and the text the static initialiser 420 (0x422750) makes,
// which lie together (0xaae080, 0xaae084); the constructor, the destructor
// and the functions the editor's first frames reach.
//
// The instances of ucs2utf8.h's CopyText in front of the constructor
// (0x664d80 to 0x664dc0) are claimed here: tribepanelbutton.cpp and tchat.cpp
// call them.
//
// What lies in the span and is not written here, because it is the
// standard library's or an inline function's copy kept out of line: at
// 0x664de0, 0x664e50, 0x664f60 and 0x665d00, a std::vector of 0x18-byte
// elements built from an initializer list (its destruction of
// a range, its constructor, its copy of a range and its _Tidy); at
// 0x665070, PanelHelp's constructor from a String (engine/ui/panel.h); at
// 0x665100, a copy of three 0x18-byte values; the std::function
// implementations of the lambdas, from 0x6661c0 to 0x666360.

#include "game/ui/scenarioeditorscreen.h"

#include "aspritelist.h"

#include "engine/filesystem/filepath.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <vector>
#include <windows.h>

#include "Decomp/Placeholders.h"
#include "dmap.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/editpanel.h"
#include "game/ui/scenarioeditorpanelobject.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/uicolor.h"
#include "game/ai/aiscripts.h"
#include "game/baseworld.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/dlcpackageterrain.h"
#include "game/dlc/gamedataset.h"
#include "game/filetypes/gamefiletype.h"
#include "game/game.h"
#include "game/gamescope.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "game/ui/mainmenuscreen.h"
#include "game/ui/messagepanel.h"
#include "game/ui/scenariocreatedialog.h"
#include "game/ui/statusmessage.h"
#include "game/ui/tribedialogsedmenu.h"
#include "unit.h"
#include "tmasterobject.h"
#include "game/dlc/dlcpackageunit.h"
#include "game/ui/tribepanelperformance.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayergaia.h"
#include "m_s_obj.h"
#include "map.h"
#include "ucs2utf8.h"
#include "mapsize.h"
#include "playermapinfo.h"
#include "techtree.h"
#include "terrain.h"
#include "terraintables.h"
#include "stat_obj.h"
#include "tvw_dmap.h"
#include "tvw_main.h"

// The text of a game text's number in the player's language, "" for none
// (-2) or when there is no such text. Inline.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The formatting into a buffer of 0x1000 characters whatever its size, of
// no argument and of one, which the executable expands.
static inline unsigned int formatText(char *buffer, const char *format)
{
    return FormatToBuffer(buffer, 0x1000, format, 0, NULL);
}
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// LocalizedString::GetText, which the executable expands here (its one copy
// out of line, 0x5970a0, lies in commplayer.cpp).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *value = g_localization->GetString(key);
    return value != NULL ? value : "";
}

// At 0xaae080.
const char *s_scenarioEditorScreenName = "Scenario Editor Screen";

// 0x422750 (static initialiser 420)
// At 0xaae084; the player name field's title (0x66f4e0 reads it).
LocalizedString s_playerNameFieldText("IDS_SCENARIO_EDITOR_FIELD_PLAYER_NAME");

// Result's assignment as the constructor below has it expanded: the
// failure's shared pointer copied and swapped in (shared_ptr's assignment
// written out), then the lines.
static __forceinline void assignResult(Result &to, const Result &from)
{
    from.inspected = true;
    decltype(to.failure)(from.failure).swap(to.failure);
    to.lines = from.lines;
    to.inspected = false;
}

// 0x664d80
template
void CopyText<20>(char (&buffer)[20], const char *text);

// 0x664da0
template
void CopyText<1024>(char (&buffer)[1024], const char *text);

// 0x664dc0
template
void CopyText<1024>(char (&buffer)[1024], const char *text, unsigned int count);

// 0x665150, 0x666250 (lambda)
// The game goes to the program mode 4 and shows the text 1102 (a new map)
// or 1103 (a scenario's file) while the world is made. The views, the
// message panel and the editor's panels are made only when that worked.
// TODO(decomp): the copy of the data set's file extensions is not used.
// Score 0.86 (the result's assignment written out with
// assignResult above): the calls, their arguments and the stores match
// in order; the text styles' colours (TextStyle's inline setters) are
// stored member by member where the executable loads all four words first,
// and the frame is 8 bytes larger.
TRIBE_Screen_Sed::TRIBE_Screen_Sed(Result *result, const char *file, const ref_ptr<ScenarioCreateOptions> &options,
                                   bool unk1, bool keepScenarioName, int unk3)
    : ScreenPanel(ui::Position(0, 0), s_scenarioEditorScreenName), m_currentPlayer(-1)
{
    unk_0x27c = 0;
    m_currentTab = 0;
    m_mapKind = 0;
    m_victoryKind = 2;
    m_brushSize = 0;
    m_unitCategory = 1;
    m_objectListCategory = 1;
    m_currentPlayer = 1;
    m_terrainTool = 1;
    unk_0x338 = 0;
    unk_0x284 = 0;
    unk_0x288 = 0;
    m_pickedObject = 0;
    m_pickedNextObject = 0;
    m_pickedAreaAndLocation[0] = -1;
    m_pickedAreaAndLocation[1] = -1;
    m_pickedAreaAndLocation[2] = -1;
    m_pickedAreaAndLocation[3] = -1;
    m_pickedAreaAndLocation[4] = -1;
    m_pickedAreaAndLocation[5] = -1;
    m_validTextStyle.setForgroundColor(g_uiColors[ColorPreset::EditorValid]);
    m_validTextStyle.setBackgroundColor(g_uiColors[ColorPreset::Black]);
    m_validTextStyle.setStyle(ui::TextStyle::Outlined);
    m_invalidTextStyle.setForgroundColor(g_uiColors[ColorPreset::EditorInvalid]);
    m_invalidTextStyle.setBackgroundColor(g_uiColors[ColorPreset::Black]);
    m_invalidTextStyle.setStyle(ui::TextStyle::Outlined);
    unk_0x290 = 0;
    m_isChanged = false;
    m_isTabReady = false;
    m_selectedObject = NULL;
    clearPanelPointers();
    unk_0x928 = 200;
    unk_0x92c = TimeSystem::GetMilliseconds();
    unk_0x930 = 1000;
    unk_0x934 = TimeSystem::GetMilliseconds();
    unk_0x93c = 0;
    unk_0x940 = 0;
    unk_0x938 = 0;
    unk_0x28c = 0;
    m_performancePanel = NULL;
    g_game->setProgramMode(4);

    StatusMessage status;
    status.show(file != NULL && *file != '\0' ? localizedText(0x44f) : localizedText(0x44e), NULL);
    assignResult(*result, loadOrCreateScenario(file, options, unk1, 0, 1));
    if (result->failure)
        return;

    DataSetFileExtensions extensions = getWorld()->m_dlcOptions.pointer->m_dataSet.pointer->m_extensions;
    String scenarioFile(getDefaultScenarioPath().m_fileName);
    if (file != NULL && strcmp(file, scenarioFile.cString()) == 0)
        m_isChanged = true;
    setup("scr5", 0xc387, 0);

    // The view of the world and the map, each knowing the other.
    m_mainView = new TRIBE_Main_View(this, ui::Rect(), false);
    m_mainView->move_to_top();
    m_diamondMap = new TRIBE_Diamond_Map_View(this);
    m_diamondMap->set_area(0, 0, 0, 0, 0xa1, 0, g_game->map_save_area);
    m_diamondMap->load_shape("map640.bmp", 0xc4e1);
    m_diamondMap->m_view = m_mainView;
    m_mainView->m_diamondMap = m_diamondMap;
    m_mainView->set_help_info(PanelHelp(String(""), -1));

    const ui::Font *font = g_fontManager->GetFont(11);
    m_messagePanel = new TMessagePanel(m_mainView, font, NULL);
    m_messagePanel->setLayout(2, 1, 1);
    m_messagePanel->set_visible(1);
    m_tabAreaPanel = new Panel(this, PanelPosition());
    set_focus_child(m_tabAreaPanel);
    createPanels();

    // A scenario's file names the scenario (unless keepScenarioName says not), and the
    // list of players shows the last of its places in use.
    if (file != NULL && *file != '\0') {
        if (!keepScenarioName) {
            String name(file);
            getScenario()->m_scenarioName = name;
        }
        unsigned int count;
        for (count = 0; count < 8; count++) {
            if (!getScenario()->isPlayerActive(ScenarioPlayerIndexNoGaia(count)))
                break;
        }
        m_playerCountDropDown->SetChoice(count - 1);
    } else {
        m_playerCountDropDown->SetChoice(1);
    }
    refreshPlayerLists();

    // Each place in use: its player viewed and given the scenario's colour,
    // the first colour when the world has no table of it.
    for (unsigned int i = 0; i < 8; i++) {
        if (getScenario()->isPlayerActive(ScenarioPlayerIndexNoGaia(i))) {
            g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(i + 1));
            unsigned char color = getScenario()->getPlayerColor(i);
            if (color >= getWorld()->m_colorTables.size()) {
                getScenario()->setPlayerColor(i, 0);
                color = 0;
            }
            getViewedPlayer()->setColor(color);
        }
    }
    set_focus_child(m_tabAreaPanel);
    placePanels();
    setViewsWorld();
    setMapKind(1, 0);
    setVictoryKind(1, 0);
    setBrushSize(1);
    setTerrainTool(1, 0);
    setPlayersTabPlayer(1, 0, 0);
    setUnitsTabPlayer(1);
    setMessageEditVisible(1, 0);
    showTab(1);
    selectUnitToPlace(-1);
    revealWholeMap();

    m_performancePanel = new TRIBE_Panel_Performance(m_renderArea, m_mainView);
    m_performancePanel->set_name("perf_panel");
    m_performancePanel->set_visible(0);
    m_performancePanel->setMode(0, 0);
    if (g_commHandler != NULL) {
        // A request to join a lobby closes the editor's menu dialog first.
        m_lobbyJoinRequest.connect(&g_commHandler->m_provider->m_matchmaking->unk_0x30,
                                   [this](unsigned long long lobby) {
                                       g_panelSystem->deletePanel("Scenario Menu Dialog");
                                       quitToMainMenu();
                                   });
    }
}

// 0x665d50 (0x665ec0 deleting)
TRIBE_Screen_Sed::~TRIBE_Screen_Sed()
{
    if (unk_0x340 != NULL) {
        delete unk_0x340;
        unk_0x340 = NULL;
    }
    if (m_lobbyJoinRequest.m_list != NULL)
        m_lobbyJoinRequest.m_list->remove(&m_lobbyJoinRequest);
    m_lobbyJoinRequest.m_list = NULL;
    g_game->deleteWorld();
}

// 0x665ef0
// Whether a unit of the content goes in a category of the units' list: the
// viewed player must have its master, not hidden in the editor; then by the
// master's type (70 a living unit, 80 a building) and the unit's number
// (category 4 takes the heroes; another category takes every unit).
bool TRIBE_Screen_Sed::isUnitInCategory(int category, DlcPackageUnit *unit)
{
    int id = unit->m_unit->m_id;
    if (g_game->getViewedPlayer()->m_masterObjects[id] == NULL || id >= g_game->getViewedPlayer()->m_masterObjectCount)
        return false;
    if (getWorld()->getViewPlayer()->m_masterObjects[unit->m_unit->m_id]->m_hiddenInEditor != 0)
        return false;
    unsigned char type = g_game->getViewedPlayer()->m_masterObjects[id]->m_masterType;
    switch (category) {
    case 1:
        if (type == 70) {
            if (static_cast<TRIBE_Master_Combat_Object *>(getViewedPlayer()->m_masterObjects[id])->m_heroMode != 0 ||
                id == 0x11d || id == 0x11f || id == 0x120 || id == 0x121 || id == 0x122 || id == 0x124 ||
                id == 0x126 || id == 0x127 || id == 0x128 || id == 0x129 || id == 0x12a || id == 0x2b0)
                return false;
            return true;
        }
        if (type != 80)
            return false;
        return id == 0x2a || id == 0x14b;
    case 2:
        if (type != 80 || id == 0x2a || id == 0x14b || id == 0x2aa || id == 0x2da || id == 0x2ab || id == 0x2d9 ||
            id == 0x1bd || id == 0x28f || id == 0x2b8 || id == 0x2b2 || id == 0x2ac || id == 0x2ad || id == 0x270 ||
            id == 0x272 || id == 0x271)
            return false;
        return true;
    case 3:
        if (type == 70) {
            if (id == 0x11d || id == 0x2b0)
                return true;
        } else if (type != 80) {
            return true;
        }
        if (type != 80)
            return false;
        return id == 0x1bd || id == 0x28f || id == 0x2b8 || id == 0x2b2 || id == 0x2ac || id == 0x2ad || id == 0x270 ||
               id == 0x272 || id == 0x271;
    case 4:
        if (type == 70)
            return static_cast<TRIBE_Master_Combat_Object *>(getViewedPlayer()->m_masterObjects[id])->m_heroMode == 1;
        if (type != 80)
            return false;
        return id == 0x2aa || id == 0x2da || id == 0x2ab || id == 0x2d9;
    default:
        return true;
    }
}

// The text of a panel's name compared with a name (the executable expands
// strcmp).
static __forceinline bool isNamed(Panel *panel, const char *name)
{
    return strcmp(panel->m_name.cString(), name) == 0;
}

// The units' tab's object panel shown the master the game places (its
// +0xcc) of the viewed player's world player, and the viewed player; none
// for none. Inline in the executable (twice in action).
__forceinline void TRIBE_Screen_Sed::showPlacedMaster()
{
    if (g_game->placed_master_id != -1 && g_game->getViewedPlayer() != NULL) {
        WorldPlayer *world = getWorld()->m_players[g_game->getViewedPlayer()->m_index].get();
        short master = g_game->placed_master_id;
        m_selectedObjectPanel->setMaster(world->m_masterObjects[master], g_game->getViewedPlayer());
    } else {
        m_selectedObjectPanel->setMaster(NULL, NULL);
    }
}

// 0x6663f0, 0x666270 (lambda), 0x666280 (lambda)
// The screen's panels' notices. The Workshop's dialogs and the mod
// overwrite's question close themselves; a change of a field marks the
// scenario changed (+0x33c); the main view tells of its picks (0x10: an
// object, by the selection tool at +0x30c), of a unit placed (0x19), of an
// area (0x1a, 0x11); the tabs' buttons show their tab, the menu button
// opens the menu dialog; then the tab shown (+0x310) handles the rest,
// and the save questions follow every tab's part.
// 0.930 (the calls match
// with showPlacedMaster and isNamed forced inline and the area's corners
// one set of locals, which keeps Go to Area's tail apart from the Go to
// buttons' as the executable does); the rest of the gap is frame slots and
// block placement.
int TRIBE_Screen_Sed::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    // The area framed (the view's 0x11, Go to Area), and the tile an
    // object is on (the triggers' Go to buttons): one set of locals.
    int x1;
    int y1;
    int x2;
    int y2;
    if (from == NULL)
        return 0;
    if (from->m_name.cString() != NULL) {
        if (isNamed(from, "WorkshopTOS")) {
            g_panelSystem->deletePanel("WorkshopTOS");
            if (action == 0)
                g_commHandler->m_provider->vfunc_12(
                    "http://steamcommunity.com/workshop/workshoplegalagreement/");
            return 1;
        }
        if (isNamed(from, "dialogPublishResult")) {
            g_panelSystem->deletePanel("dialogPublishResult");
            g_panelSystem->deletePanel("Mod Manager Dialog");
            g_panelSystem->deletePanel("PublishScreen");
            g_panelSystem->deletePanel("WorkshopTransferDialog");
            return 1;
        }
        if (isNamed(from, "IDS_MOD_OVERWRITE_CONFIRM")) {
            g_panelSystem->deletePanel("IDS_MOD_OVERWRITE_CONFIRM");
            if (action == 0)
                PostMessageW(g_game->prog_window, 0x400, 0x970be7, 0);
            return 1;
        }
    }
    // Anything but the view: the marked objects marked again.
    if (from != m_mainView) {
        if (unk_0x284 != 0)
            getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(unk_0x284), 0);
        if (unk_0x288 != 0)
            getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(unk_0x288), 0);
        if (m_pickedObject != 0)
            getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedObject), 0);
        if (m_pickedNextObject != 0)
            getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject), 0);
    }
    if (action == 0 && (from == m_seedEdit || from == m_foodEdit || from == m_woodEdit || from == m_stoneEdit ||
                        from == m_goldEdit || from == m_popLimitEdit || from == m_tribeNameEdit || from == m_explorationEdit ||
                        from == m_relicsEdit || from == m_messageEdit))
        m_isChanged = true;

    if (from == m_mainView) {
        if (action == 0x10) {
            // An object picked: the selection tool's member holds it.
            getViewedPlayer()->deselectAll();
            if (m_pickMode == 1)
                unk_0x284 = value1;
            else if (m_pickMode == 2)
                unk_0x288 = value1;
            if (unk_0x284 != 0)
                getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(unk_0x284), 0);
            if (unk_0x288 != 0)
                getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(unk_0x288), 0);
            if (m_pickMode == 5) {
                m_pickedObject = value1;
                int id = reinterpret_cast<RGE_Static_Object *>(value1)->m_id;
                m_pickedObjectId = id;
                m_pickedObjectIds.push_back(id);
            }
            if (m_pickMode == 6) {
                m_pickedNextObject = value1;
                m_pickedNextObjectId = reinterpret_cast<RGE_Static_Object *>(value1)->m_id;
            }
            if (m_pickedObject != 0)
                getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedObject), 0);
            if (m_pickedNextObject != 0)
                getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject), 0);
        } else if (action == 0x19) {
            m_pickedNextObject = value2;
            if (value2 != 0) {
                m_pickedNextObjectId = reinterpret_cast<RGE_Static_Object *>(value2)->m_id;
                getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(value2), 0);
            }
            m_pickedAreaAndLocation[4] = -1;
            m_pickedAreaAndLocation[5] = -1;
            m_mainView->set_selected_area(-1, -1, -1, -1);
        } else if (action == 0x1a) {
            m_pickedAreaAndLocation[4] = value1;
            m_pickedAreaAndLocation[5] = value2;
            if (m_pickedNextObject != 0)
                getViewedPlayer()->removeFromSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject));
            m_pickedNextObject = 0;
            m_pickedNextObjectId = -1;
        } else {
            if (action == 0x11) {
                // The area framed on the map.
                m_mainView->get_selected_area(&x1, &y1, &x2, &y2, 1);
                m_pickedAreaAndLocation[0] = x1;
                m_pickedAreaAndLocation[1] = y1;
                m_pickedAreaAndLocation[2] = x2;
                m_pickedAreaAndLocation[3] = y2;
                m_pickedAreaAndLocation[4] = -1;
                m_pickedAreaAndLocation[5] = -1;
            } else {
                if (action != 0)
                    goto tabs;
                if (g_game->sub_game_mode != 5)
                    goto notTabs;
                // The selection taken as the objects (their ids), the
                // selected object as the object.
                m_pickedObjectIds.clear();
                for (int i = 0; i < getViewedPlayer()->m_selectionCount; i++)
                    m_pickedObjectIds.push_back(getViewedPlayer()->m_selection[i]->m_id);
                if (getViewedPlayer()->m_selectedObject != NULL) {
                    m_pickedObject = reinterpret_cast<int>(getViewedPlayer()->m_selectedObject);
                    m_pickedObjectId = getViewedPlayer()->m_selectedObject->m_id;
                }
            }
            m_pickMode = 0;
        }
        g_game->set_game_mode(0, 0);
        return 1;
    }
tabs:
    if (action == 1) {
        for (int i = 0; i < 10;) {
            i++;
            if (from == (&m_mapTabButton)[i - 1]) {
                showTab(i);
                return 1;
            }
        }
        if (from == m_menuButton) {
            showMenuDialog();
            return 1;
        }
        if (from == m_helpButton) {
            set_wait_cursor();
            return 1;
        }
    } else {
    notTabs:
        for (int i = 0; i < 10; i++) {
            if (from == (&m_mapTabButton)[i])
                return 1;
        }
        if (from == m_menuButton || from == m_helpButton)
            return 1;
    }
    if (from->m_name.cString() != NULL && isNamed(from, "OKDialog")) {
        if (action == 0) {
            g_panelSystem->deletePanel("OKDialog");
            showTab(3);
        }
        return 1;
    }
    switch (m_currentTab) {
    case 1:
        // The map's tab (at 0x666cde): a kind of map shows its panels;
        // Generate Map makes the map, the views take it, all of it shown.
        if (m_isTabReady)
            m_isChanged = true;
        if (action == 1) {
            for (int i = 0; i < 3;) {
                i++;
                if (from == (&m_blankMapButton)[i - 1]) {
                    setMapKind(i, 1);
                    return 1;
                }
            }
            if (from == m_generateMapButton) {
                generateMap();
                setViewsWorld();
                revealWholeMap();
                return 1;
            }
        }
        break;
    case 2: {
        // The terrain's tab (at 0x666d42). The list chosen in: the terrain
        // (tool 1, the brush sizes shown), the cliffs' kind (tool 5, the
        // game's mode 0x7c) or the height (tool 2) painted. On a choice:
        // the player the copy's objects go to (+0x454), or the map's kind
        // (+0x460) given to the game options. On a button: Copy (+0x438)
        // starts framing an area (the game's mode 0x11) or, in that mode,
        // copies the area framed, enables the copy's buttons and pastes
        // (mode 0x16, the brush the copy's larger side); the turns and
        // flips; No Change Player hides or shows the player to give the
        // objects to; then the brush sizes and the tools.
        bool changed = m_isTabReady;
        if (changed)
            m_isChanged = true;
        if ((action == 2 || action == 1) && from == m_terrainList) {
            if (m_terrainTool == 1) {
                setPaintedTerrain((unsigned char)m_terrainList->get_selected_value());
                m_tinyBrushButton->set_visible(1);
            } else if (m_terrainTool == 5) {
                g_game->set_game_mode(0x7c, m_terrainList->get_selected_value());
            } else if (m_terrainTool == 2) {
                setPaintedHeight((short)m_terrainList->m_selectedLine);
            }
            return 1;
        }
        if (action == 0) {
            if (from == m_changeToPlayerDropDown) {
                setMapCopyPlayer(m_changeToPlayerDropDown->GetChoice() + 1);
                return 1;
            }
            if (from == m_aiMapTypeDropDown) {
                ref_ptr<ScenarioEditorMapDropDownInfo> data =
                    m_aiMapTypeDropDown->GetChosenLine()->get_data<ScenarioEditorMapDropDownInfo>();
                g_game->getGameOptions().pointer->setUserChosenMapType(data.pointer->m_file.pointer != NULL
                                                                        ? 0x3b
                                                                        : data.pointer->m_map.pointer->m_id);
            }
            break;
        }
        if (action != 1)
            break;
        if (changed)
            m_isChanged = true;
        if (from == m_copyAreaButton) {
            if (g_game->game_mode != 0x11)
                goto copyReset;
            int x1;
            int y1;
            int x2;
            int y2;
            m_mainView->get_selected_area(&x1, &y1, &x2, &y2, 1);
            if (x1 >= 0 && y1 >= 0 && x2 >= 0 && y2 >= 0) {
                getWorld()->m_map->copyMapArea(x1, y1, x2, y2);
                int width;
                int height;
                if (getWorld()->m_map->getMapCopySize(&width, &height)) {
                    m_rotateLeftButton->set_enabled(1);
                    m_rotateRightButton->set_enabled(1);
                    m_flipLeftRightButton->set_enabled(1);
                    m_flipUpDownButton->set_enabled(1);
                    m_changePlayerButton->set_enabled(1);
                    m_changePlayerButton->set_state(0);
                    m_copyAreaButton->set_text(0, 0x29c3);
                    m_copyModeTitle->set_text(0x29c8);
                    g_game->brush_size = (unsigned short)(width > height ? width : height);
                    g_game->set_game_mode(0x16, 0);
                }
            }
        } else if (from == m_rotateLeftButton) {
            getWorld()->m_map->rotateMapCopy(true);
        } else if (from == m_rotateRightButton) {
            getWorld()->m_map->rotateMapCopy(false);
        } else if (from == m_flipLeftRightButton) {
            getWorld()->m_map->flipMapCopy(true);
        } else if (from == m_flipUpDownButton) {
            getWorld()->m_map->flipMapCopy(false);
        } else if (from == m_changePlayerButton) {
            if (m_changePlayerButton->m_state == 0) {
                m_changeToPlayerDropDown->set_visible(0);
                m_changeToPlayerLabel->set_visible(0);
            copyReset:
                // The copy's buttons disabled and hidden again, Copy's text
                // back, the game framing an area.
                m_rotateLeftButton->set_enabled(0);
                m_rotateRightButton->set_enabled(0);
                m_flipLeftRightButton->set_enabled(0);
                m_flipUpDownButton->set_enabled(0);
                m_changePlayerButton->set_enabled(0);
                m_changePlayerButton->set_state(0);
                m_changeToPlayerDropDown->set_visible(0);
                m_changeToPlayerLabel->set_visible(0);
                m_copyAreaButton->set_text(0, 0x29c2);
                m_copyModeTitle->set_text(0x29c9);
                g_game->set_game_mode(0x11, 0);
            } else {
                m_changeToPlayerDropDown->set_visible(1);
                m_changeToPlayerLabel->set_visible(1);
                setMapCopyPlayer(m_changeToPlayerDropDown->GetChoice() + 1);
            }
        }
        for (int i = 0; i < 5;) {
            i++;
            if (from == (&m_tinyBrushButton)[i - 1]) {
                setBrushSize(i);
                return 1;
            }
        }
        for (int i = 0; i < 5;) {
            i++;
            if (from == (&m_paintTerrainButton)[i - 1]) {
                setTerrainTool(i, 1);
                return 1;
            }
        }
        break;
    }
    case 3:
        // The players' tab (at 0x6671b4). A colour chosen goes to the viewed
        // world player and to the scenario's place (Gaia's is 8); a field
        // taken (Enter) gives the focus back; a field left (3, 4) with a text
        // number in it names the place by that text (its name as written
        // kept with it), and the name field shows the place's name. Then
        // the starting age, the player chosen, the number of players and
        // the civilization.
        if (m_isTabReady)
            m_isChanged = true;
        if (from == m_colorDropDown) {
            if (action != 0)
                goto playerFieldLeft;
            int color = m_colorDropDown->GetChoiceValue();
            getViewedPlayer()->setColor(color);
            if (m_playersTabPlayerDropDown->GetChoice() >= 0) {
                int place = m_playersTabPlayerDropDown->GetChoice() - 1;
                if (place == -1)
                    place = 8;
                getScenario()->setPlayerColor(place, color);
            }
        } else if (action != 0) {
            goto playerFieldLeft;
        }
        if (from == m_playerNameIdEdit) {
            m_tabAreaPanel->set_focus_child(NULL);
        } else {
            for (int i = 0; i < 5; i++) {
                if (from == (&m_foodEdit)[i]) {
                    m_tabAreaPanel->set_focus_child(NULL);
                    break;
                }
            }
        }
        goto playerLists;
    playerFieldLeft:
        if (action == 3 || action == 4) {
            int place = m_currentPlayer - 1;
            if (place < 0)
                place = 0;
            char number[0x400];
            strcpy_s(number, static_cast<EditPanel *>(m_playerNameIdEdit)->currentText());
            if (number[0] != '\0') {
                char name[0x400];
                name[0] = '\0';
                strncpy_s(name, static_cast<EditPanel *>(m_tribeNameEdit)->currentText(), 0x400);
                int id = atoi(number);
                getScenario()->setPlaceName(ScenarioPlayerIndexNoGaia(place), ScenarioText(id, String(name)));
                char current[0x400];
                current[0] = '\0';
                strncpy_s(current, getScenario()->getPlaceName(ScenarioPlayerIndexNoGaia(place))->m_text.cString(),
                          0x400);
                if (strcmp(current, "") != 0)
                    static_cast<EditPanel *>(m_tribeNameEdit)->setText(current);
            }
        }
        if (action != 0)
            break;
    playerLists:
        if (m_isTabReady)
            m_isChanged = true;
        if (from == m_startingAgeDropDown) {
            if (m_isTabReady)
                m_isChanged = true;
            int choice = m_playersTabPlayerDropDown->GetChoice();
            int place = choice == 0 ? g_gaiaScenarioPlayerIndex.m_value : choice - 1;
            int age = m_startingAgeDropDown->GetChoiceValue();
            setPlayerStartingAge(choice, age);
            getScenario()->setPlayerStartingAge(place, age);
        }
        if (from == m_playersTabPlayerDropDown) {
            setPlayersTabPlayer(m_playersTabPlayerDropDown->GetChoice(), true, true);
            m_foodEdit->set_visible(1);
        }
        if (from == m_playerCountDropDown) {
            setPlayersTabPlayer(m_currentPlayer, true, false);
            refreshPlayerLists();
            setPlayersTabPlayer(m_currentPlayer, false, true);
            break;
        }
        if (from == m_civilizationDropDown) {
            int choice = m_playersTabPlayerDropDown->GetChoice();
            setPlayerCivilization(choice, m_civilizationDropDown->GetChoiceValue());
            ScenarioPlayerIndexNoGaia place = choice == 0 ? g_gaiaScenarioPlayerIndex : ScenarioPlayerIndexNoGaia(choice - 1);
            getScenario()->setPlayerCivilization(place, m_civilizationDropDown->GetChoiceValue());
        }
        break;
    case 4:
        // The units' tab (at 0x667500).
        if (m_isTabReady)
            m_isChanged = true;
        if (action == 0) {
            if (m_isTabReady)
                m_isChanged = true;
            if (from == m_unitsPlayerDropDown) {
                // The player whose units are placed.
                fillUnitList(m_unitList, m_unitCategory);
                setUnitsTabPlayer(m_unitsPlayerDropDown->GetChoice());
                g_game->set_game_mode(4, g_game->game_mode);
                showPlacedMaster();
                setPlacingMode();
                return 1;
            }
        } else if (action == 2 || action == 1) {
            if (from == m_unitList) {
                // A unit chosen in the list: the placing tool.
                selectUnitToPlace(m_unitList->get_selection());
                if (g_game->game_mode != 8 && g_game->game_mode != 0x15)
                    m_placeButton->set_radio_button();
                showPlacedMaster();
                setPlacingMode();
                hideSelectedObjectPanels();
                m_selectedObjectPanel->set_visible(1);
                return 1;
            }
            if (action == 1) {
                if (from == m_placeButton) {
                    // Place.
                    setPlacingMode();
                    hideSelectedObjectPanels();
                    m_selectedObjectPanel->set_visible(action);
                } else if (from == m_deleteUnitButton) {
                    // Delete.
                    m_garrisonList->remove_all_lines();
                    hideSelectedObjectPanels();
                    m_selectedObjectPanel->set_visible(0);
                    getViewedPlayer()->deselectAll();
                    g_game->set_game_mode(0xe, 0);
                } else if (from == m_moveButton) {
                    // Move.
                    m_garrisonList->remove_all_lines();
                    hideSelectedObjectPanels();
                    m_selectedObjectPanel->set_visible(0);
                    g_game->set_game_mode(0xf, 0);
                } else if (from == m_rotateButton) {
                    // Rotate.
                    m_garrisonList->remove_all_lines();
                    hideSelectedObjectPanels();
                    m_selectedObjectPanel->set_visible(0);
                    g_game->set_game_mode(0x14, 0);
                } else if (from == m_selectButton) {
                    // Select.
                    showGarrisonPanels();
                    m_selectedObjectPanel->set_visible(0);
                    g_game->set_game_mode(6, 0);
                    fillGarrisonList();
                    FUN_0067ea20();
                } else if (from == m_garrisonDeleteButton) {
                    // Garrison Delete (at 0x6677fe): the line chosen among
                    // what the selected object carries taken out of it and
                    // of the player, its sprite taken off, and the object
                    // freed. TODO(decomp): the executable frees the object's
                    // memory without its destructor (0x8ea484, the CRT's
                    // free); kept as it is.
                    if (m_garrisonList->m_lines.size() != 0) {
                        RGE_Static_Object *object =
                            getViewedPlayer()->m_objects->findById(m_garrisonList->get_selected_value());
                        if (object != NULL && m_selectedObject != NULL) {
                            m_selectedObject->removeCarriedObject(object);
                            getViewedPlayer()->removeObject(object, 0, 0, NULL);
                            object->m_spriteList->removeSprite(object->m_sprite);
                            free(object);
                            fillGarrisonList();
                        }
                    }
                } else if (from == m_unitsCategoryButton) {
                    m_unitCategory = 1;
                    fillUnitList(m_unitList, 1);
                } else if (from == m_buildingsCategoryButton) {
                    m_unitCategory = 2;
                    fillUnitList(m_unitList, 2);
                } else if (from == m_heroesCategoryButton) {
                    m_unitCategory = 4;
                    fillUnitList(m_unitList, 4);
                } else if (from == m_otherCategoryButton) {
                    m_unitCategory = 3;
                    fillUnitList(m_unitList, 3);
                } else {
                    for (int i = 0; i < 9; i++) {
                        ButtonPanel *button = (&unk_0x524)[i];
                        if (from == button)
                            FUN_0043a3d0(button->m_states[button->m_state].notifyId);
                    }
                }
            }
        }
        break;
    case 5:
        // The diplomacy tab (at 0x6679d5). Another player chosen: the
        // stance buttons of the last one's column shown again and its
        // allied victory box hidden, the new one's (+0x330, its number from
        // 1) the other way round (no stance towards itself; its box in its
        // own column), then the tab filled for it. The most teams kept in
        // the scenario; the stances kept for the player on a button.
        if (m_isTabReady)
            m_isChanged = true;
        if (action == 0 || action == 1) {
            if (from == m_diplomacyPlayerDropDown) {
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1)]->set_visible(1);
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1) + 1]->set_visible(1);
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1) + 2]->set_visible(1);
                (&m_player1AlliedVictoryCheckBox)[m_currentPlayer - 1]->set_visible(0);
                m_currentPlayer = m_diplomacyPlayerDropDown->GetChoice() + 1;
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1)]->set_visible(0);
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1) + 1]->set_visible(0);
                (&m_player1AllyButton)[3 * (m_currentPlayer - 1) + 2]->set_visible(0);
                (&m_player1AlliedVictoryCheckBox)[m_currentPlayer - 1]->set_visible(1);
                fillDiplomacyTab(m_diplomacyPlayerDropDown->GetChoice());
            }
            // The most teams (from 2).
            if (from == m_maxTeamsDropDown && m_maxTeamsDropDown->GetChoice() >= 0)
                getScenario()->m_maxTeams = (char)(m_maxTeamsDropDown->GetChoice() + 2);
            if (action == 1) {
                applyDiplomacyTab(m_currentPlayer - 1);
                if (from->m_parent == m_tabAreaPanel)
                    return 1;
            }
        }
        break;
    case 6:
        // The global victory tab (at 0x667967): a kind of victory shows its
        // panels; all but the custom one (4) set conquest and tick its box.
        if (m_isTabReady)
            m_isChanged = true;
        if (action == 1) {
            for (int i = 0; i < 5; i++) {
                if (from == (&m_standardVictoryButton)[i]) {
                    setVictoryKind(i + 1, 1);
                    if (i != 4) {
                        getScenario()->setVictoryConquest(1);
                        m_conquestCheckBox->set_state(1);
                    }
                    return 1;
                }
            }
        }
        break;
    case 7:
        // The options' tab (at 0x667b37). On a button: the check box sets
        // the scenario's rule 2; Set View keeps the viewed player's view as
        // the scenario's (+0x1714, +0x1718) and enables Go to View, which
        // moves the view there; the three kinds of disabled list fill the
        // lists for the player chosen (texts 13029, 13028 and 13015); <<
        // copies the full list into the disabled one, >> empties it, <
        // adds the full list's chosen line unless it is there, > takes the
        // disabled list's chosen line out. On a choice: the testing
        // difficulty into the game's +0x798; another player: the last
        // one's list kept, the kinds' buttons and the lists reset.
        if (m_isTabReady)
            m_isChanged = true;
        if (action == 1) {
            if (from == m_fullTechTreeCheckBox) {
                getScenario()->setRule(2, m_fullTechTreeCheckBox->m_state);
            } else if (from == m_setViewButton) {
                getScenario()->m_viewX = (int)getViewedPlayer()->m_viewX;
                getScenario()->m_viewY = (int)getViewedPlayer()->m_viewY;
                m_goToViewButton->set_enabled(1);
            } else if (from == m_goToViewButton) {
                getViewedPlayer()->setViewPosition((float)getScenario()->m_viewX,
                                                   (float)getScenario()->m_viewY, 0);
                getViewedPlayer()->setMapPosition((short)getScenario()->m_viewX,
                                                  (short)getScenario()->m_viewY);
            } else if (from == m_disableBuildingsButton) {
                applyDisabledList(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
                m_disabledKindTitle->set_text(0x32e5);
                fillDisabledLists(1, m_optionsPlayerDropDown->GetChoice());
                m_disabledListKind = 1;
            } else if (from == m_disableUnitsButton) {
                applyDisabledList(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
                m_disabledKindTitle->set_text(0x32e4);
                fillDisabledLists(2, m_optionsPlayerDropDown->GetChoice());
                m_disabledListKind = 2;
            } else if (from == m_disableTechsButton) {
                applyDisabledList(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
                m_disabledKindTitle->set_text(0x32d7);
                fillDisabledLists(3, m_optionsPlayerDropDown->GetChoice());
                m_disabledListKind = 3;
            } else if (from == m_disableAllButton) {
                m_disabledList->remove_all_lines();
                for (int i = 0; i < (int)m_fullList->m_lines.size(); i++)
                    m_disabledList->add_line(m_fullList->get_line_text(i, 0), m_fullList->get_line_value(i),
                                        std::vector<TextFontChange>());
            } else if (from == m_enableAllButton) {
                m_disabledList->remove_all_lines();
            } else if (from == m_disableButton) {
                int line = m_fullList->get_selection();
                if (line < (int)m_fullList->m_lines.size() && line > -1) {
                    int value = m_fullList->get_line_value(line);
                    for (int i = 0; i < (int)m_disabledList->m_lines.size(); i++) {
                        if (m_disabledList->get_line_value(i) == value)
                            goto optionsDone;
                    }
                    m_disabledList->add_line(m_fullList->get_line_text(line, 0), value, std::vector<TextFontChange>());
                }
            } else if (from == m_enableButton) {
                // TODO(decomp): the line is checked against the full list's
                // count, not the disabled list's; kept.
                int line = m_disabledList->get_selection();
                if (line < (int)m_fullList->m_lines.size() && line > -1)
                    m_disabledList->remove_line(line);
            }
        } else if (action == 0) {
            if (from == m_testingDifficultyDropDown)
                g_game->m_testDifficulty = m_testingDifficultyDropDown->GetChoiceValue();
            if (from == m_optionsPlayerDropDown) {
                applyDisabledList(m_disabledListKind, m_currentPlayer - 1);
                m_disableBuildingsButton->set_state(0);
                m_disableBuildingsButton->reset_button();
                m_disableUnitsButton->set_state(0);
                m_disableUnitsButton->reset_button();
                m_disableTechsButton->set_state(0);
                m_disableTechsButton->reset_button();
                m_disabledList->remove_all_lines();
                m_fullList->remove_all_lines();
                m_currentPlayer = m_optionsPlayerDropDown->GetChoice() + 1;
                m_disabledListKind = 0;
            }
        }
    optionsDone:
        break;
    case 8: {
        // The messages' tab (at 0x666a91). A field left (3, 4) with a text
        // number in it gives the message shown that number and its text;
        // on a button, the message's text and number taken from the
        // fields, then the message of the button chosen (its index at
        // +0x980) shown in them.
        if (m_isTabReady)
            m_isChanged = true;
        // TODO(decomp): a buffer of 20 bytes, filled as one of 0x1000.
        char number[20];
        if ((action == 3 || action == 4) && (from == m_messageEdit || from == m_messageStringIdEdit)) {
            number[0] = '\0';
            strcpy_s(number, static_cast<EditPanel *>(m_messageStringIdEdit)->currentText());
            if (number[0] != '\0') {
                ScenarioText *message = getScenarioMessage(m_messageIndex, NULL);
                int id = atoi(number);
                message->setStringId(id);
                static_cast<EditPanel *>(m_messageEdit)->setText(StyledPanel::GetString(id));
            }
        }
        if (action == 1) {
            String help;
            ScenarioText *message = getScenarioMessage(m_messageIndex, &help);
            message->setText(String(static_cast<EditPanel *>(m_messageEdit)->currentText()));
            number[0] = '\0';
            strcpy_s(number, static_cast<EditPanel *>(m_messageStringIdEdit)->currentText());
            int id = -2;
            if (number[0] != '\0')
                id = atoi(number);
            message->setStringId(id);
            for (int i = 0; i < 6; i++) {
                if (from == (&m_instructionsButton)[i]) {
                    m_messageIndex = i;
                    break;
                }
            }
            message = getScenarioMessage(m_messageIndex, &help);
            if (message->m_textId == -2)
                formatText(number, "");
            else
                formatMessage(number, "%d", FormatArgument(message->m_textId));
            static_cast<EditPanel *>(m_messageEdit)->setText(message->m_text.cString());
            static_cast<EditPanel *>(m_messageStringIdEdit)->setText(number);
            m_messageEdit->set_help_info(PanelHelp(help, -1));
        }
        break;
    }
    case 10: {
        // The triggers' tab (at 0x668013). The buttons (action 1) work on
        // the chosen trigger (its list's line +0x2cc) and its chosen
        // condition or effect (the second list's line +0x2d0), each first
        // taking the fields shown into them (0x681dd0, 0x681450); the Set
        // and Go to buttons pick on the map (+0x30c, as the view's picks
        // above) or move the view. A choice in either list (1 or 2) shows
        // its trigger or its condition or effect; a new kind of condition
        // or effect (action 0) empties it; the name field renames the
        // line, the string id fields fetch their texts. Then the lines of
        // the triggers touched are styled valid or not.
        int trigger = -1;
        int otherTrigger = -1;
        int value = -1;
        if (action == 1) {
            if (from == m_triggerInfoButton) {
                trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                applyTriggerFields(trigger);
                applyConditionEffectFields(trigger, m_chosenConditionEffectLine);
                refreshTriggerList(trigger);
                refreshConditionEffectList(trigger, 0, -1);
                showTrigger(trigger);
                m_chosenTriggerLine = m_triggerList->m_selectedLine;
                m_chosenConditionEffectLine = -1;
                m_conditionEffectList->set_scroll_while_held(false);
            } else if (from == m_newTriggerButton) {
                int current = m_triggerList->get_line_value(m_chosenTriggerLine);
                applyTriggerFields(current);
                applyConditionEffectFields(current, m_chosenConditionEffectLine);
                trigger = addTrigger();
                refreshTriggerList(trigger);
                showTrigger(trigger);
                m_chosenTriggerLine = m_triggerList->m_selectedLine;
                refreshConditionEffectList(trigger, 0, -1);
                m_chosenConditionEffectLine = -1;
                m_conditionEffectList->set_scroll_while_held(false);
            } else if (from == m_deleteTriggerButton) {
                trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                if (getWorld()->m_triggerSystem != NULL) {
                    getWorld()->m_triggerSystem->removeEntry(trigger);
                    refreshTriggerList(m_chosenTriggerLine - 1 >= 0 ? m_triggerList->get_line_value(m_chosenTriggerLine - 1) : -1);
                    otherTrigger = m_triggerList->get_line_value(m_triggerList->m_selectedLine);
                    m_chosenTriggerLine = m_triggerList->m_selectedLine;
                    showTrigger(otherTrigger);
                    refreshConditionEffectList(otherTrigger, 0, -1);
                }
                m_chosenConditionEffectLine = -1;
                m_conditionEffectList->set_scroll_while_held(false);
            } else if (from == m_triggerUpButton) {
                moveTriggerUp();
                m_chosenConditionEffectLine = -1;
                m_conditionEffectList->set_scroll_while_held(false);
            } else if (from == m_triggerDownButton) {
                moveTriggerDown();
                m_chosenConditionEffectLine = -1;
                m_conditionEffectList->set_scroll_while_held(false);
            } else if (from == m_conditionEffectUpButton) {
                moveConditionEffectUp();
                m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                m_conditionEffectList->set_scroll_while_held(true);
            } else if (from == m_conditionEffectDownButton) {
                moveConditionEffectDown();
                m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                m_conditionEffectList->set_scroll_while_held(true);
            } else if (from == m_newConditionButton) {
                trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                m_chosenConditionType = -1;
                applyTriggerFields(trigger);
                applyConditionEffectFields(trigger, m_chosenConditionEffectLine);
                if (getWorld()->m_triggerSystem != NULL) {
                    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
                    if (entry != NULL) {
                        value = entry->addCondition(0)->getIndex();
                        refreshConditionEffectList(trigger, 2, value);
                        m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                    }
                }
                m_conditionEffectList->set_scroll_while_held(true);
            } else if (from == m_newEffectButton) {
                trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                applyTriggerFields(trigger);
                m_chosenEffectType = -1;
                applyConditionEffectFields(trigger, m_chosenConditionEffectLine);
                if (getWorld()->m_triggerSystem != NULL) {
                    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
                    if (entry != NULL) {
                        value = entry->addEffect(0)->getIndex();
                        refreshConditionEffectList(trigger, 1, value);
                        m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                    }
                }
                m_conditionEffectList->set_scroll_while_held(true);
            } else if (from == m_deleteConditionEffectButton) {
                trigger = m_triggerList->get_line_value(m_triggerList->m_selectedLine);
                deleteConditionEffect(trigger, m_chosenConditionEffectLine);
                if (m_conditionEffectList->m_lines.size() == 0) {
                    m_chosenConditionEffectLine = -1;
                    m_conditionEffectList->set_scroll_while_held(false);
                } else {
                    m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                    m_conditionEffectList->set_scroll_while_held(true);
                }
            } else if (from == m_setAreaButton) {
                // Set Area: the area framed next (action 0x11 above).
                m_pickMode = 3;
                g_game->set_game_mode(0x11, 0);
            } else if (from == m_goToAreaButton) {
                // Go to Area: the area being framed taken first.
                if (m_pickMode == 3) {
                    m_mainView->get_selected_area(&x1, &y1, &x2, &y2, 1);
                    m_pickedAreaAndLocation[0] = x1;
                    m_pickedAreaAndLocation[1] = y1;
                    m_pickedAreaAndLocation[2] = x2;
                    m_pickedAreaAndLocation[3] = y2;
                    m_pickedAreaAndLocation[4] = -1;
                    m_pickedAreaAndLocation[5] = -1;
                    m_pickMode = 0;
                }
                if (m_pickedAreaAndLocation[0] >= 0 && m_pickedAreaAndLocation[1] >= 0 && m_pickedAreaAndLocation[2] >= 0 && m_pickedAreaAndLocation[3] >= 0) {
                    int x = m_pickedAreaAndLocation[2] - (m_pickedAreaAndLocation[2] - m_pickedAreaAndLocation[0]) / 2;
                    int y = m_pickedAreaAndLocation[3] - (m_pickedAreaAndLocation[3] - m_pickedAreaAndLocation[1]) / 2;
                    m_mainView->set_selected_area(m_pickedAreaAndLocation[0], m_pickedAreaAndLocation[1], m_pickedAreaAndLocation[2], m_pickedAreaAndLocation[3]);
                    getViewedPlayer()->setViewPosition((float)x, (float)y, 0);
                    getViewedPlayer()->setMapPosition(x, y);
                }
                return 1;
            } else if (from == m_setLocationButton) {
                // Set Location: a unit placed or a tile picked next.
                m_pickMode = 4;
                g_game->set_game_mode(0x18, 0);
            } else if (from == m_goToLocationButton) {
                // Go to Location: its tile, else the object on it.
                m_pickMode = 0;
                if (m_pickedAreaAndLocation[4] >= 0 && m_pickedAreaAndLocation[5] >= 0) {
                    m_mainView->set_selected_area(m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5], m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5]);
                    getViewedPlayer()->setViewPosition((float)m_pickedAreaAndLocation[4], (float)m_pickedAreaAndLocation[5], 0);
                    getViewedPlayer()->setMapPosition(m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5]);
                } else if (m_pickedNextObject != 0) {
                    RGE_Static_Object *object = reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject);
                    x1 = (int)object->m_x;
                    y1 = (int)object->m_y;
                    getViewedPlayer()->setViewPosition((float)x1, (float)y1, 0);
                    getViewedPlayer()->setMapPosition(x1, y1);
                }
                return 1;
            } else if (from == m_setObjectButton) {
                // Set Object: the object picked next (action 0x10 above).
                m_pickMode = 5;
                m_pickedObjectIds.clear();
                g_game->set_game_mode(0x10, 0);
                getViewedPlayer()->deselectAll();
                if (m_pickedObject != 0)
                    getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedObject), 0);
                return 1;
            } else if (from == m_goToObjectButton) {
                // Go to Object.
                m_pickMode = 0;
                if (m_pickedObject != 0) {
                    RGE_Static_Object *object = reinterpret_cast<RGE_Static_Object *>(m_pickedObject);
                    x1 = (int)object->m_x;
                    y1 = (int)object->m_y;
                    getViewedPlayer()->setViewPosition((float)x1, (float)y1, 0);
                    getViewedPlayer()->setMapPosition(x1, y1);
                }
                return 1;
            } else if (from == m_setObjectsButton) {
                // Set Objects: the selection taken next (action 0 above).
                m_pickedObjectIds.clear();
                m_pickMode = 7;
                g_game->set_game_mode(0, 5);
                return 1;
            } else if (from == m_goToObjectsButton) {
                // Go to Objects: the object, as Go to Object.
                m_pickMode = 0;
                if (m_pickedObject != 0) {
                    RGE_Static_Object *object = reinterpret_cast<RGE_Static_Object *>(m_pickedObject);
                    x1 = (int)object->m_x;
                    y1 = (int)object->m_y;
                    getViewedPlayer()->setViewPosition((float)x1, (float)y1, 0);
                    getViewedPlayer()->setMapPosition(x1, y1);
                }
                return 1;
            } else if (from == m_setNextObjectButton) {
                // Set Next Object.
                m_pickMode = 6;
                g_game->set_game_mode(0x10, 0);
                getViewedPlayer()->deselectAll();
                if (m_pickedNextObject != 0)
                    getViewedPlayer()->addToSelection(reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject), 0);
            } else if (from == m_goToNextObjectButton) {
                // Go to Next Object.
                m_pickMode = 0;
                if (m_pickedNextObject != 0) {
                    RGE_Static_Object *object = reinterpret_cast<RGE_Static_Object *>(m_pickedNextObject);
                    x1 = (int)object->m_x;
                    y1 = (int)object->m_y;
                    getViewedPlayer()->setViewPosition((float)x1, (float)y1, 0);
                    getViewedPlayer()->setMapPosition(x1, y1);
                }
                return 1;
            }
        } else if (action != 2) {
            goto triggerChoices;
        }
        if (from == m_triggerList) {
            // A trigger chosen: the one shown before takes the fields, the
            // condition or effect shown with it when the same one.
            trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
            int line = m_chosenConditionEffectLine;
            if (line != -1) {
                value = m_conditionEffectList->get_line_value(line);
                line = m_chosenConditionEffectLine;
            }
            if (m_conditionEffectList->m_lines.size() == 0 || !m_conditionEffectList->get_scroll_while_held())
                line = -1;
            applyTriggerFields(trigger);
            applyConditionEffectFields(trigger, line);
            otherTrigger = m_triggerList->get_line_value(m_triggerList->m_selectedLine);
            if (trigger == otherTrigger) {
                Trigger *entry = getWorld()->m_triggerSystem->getEntry(otherTrigger);
                if (entry != NULL)
                    refreshConditionEffectList(otherTrigger, (line < entry->getConditionCount()) + 1, value);
            } else {
                refreshConditionEffectList(otherTrigger, 0, -1);
            }
            m_chosenTriggerLine = m_triggerList->m_selectedLine;
            showTrigger(otherTrigger);
            m_triggerList->set_scroll_while_held(true);
            m_chosenConditionEffectLine = -1;
            m_conditionEffectList->set_scroll_while_held(false);
        } else if (from == m_conditionEffectList) {
            // A condition or an effect chosen (the conditions' lines
            // first): the one shown before takes the fields.
            trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
            if (entry != NULL) {
                applyTriggerFields(trigger);
                int line;
                int chosen;
                if (m_conditionEffectList->m_lines.size() == 0) {
                    line = -1;
                    chosen = -1;
                } else {
                    if (m_conditionEffectList->get_scroll_while_held())
                        applyConditionEffectFields(trigger, m_chosenConditionEffectLine);
                    line = m_conditionEffectList->m_selectedLine;
                    chosen = m_conditionEffectList->get_line_value(line);
                }
                refreshConditionEffectList(trigger, (line < entry->getConditionCount()) + 1, chosen);
                m_conditionEffectList->set_selection(line);
                m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                if (m_conditionEffectList->m_lines.size() != 0)
                    m_conditionEffectList->set_scroll_while_held(true);
                else
                    m_chosenConditionEffectLine = -1;
                if (m_triggerList->m_lines.size() != 0)
                    m_triggerList->set_scroll_while_held(true);
            }
        }
    triggerChoices:
        if (action == 0) {
            if (from == m_conditionTypeDropDown) {
                // A kind of condition chosen: a new kind empties it and
                // forgets the picks.
                if (getWorld()->m_triggerSystem != NULL) {
                    Trigger *entry =
                        getWorld()->m_triggerSystem->getEntry(m_triggerList->get_line_value(m_triggerList->m_selectedLine));
                    if (entry != NULL) {
                        int line = m_conditionEffectList->get_line_value(m_conditionEffectList->m_selectedLine);
                        TriggerCondition *condition = entry->getCondition(line);
                        value = m_conditionTypeDropDown->GetLineValue(m_conditionTypeDropDown->GetChoice());
                        if (condition != NULL && condition->getType() != value) {
                            condition->reset();
                            condition->setType(value);
                            g_game->set_game_mode(0, 0);
                            getViewedPlayer()->deselectAll();
                            m_pickedObject = 0;
                            m_pickedObjectId = -1;
                            m_pickedNextObject = 0;
                            m_pickedNextObjectId = -1;
                            m_pickedAreaAndLocation[0] = -1;
                            m_pickedAreaAndLocation[1] = -1;
                            m_pickedAreaAndLocation[2] = -1;
                            m_pickedAreaAndLocation[3] = -1;
                            m_pickedAreaAndLocation[4] = -1;
                            m_pickedAreaAndLocation[5] = -1;
                            showTriggerCondition(condition->getType(), condition->getIndex(),
                                         m_triggerList->get_line_value(m_triggerList->m_selectedLine));
                        }
                        refreshConditionEffectList(m_triggerList->get_line_value(m_triggerList->m_selectedLine), 2, line);
                    }
                }
                m_chosenConditionType = m_conditionTypeDropDown->GetChoice();
            } else if (from == m_effectTypeDropDown) {
                // A kind of effect chosen, the same way.
                if (getWorld()->m_triggerSystem != NULL) {
                    Trigger *entry =
                        getWorld()->m_triggerSystem->getEntry(m_triggerList->get_line_value(m_triggerList->m_selectedLine));
                    if (entry != NULL) {
                        int line = m_conditionEffectList->get_line_value(m_conditionEffectList->m_selectedLine);
                        TriggerEffect *effect = entry->getEffect(line);
                        value = m_effectTypeDropDown->GetChoice();
                        if (effect != NULL && effect->getType() != value) {
                            effect->reset();
                            effect->setType(value);
                            g_game->set_game_mode(0, 0);
                            getViewedPlayer()->deselectAll();
                            m_pickedObject = 0;
                            m_pickedObjectId = -1;
                            m_pickedNextObject = 0;
                            m_pickedNextObjectId = -1;
                            m_pickedAreaAndLocation[0] = -1;
                            m_pickedAreaAndLocation[1] = -1;
                            m_pickedAreaAndLocation[2] = -1;
                            m_pickedAreaAndLocation[3] = -1;
                            m_pickedAreaAndLocation[4] = -1;
                            m_pickedAreaAndLocation[5] = -1;
                            showTriggerEffect(effect->getType(), effect->getIndex(),
                                         m_triggerList->get_line_value(m_triggerList->m_selectedLine));
                        }
                        refreshConditionEffectList(m_triggerList->get_line_value(m_triggerList->m_selectedLine), 1, line);
                    }
                }
                m_chosenEffectType = m_effectTypeDropDown->GetChoice();
            } else if (from == m_objectListTypeDropDown || from == m_sourcePlayerDropDown) {
                // The source player or the kind of objects: the objects'
                // list made again, its choice kept when it is still there.
                setUnitsTabPlayer(m_sourcePlayerDropDown->GetChoice());
                m_objectListCategory = m_objectListTypeDropDown->GetLineValue(m_objectListTypeDropDown->GetChoice());
                value = m_objectListDropDown->GetLineValue(m_objectListDropDown->GetChoice());
                fillObjectList(m_objectListDropDown, m_objectListCategory);
                if (m_objectListDropDown->GetLineIndexByValue(value) != -1)
                    m_objectListDropDown->SetChoiceByValue(value);
            }
        }
        if (from == m_triggerNameEdit && (action == 4 || action == 0)) {
            // The name field: the trigger's line renamed.
            int line = m_triggerList->m_selectedLine;
            int named = m_triggerList->get_line_value(line);
            applyTriggerFields(named);
            m_triggerList->set_line(line, static_cast<EditPanel *>(m_triggerNameEdit)->getTextNow(), "", named);
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(named);
            if (entry != NULL) {
                ui::TextStyle plain;
                m_triggerList->set_line_styles(
                    line, entry->isValid() == true
                              ? std::array<ui::TextStyle, 3>{{m_validTextStyle, m_validTextStyle, plain}}
                              : std::array<ui::TextStyle, 3>{{m_invalidTextStyle, m_invalidTextStyle, plain}});
            }
        }
        if ((from == m_effectMessageIdEdit || from == m_effectMessageEdit) && (action == 3 || action == 4))
            showStringIdText(static_cast<EditPanel *>(m_effectMessageIdEdit), static_cast<EditPanel *>(m_effectMessageEdit));
        if ((from == m_descriptionStringIdEdit || from == m_triggerDescriptionEdit) && (action == 3 || action == 4))
            showStringIdText(static_cast<EditPanel *>(m_descriptionStringIdEdit), static_cast<EditPanel *>(m_triggerDescriptionEdit));
        if (trigger != -1) {
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
            int line = m_triggerList->get_line_index_by_value(trigger);
            if (entry != NULL && line != -1) {
                ui::TextStyle plain;
                m_triggerList->set_line_styles(
                    line, entry->isValid() == true
                              ? std::array<ui::TextStyle, 3>{{m_validTextStyle, m_validTextStyle, plain}}
                              : std::array<ui::TextStyle, 3>{{m_invalidTextStyle, m_invalidTextStyle, plain}});
            }
        }
        if (otherTrigger != -1) {
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(otherTrigger);
            int line = m_triggerList->get_line_index_by_value(otherTrigger);
            if (entry != NULL && line != -1) {
                ui::TextStyle plain;
                m_triggerList->set_line_styles(
                    line, entry->isValid() == true
                              ? std::array<ui::TextStyle, 3>{{m_validTextStyle, m_validTextStyle, plain}}
                              : std::array<ui::TextStyle, 3>{{m_invalidTextStyle, m_invalidTextStyle, plain}});
            }
        }
        break;
    }
    }
    // The save questions of quitting, opening and making a scenario
    // (at 0x66916a): the editor's screen back on top, the question gone;
    // yes asks for the scenario to be saved first, no goes on.
    if (from->m_name.cString() == NULL)
        return 0;
    if (isNamed(from, "QuitSaveDialog")) {
        g_screenStack->push("Scenario Editor Screen");
        g_panelSystem->deletePanel("QuitSaveDialog");
        if (action == 0)
            saveScenario([] { g_screenStack->show<MainMenuScreen>(); });
        else if (action == 1)
            g_screenStack->show<MainMenuScreen>();
        return 1;
    }
    if (isNamed(from, "OpenSaveDialog")) {
        g_screenStack->push("Scenario Editor Screen");
        g_panelSystem->deletePanel("OpenSaveDialog");
        if (action == 0)
            saveScenario([this] { FUN_006ffdc0(reinterpret_cast<int>(this)); });
        else if (action == 1)
            FUN_006ffdc0(reinterpret_cast<int>(this));
        return 1;
    }
    if (isNamed(from, "NewSaveDialog")) {
        g_screenStack->push("Scenario Editor Screen");
        g_panelSystem->deletePanel("NewSaveDialog");
        if (action == 0)
            saveScenario([this] { g_game->showScenarioCreateDialog(this); });
        else if (action == 1)
            g_game->showScenarioCreateDialog(this);
        return 1;
    }
    return 0;
}

// At 0x43a3d0: the linker's one empty body of one argument (one of the
// nine object buttons at +0x524 passes its state's notice).
void TRIBE_Screen_Sed::FUN_0043a3d0(int unk)
{
}

// 0x669420
// Escape: the viewed player's selection emptied and its first groups
// cleared.
void TRIBE_Screen_Sed::deselectViewedPlayer()
{
    getViewedPlayer()->deselectAll();
    getViewedPlayer()->clearGroups();
}

// 0x669440
// The scenario menu dialog opened (game/ui/tribedialogsedmenu.cpp).
void TRIBE_Screen_Sed::showMenuDialog()
{
    new TRIBE_Dialog_Sed_Menu(this);
}

// 0x6694c0
// The menu's Create Scenario: a changed scenario asks whether to save it
// first ("NewSaveDialog", answered in action), else the new scenario's
// dialog.
void TRIBE_Screen_Sed::createScenario()
{
    if (isChanged())
        popupYesNoCancelDialog(0x2447, "NewSaveDialog");
    else
        g_game->showScenarioCreateDialog(this);
}

// 0x6694f0
// A text button of a text's number (read into a buffer of 0x78).
int TRIBE_Screen_Sed::make_button(Panel *parent, ButtonPanel **out, int textId, int unused)
{
    char text[0x78];
    get_string(textId, text, 0x78);
    return make_button(parent, out, text, NULL, 0, 0);
}

// 0x669540
// TODO(decomp): text3 and text4 are texts (their callers pass pointers),
// kept as numbers in the declaration.
int TRIBE_Screen_Sed::make_button(Panel *parent, ButtonPanel **out, const char *text, const char *text2, int text3,
                                  int text4)
{
    *out = create_button(parent, text, text2, 0, 0, 0, 0, 10, 1, 0);
    if (text3 != 0)
        (*out)->set_text(2, reinterpret_cast<const char *>(text3));
    if (text4 != 0)
        (*out)->set_text(3, reinterpret_cast<const char *>(text4));
    (*out)->move_to_top();
    (*out)->set_visible(0);
    return 1;
}

// 0x6695b0
// A hidden drop-down list for one of the editor's members (its address
// says which), as wide as that list needs, filled with its choices: the
// map sizes, the random map locations, the AI map types, the players, the
// terrains (with their packages' icons), the civilizations of the content
// (with their icons), the AI files, the colours, the films and the
// pictures, the triggers' lists. Lists not named here are left empty.
// Score 0.91 (format arguments passed plain): the calls,
// the tests and the lines added match in order; the executable calls the
// CRT's _itoa template for 32 characters out of
// line (0x665040) where this build calls _itoa_s, builds the format's
// arguments in the spent arguments' space, and passes the content's
// counted pointer to 0x6835e0 through a conditionally destroyed
// temporary (the frame's slots differ).
int TRIBE_Screen_Sed::make_drop_down(Panel *parent, DropDownPanel **out)
{
    int width;
    if (out == &m_personalityDropDown)
        width = 0x14a;
    else if (out == &m_mapSizeDropDown || out == &m_randomMapLocationDropDown || out == &m_defaultTerrainDropDown)
        width = 0xfa;
    else if (out == &m_timeLimitDropDown || out == &m_pregameCinematicDropDown || out == &m_victoryCinematicDropDown || out == &m_lossCinematicDropDown ||
             out == &m_instructionMapDropDown || out == &m_conditionTypeDropDown || out == &m_effectTypeDropDown || out == &m_objectListDropDown ||
             out == &m_objectGroupDropDown)
        width = 0xdc;
    else if (out == &m_aiMapTypeDropDown || out == &m_soundFileDropDown || out == &m_tributeDropDown || out == &m_technologyDropDown ||
             out == &m_attributeDropDown || out == &m_triggerChoiceDropDown || out == &m_aiTriggerDropDown || out == &m_wavFileDropDown ||
             out == &m_aiSignalDropDown)
        width = 200;
    else if (out == &m_startingAgeDropDown)
        width = 0xaa;
    else if (out == &m_playersTabPlayerDropDown || out == &m_playerCountDropDown || out == &m_unitsPlayerDropDown || out == &m_optionsPlayerDropDown ||
             out == &m_diplomacyPlayerDropDown || out == &m_testingDifficultyDropDown || out == &m_changeToPlayerDropDown || out == &m_targetPlayerDropDown ||
             out == &m_sourcePlayerDropDown || out == &m_diplomacyStateDropDown || out == &m_objectListTypeDropDown || out == &m_objectTypeDropDown ||
             out == &m_colorDropDown || out == &m_playerTypeDropDown || out == &m_civilizationDropDown || out == &m_difficultyLevelDropDown ||
             out == &m_maxTeamsDropDown)
        width = 0x96;
    else
        width = 0x82;
    *out = create_drop_down(parent, 0, 0, width, 0x16, 10, this);
    (*out)->move_to_top();
    (*out)->set_visible(0);
    (*out)->ClearChoice();
    GameOptions *options = g_game->getGameOptions().pointer;

    if (out == &m_mapSizeDropDown) {
        // The map sizes of the data set.
        int last = g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_largestMapSize;
        for (int size = 0; size <= last; size++)
            (*out)->AddLine(localizedText(getMapSizeName(size)), size);
        (*out)->SetChoice(1);
    } else if (out == &m_randomMapLocationDropDown) {
        FUN_006835e0(ref_ptr<const DlcOptions>(options->mrefDlcOptions), m_randomMapLocationDropDown, 1);
        (*out)->SetChoice(0);
    } else if (out == &m_aiMapTypeDropDown) {
        FUN_006835e0(ref_ptr<const DlcOptions>(options->mrefDlcOptions), m_aiMapTypeDropDown, 0);
        (*out)->SetChoice(0);
    } else if (out == &m_playerCountDropDown) {
        for (int i = 0; i < 8; i++)
            m_playerCountDropDown->AddLine(0x2877 + i, -1);
        m_playerCountDropDown->SetChoice(0);
    } else if (out == &m_defaultTerrainDropDown) {
        // The terrains the content brings, each with its package's icon.
        std::vector<ref_ptr<DlcPackageTerrain>> terrains =
            getWorld()->getGameOptions()->getDlcOptions().pointer->getTerrains();
        for (std::vector<ref_ptr<DlcPackageTerrain>>::iterator it = terrains.begin(); it != terrains.end(); ++it) {
            ref_ptr<ui::Drawable> icon = (*it).pointer->m_package->GetIcon(0, 0);
            Terrain *terrain = (*it).pointer->m_terrain;
            m_defaultTerrainDropDown->AddIconLine(icon.pointer, terrain->m_name.GetText(), terrain->m_id);
        }
        m_defaultTerrainDropDown->SetChoice(0);
    } else if (out == &m_playerTypeDropDown) {
        m_playerTypeDropDown->AddLine(::GetString("NEW_AI_TAG"), -1);
        m_playerTypeDropDown->AddLine(0x27e4, -1);
        m_playerTypeDropDown->SetChoice(0);
    } else if (out == &m_civilizationDropDown) {
        // The data set's civilizations that one of the content's packages
        // brings, each with its icon.
        std::vector<ref_ptr<Civilization>> civilizations =
            const_cast<GameDataSet *>(g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                ->GetCivilizations(1);
        std::vector<int> brought;
        std::vector<ref_ptr<DlcPackage>> packages = g_game->getGameOptions().pointer->getDlcOptions().pointer->m_packages;
        for (std::vector<ref_ptr<DlcPackage>>::iterator it = packages.begin(); it != packages.end(); ++it) {
            ref_ptr<DlcPackage> package = *it;
            std::vector<ref_ptr<DlcPackageCivilization>> own = package.pointer->GetCivilizations();
            for (std::vector<ref_ptr<DlcPackageCivilization>>::iterator civ = own.begin(); civ != own.end(); ++civ) {
                ref_ptr<DlcPackageCivilization> brings = *civ;
                brought.push_back(brings.pointer->m_civilization->m_id);
            }
        }
        m_civilizationDropDown->SetListLimit(1);
        for (std::vector<ref_ptr<Civilization>>::iterator it = civilizations.begin(); it != civilizations.end();
             ++it) {
            Civilization *civilization = (*it).pointer;
            if (std::find(brought.begin(), brought.end(), (int)civilization->m_id) != brought.end()) {
                ref_ptr<ui::Drawable> icon = civilization->GetIcon(0, 0);
                m_civilizationDropDown->AddIconLine(icon.pointer, localizedText(civilization->m_nameId), civilization->m_id);
            }
        }
        m_civilizationDropDown->SetChoiceByValue(1);
    } else if (out == &m_personalityDropDown) {
        // The AI files (".ai2" ones first when the content has the package
        // 0), and the standard choices in front.
        (*out)->SetListLimit(0);
        bool clear = true;
        if (g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->hasCompatiblePackage(0)) {
            fill_file_list(m_personalityDropDown, StoragePoint::AI, ".ai2", true, -1, false, false, true);
            clear = false;
        }
        fill_file_list(m_personalityDropDown, StoragePoint::AI, ".ai", clear, -1, false, false, true);
        (*out)->SetListLimit(-1);
        m_personalityDropDown->InsertLine(0, localizedText(0x2896), -2);
        m_personalityDropDown->InsertLine(1, localizedText(0x2897), -3);
        m_personalityDropDown->InsertLine(2, g_game->getStringTextByKey("ORIG_AI_TAG"), -4);
        (*out)->SetChoice(0);
    } else if (out == &m_colorDropDown) {
        (*out)->AddLine(0x2988, 0);
        (*out)->AddLine(0x2989, 1);
        (*out)->AddLine(0x298d, 2);
        (*out)->AddLine(0x298a, 3);
        (*out)->AddLine(0x298f, 4);
        (*out)->AddLine(0x298b, 5);
        (*out)->AddLine(0x298e, 6);
        (*out)->AddLine(0x298c, 7);
        (*out)->SetChoice(0);
    } else if (out == &m_pregameCinematicDropDown || out == &m_victoryCinematicDropDown || out == &m_lossCinematicDropDown) {
        fill_file_list(*out, StoragePoint::MOVIES, ".avi", true, -1, true, false, false);
        (*out)->SetChoice(0);
    } else if (out == &m_instructionMapDropDown) {
        fill_file_list(*out, StoragePoint::ROOT, ".bmp", true, -1, true, false, false);
        (*out)->SetChoice(0);
    } else if (out == &m_maxTeamsDropDown) {
        m_maxTeamsDropDown->AddLine(0x4d17, -1);
        m_maxTeamsDropDown->AddLine(0x4d18, -1);
        m_maxTeamsDropDown->AddLine(0x4d19, -1);
        m_maxTeamsDropDown->SetChoice(0);
    } else if (out == &m_technologyDropDown) {
        // The technologies that have a name.
        m_technologyDropDown->SetListLimit(0);
        for (int i = 0; i < getWorld()->m_techTree->m_count; i++) {
            const char *text;
            if (g_localization->GetStringInternal(String("%d", getWorld()->m_techTree->m_techs[i].m_nameId).cString(),
                                                  &text))
                m_technologyDropDown->AddLine(text, i);
        }
        m_technologyDropDown->SetChoice(0);
    } else if (out == &m_objectListDropDown) {
        m_objectListDropDown->SetListLimit(-1);
        m_objectListDropDown->ClearChoice();
        m_objectListCategory = 1;
        fillObjectList(m_objectListDropDown, 1);
        m_objectListDropDown->SetChoice(0);
    } else if (out == &m_objectListTypeDropDown) {
        m_objectListTypeDropDown->SetListLimit(-1);
        m_objectListTypeDropDown->ClearChoice();
        m_objectListTypeDropDown->AddLine(0x2a0d, 1);
        m_objectListTypeDropDown->AddLine(0x2a0e, 2);
        m_objectListTypeDropDown->AddLine(0x2a0f, 4);
        m_objectListTypeDropDown->AddLine(0x2a10, 3);
        m_objectListTypeDropDown->SetChoice(0);
    } else if (out == &m_attributeDropDown) {
        m_attributeDropDown->SetListLimit(0);
        m_attributeDropDown->AddLine(0x285c, 0);
        m_attributeDropDown->AddLine(0x285d, 1);
        m_attributeDropDown->AddLine(0x285b, 3);
        m_attributeDropDown->AddLine(0x285e, 2);
        m_attributeDropDown->AddLine(0x285f, 0xb);
        m_attributeDropDown->AddLine(0x2882, 0x2b);
        m_attributeDropDown->AddLine(0x2883, 0x29);
        m_attributeDropDown->AddLine(0x2884, 0x2c);
        m_attributeDropDown->AddLine(0x2886, 0x28);
        m_attributeDropDown->AddLine(0x2887, 0x15);
        m_attributeDropDown->AddLine(0x2888, 0x14);
        m_attributeDropDown->AddLine(0x2889, 0x25);
        m_attributeDropDown->AddLine(0x2898, 7);
        m_attributeDropDown->SetChoice(0);
    } else if (out == &m_tributeDropDown) {
        m_tributeDropDown->SetListLimit(0);
        m_tributeDropDown->AddLine(0x285c, 0);
        m_tributeDropDown->AddLine(0x285d, 1);
        m_tributeDropDown->AddLine(0x285b, 3);
        m_tributeDropDown->AddLine(0x285e, 2);
        m_tributeDropDown->SetChoice(0);
    } else if (out == &m_diplomacyStateDropDown) {
        m_diplomacyStateDropDown->SetListLimit(0);
        m_diplomacyStateDropDown->AddLine(0x29cd, 0);
        m_diplomacyStateDropDown->AddLine(0x29ce, 1);
        m_diplomacyStateDropDown->AddLine(0x29cf, 3);
        m_diplomacyStateDropDown->SetChoice(0);
    } else if (out == &m_conditionTypeDropDown) {
        fillConditionTypeList();
    } else if (out == &m_effectTypeDropDown) {
        fillEffectTypeList();
    } else if (out == &m_soundFileDropDown) {
    } else if (out == &m_aiTriggerDropDown) {
        // "<text> 1" to "<text> 256".
        char title[0x100];
        title[0] = '\0';
        g_game->get_string(0x29d4, title, 0x100);
        for (int i = 1; i <= 0x100; i++) {
            char number[0x20];
            number[0] = '\0';
            _itoa_s(i, number, sizeof(number), 10);
            char text[0x100];
            formatMessage(text, "%s %s", title, number);
            m_aiTriggerDropDown->AddLine(text, i);
        }
        m_aiTriggerDropDown->SetChoice(0);
    } else if (out == &m_aiSignalDropDown) {
        // "<text> 0" to "<text> 255".
        char title[0x100];
        title[0] = '\0';
        g_game->get_string(0x2a15, title, 0x100);
        for (int i = 0; i <= 0xff; i++) {
            char number[0x20];
            number[0] = '\0';
            _itoa_s(i, number, sizeof(number), 10);
            char text[0x100];
            formatMessage(text, "%s %s", title, number);
            m_aiSignalDropDown->AddLine(text, i);
        }
        m_aiSignalDropDown->SetChoice(0);
    } else if (out == &m_objectGroupDropDown) {
        m_objectGroupDropDown->AddLine(0x2775, -1);
        m_objectGroupDropDown->AddLine(0x28a0, 0);
        m_objectGroupDropDown->AddLine(0x28a2, 2);
        m_objectGroupDropDown->AddLine(0x28a3, 3);
        m_objectGroupDropDown->AddLine(0x28a4, 4);
        m_objectGroupDropDown->AddLine(0x28a5, 6);
        m_objectGroupDropDown->AddLine(0x28a6, 0xc);
        m_objectGroupDropDown->AddLine(0x28a7, 0xd);
        m_objectGroupDropDown->AddLine(0x28aa, 0x12);
        m_objectGroupDropDown->AddLine(0x28ab, 0x14);
        m_objectGroupDropDown->AddLine(0x28ac, 0x15);
        m_objectGroupDropDown->AddLine(0x28ad, 0x16);
        m_objectGroupDropDown->AddLine(0x28ca, 0x17);
        m_objectGroupDropDown->AddLine(0x28b2, 0x1b);
        m_objectGroupDropDown->AddLine(0x28b5, 0x1e);
        m_objectGroupDropDown->AddLine(0x28b7, 0x24);
        m_objectGroupDropDown->AddLine(0x28b8, 0x27);
        m_objectGroupDropDown->AddLine(0x28bb, 0x2c);
        m_objectGroupDropDown->AddLine(0x28bc, 0x2d);
        m_objectGroupDropDown->AddLine(0x28bd, 0x2e);
        m_objectGroupDropDown->AddLine(0x28be, 0x2f);
        m_objectGroupDropDown->AddLine(0x28bf, 0x31);
        m_objectGroupDropDown->AddLine(0x28c0, 0x32);
        m_objectGroupDropDown->AddLine(0x28c1, 0x33);
        m_objectGroupDropDown->AddLine(0x28c2, 0x34);
        m_objectGroupDropDown->AddLine(0x28c4, 0x36);
        m_objectGroupDropDown->AddLine(0x28c8, 0x3a);
        m_objectGroupDropDown->AddLine(0x28c9, 0x3b);
        m_objectGroupDropDown->SetChoice(0);
    } else if (out == &m_objectTypeDropDown) {
        m_objectTypeDropDown->AddLine(0x2775, -1);
        m_objectTypeDropDown->AddLine(0x2a08, 2);
        m_objectTypeDropDown->AddLine(0x2a09, 3);
        m_objectTypeDropDown->AddLine(0x2a0a, 4);
        m_objectTypeDropDown->AddLine(0x2a0b, 1);
        m_objectTypeDropDown->SetChoice(0);
    } else if (out == &m_difficultyLevelDropDown) {
        m_difficultyLevelDropDown->AddLine(0x2a1e, 4);
        m_difficultyLevelDropDown->AddLine(0x2a1f, 3);
        m_difficultyLevelDropDown->AddLine(0x2a20, 2);
        m_difficultyLevelDropDown->AddLine(0x2a21, 1);
        m_difficultyLevelDropDown->AddLine(0x2a22, 0);
        m_difficultyLevelDropDown->SetChoice(0);
    } else if (out == &m_attackStanceDropDown) {
        m_attackStanceDropDown->SetListLimit(0);
        m_attackStanceDropDown->AddLine(0x1027, 3);
        m_attackStanceDropDown->AddLine(0x101a, 2);
        m_attackStanceDropDown->AddLine(0x1026, 1);
        m_attackStanceDropDown->AddLine(0x1025, 0);
    }
    return 1;
}

// 0x66aaf0
// TODO(decomp): the text is passed as create_input's first number.
int TRIBE_Screen_Sed::make_input(Panel *parent, Panel **out, const char *text, int maxLength, int kind, bool useIme,
                                 bool imeOpen)
{
    *out = create_input(parent, reinterpret_cast<int>(text), maxLength, kind, ui::Rect(), useIme, imeOpen, true, false);
    (*out)->move_to_top();
    (*out)->set_visible(0);
    return 1;
}

// 0x66ab40
// An empty hidden list and its scroll bar.
void TRIBE_Screen_Sed::make_list(Panel *parent, ListPanel **out, ScrollBarPanel **scrollBar)
{
    *out = create_list(parent, 0, 0, 0, 0, 10);
    (*out)->set_visible(0);
    (*out)->remove_all_lines();
    *scrollBar = create_auto_scrollbar(*out);
}

// 0x66ab90
int TRIBE_Screen_Sed::make_text(Panel *parent, TextPanel **out, int textId)
{
    if (!create_text(parent, reinterpret_cast<Panel **>(out), textId, 0, 0, 0, 0, 10, false, false, false))
        return 0;
    (*out)->move_to_top();
    (*out)->set_visible(0);
    return 1;
}

// 0x66abe0
int TRIBE_Screen_Sed::make_text(Panel *parent, TextPanel **out, const char *text)
{
    if (!create_text(parent, reinterpret_cast<Panel **>(out), text, 0, 0, 0, 0, 10, false, false, false))
        return 0;
    (*out)->move_to_top();
    (*out)->set_visible(0);
    return 1;
}

// 0x66ac30
// The screen's panels, then a bevel of two rectangles around the view.
// TODO(decomp): the bevel is drawn when two rectangles made alike of the
// screen's are equal, which they always are.
// Score 0.86: this build calls SetRect through a register it loads once,
// the executable through the import each time; the inner rectangle sits
// in another frame slot (two attempts, layout only).
void TRIBE_Screen_Sed::draw()
{
    Panel::draw();
    RECT screen;
    RECT same;
    SetRect(&screen, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
    SetRect(&same, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
    if (m_useBevels && m_mainView != NULL && screen.left == same.left && screen.top == same.top &&
        screen.right == same.right && screen.bottom == same.bottom) {
        ui::DrawContext context(m_renderArea);
        ui::Rect rect = m_mainView->m_rect;
        ui::BevelledBorder border(ui::BevelledBorder::In3, GetBevelColors());
        border.Draw(&context, rect);
        ui::Rect inner(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2);
        border.Draw(&context, inner);
    }
}

// 0x66ae40
WorldPlayer *TRIBE_Screen_Sed::getViewedPlayer()
{
    return g_game->getViewedPlayer();
}

// 0x66ae50
TribeScenario *TRIBE_Screen_Sed::getScenario()
{
    return getWorld()->m_scenario.pointer;
}

// A message of the messages tab: the scenario's text and the help of its
// field (the name is ours).
struct ScenarioMessageEntry {
    ScenarioText *(BaseScenario::*get)();   // +0x0
    LocalizedString help;                   // +0x4
};

// LocalizedString::GetText as this file expands it for the messages' help
// (a number's text through StyledPanel::GetString).
static inline const char *helpText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// 0x66ae60
// The scenario's message of an index (instructions, hints, victory, loss,
// history, scout), the help of its field (texts 30592 to 30596; none for
// the scout) given to `help` when asked.
ScenarioText *TRIBE_Screen_Sed::getScenarioMessage(int index, String *help)
{
    static const std::vector<ScenarioMessageEntry> messages = {
        {&BaseScenario::getDescriptionText, LocalizedString(0x7780)},
        {&BaseScenario::getHintsText, LocalizedString(0x7781)},
        {&BaseScenario::getWinMessageText, LocalizedString(0x7782)},
        {&BaseScenario::getLossMessageText, LocalizedString(0x7783)},
        {&BaseScenario::getHistoricalNotesText, LocalizedString(0x7784)},
        {&BaseScenario::getScoutMessageText, LocalizedString()},
    };
    const ScenarioMessageEntry &message = messages[index];
    if (help != NULL)
        *help = helpText(message.help);
    return (getScenario()->*message.get)();
}

// 0x66b110
World *TRIBE_Screen_Sed::getWorld()
{
    return reinterpret_cast<World *>(g_game->world.get());
}

// 0x66b120
// An object deleted: the members that hold it forget it.
void TRIBE_Screen_Sed::object_deleted(int unk)
{
    if (unk != 0) {
        if (m_pickedObject != 0 && m_pickedObject == unk) {
            m_pickedObject = 0;
            m_pickedObjectId = -1;
        }
        if (m_pickedNextObject != 0 && m_pickedNextObject == unk) {
            m_pickedNextObject = 0;
            m_pickedNextObjectId = -1;
        }
    }
}

// 0x66b180
// The help of the visible panel under the mouse, among the screen's and
// the panel's at +0x350, shown in the message panel; the message panel is
// hidden otherwise.
int TRIBE_Screen_Sed::handle_mouse_move(int x, int y, int control, int shift)
{
    m_messagePanel->set_visible(0);
    for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child)) {
        if (child->m_visible == 1 && child->is_inside(x, y, true) == true) {
            PanelHelp &help = child->get_help();
            if (help.text.Length() != 0) {
                m_messagePanel->show_message(0, help.text.cString(), 0xff, 0, NULL, -1, NULL, -1);
                m_messagePanel->set_visible(1);
            }
        }
    }
    for (Panel *child = m_tabAreaPanel->m_children.GetFirst(); child != NULL;
         child = m_tabAreaPanel->m_children.GetNext(child)) {
        if (child->m_visible == 1 && child->is_inside(x, y, true) == true) {
            const char *text = child->get_help().text.cString();
            if (text != NULL) {
                m_messagePanel->show_message(0, text, 0xff, 0, NULL, -1, NULL, -1);
                m_messagePanel->set_visible(1);
            }
        }
    }
    return StyledPanel::handle_mouse_move(x, y, control, shift);
}

// 0x66b2b0
int TRIBE_Screen_Sed::handle_paint()
{
    Panel::handle_paint();
    m_performancePanel->draw();
    return 0;
}

// 0x66b2d0
// In the editor's program mode: a change of the viewed player's selected
// object updates the panels. TODO(decomp): the two timers are compared,
// the second one restarted, and nothing else follows from them.
int TRIBE_Screen_Sed::handle_update()
{
    if (g_game->prog_mode.pointer->m_mode == 4) {
        WorldPlayer *player = getViewedPlayer();
        if (player->m_selectedObject != m_selectedObject) {
            m_selectedObject = player->m_selectedObject;
            fillGarrisonList();
            FUN_0067ea20();
        }
        unsigned long now = TimeSystem::GetMilliseconds();
        if (unk_0x92c - now >= (unsigned long)unk_0x928) {
            if (get_screen()->get_dialog() == NULL && unk_0x934 - now >= (unsigned long)unk_0x930)
                unk_0x934 = now;
        }
    }
    return StyledPanel::handle_update();
}

// Set while the game runs without its sounds (0xaeefbc).
extern bool g_isGeneratingMap;

// 0x66b360
// The map's tab's Generate Map, every player's selection forgotten first.
// A blank map (the kind at +0x314 1): a new map of the size chosen, of the
// terrain chosen, for the scenario's players. A random or a seed map: the
// "Generating Map" text shown, the map's seed set (the seed field's for a
// seed map, else -1) with the one before kept, the map chosen (its type
// and size given to the game options) made by its script for the number
// of players chosen and Gaia, every player's view on the middle of the
// map, and the sounds silent meanwhile; a failure is shown in a message;
// else the seed set back, the seed used shown, every player's list of
// changed tiles emptied and the whole map seen, and the text hidden.
// TODO(decomp): a failure leaves the sounds silent (0xaeefbc set), and a
// third path is made and never used; both kept.
void TRIBE_Screen_Sed::generateMap()
{
    for (unsigned int i = 0; i < 9; i++)
        getWorld()->m_players[i]->clearSelection();
    int mapSize = m_mapSizeDropDown->GetChoiceValue();
    if (m_mapKind == 1) {
        unsigned char terrain = (unsigned char)m_defaultTerrainDropDown->GetChoiceValue();
        int tiles = getMapSizeTiles(mapSize, -2);
        WorldPlayerIndexIncludingGaia players(getScenario()->getActivePlayerCount().m_value + 1);
        getWorld()->m_map->newFilledMap(getWorld()->m_players[0].get(), getWorld(), terrain, tiles, tiles, players);
        return;
    }
    m_generatingMapText->set_visible(1);
    int seed = g_game->getRandomSeedMap();
    g_game->setRandomSeedMap(m_mapKind == 3 ? atoi(static_cast<EditPanel *>(m_seedEdit)->currentText()) : -1);
    ref_ptr<ScenarioEditorMapDropDownInfo> info =
        m_randomMapLocationDropDown->GetChosenLine()->get_data<ScenarioEditorMapDropDownInfo>();
    ref_ptr<MapInfo> map = info.pointer->m_map;
    int mapType = info.pointer->m_file.pointer != NULL ? 0x3b : info.pointer->m_map.pointer->m_id;
    GameOptions *options = g_game->getGameOptions().pointer;
    options->setUserChosenMapType(mapType);
    options->mMapSize = mapSize;
    FilePath scriptFile;
    FilePath scenarioFile;
    info.pointer->getMapFiles(ref_ptr<const DlcOptions>(options->mrefDlcOptions).pointer, &scriptFile,
                              &scenarioFile);
    FilePath unused;
    g_isGeneratingMap = true;
    int players = m_playerCountDropDown->GetChoice() + 1;
    int tiles = getMapSizeTiles(mapSize, mapType);
    ref_ptr<PlayerMapInfo> playerInfo(new PlayerMapInfoScenarioEditor(getWorld(), players + 1));
    int middle = tiles / 2;
    for (int i = 0; i < 8; i++) {
        getWorld()->m_players[i]->setMapPosition(middle, middle);
        getWorld()->m_players[i]->setViewPosition((float)middle, (float)middle, 0);
    }
    Result result = getWorld()->m_map->generateRandomMap(tiles, tiles, scriptFile, scenarioFile, playerInfo);
    if (!result) {
        popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    } else {
        g_isGeneratingMap = false;
        g_game->setRandomSeedMap(seed);
        char text[24];
        _itoa_s(g_game->getSavedRandomSeedMap(), text, sizeof(text), 10);
        m_usedSeedText->set_text(text, std::vector<TextFontChange>());
        for (int i = 0; i < 8; i++) {
            getWorld()->m_players[i]->m_exploredTiles.clear();
            getWorld()->m_players[i]->seeAll();
        }
        m_generatingMapText->set_visible(0);
    }
}

// The editor's grid spacing, which Control+B steps (view.cpp's).
extern int g_editorGridSpacing;

// 0x66b8f0
// The editor's keys, unless a dialog is up or Alt is held. With Control:
// A toggles the game's +0x64 between 0 and 3, S steps the game's +0x770
// through 0 to 2, the letters of the tabs show them (M map, T terrain,
// P players, U units, D diplomacy, V global victory, O options,
// W messages, C cinematics, R triggers), B counts the grid spacing
// up to 8 (1 without the developer mode) and back to 0, and in
// the developer mode Z and Y call 0x6828e0 and 0x6826e0. Without: Tab
// gives the players' tab's fields the focus, Escape empties the
// selection, the digits choose a player in the tab shown (Gaia for 0
// where it can be chosen), F11 shows or hides the performance panel.
int TRIBE_Screen_Sed::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (get_screen()->get_dialog() != NULL || alt != 0)
        return 0;
    if (control != 0) {
        switch (key) {
        case 'A':
            g_game->frame_draw_mode = g_game->frame_draw_mode == 3 ? 0 : 3;
            return 1;
        case 'S':
        case 's':
            g_game->editor_placement_mode = g_game->editor_placement_mode == 2 ? 0 : g_game->editor_placement_mode + 1;
            return 0;
        case 'M':
            m_mapTabButton->set_state(1);
            showTab(1);
            return 0;
        case 'T':
            m_terrainTabButton->set_state(1);
            showTab(2);
            return 0;
        case 'P':
            m_playersTabButton->set_state(1);
            showTab(3);
            return 0;
        case 'U':
            m_unitsTabButton->set_state(1);
            showTab(4);
            return 0;
        case 'D':
            m_diplomacyTabButton->set_state(1);
            showTab(5);
            return 0;
        case 'V':
            m_globalVictoryTabButton->set_state(1);
            showTab(6);
            return 0;
        case 'O':
            m_optionsTabButton->set_state(1);
            showTab(7);
            return 0;
        case 'W':
            m_messagesTabButton->set_state(1);
            showTab(8);
            return 0;
        case 'C':
            m_cinematicsTabButton->set_state(1);
            showTab(9);
            return 0;
        case 'R':
            m_triggersTabButton->set_state(1);
            showTab(10);
            return 0;
        case 'B':
            g_editorGridSpacing++;
            if (g_game->isDeveloperMode()) {
                if (g_editorGridSpacing > 8)
                    g_editorGridSpacing = 0;
            } else if (g_editorGridSpacing > 1) {
                g_editorGridSpacing = 0;
            }
            return 0;
        case 'Z':
        case 'z':
            if (g_game->isDeveloperMode() == 1)
                writeTriggerDetails();
            return 0;
        case 'Y':
        case 'y':
            if (g_game->isDeveloperMode() == 1)
                writeTriggerNames();
            return 0;
        }
        return 0;
    }
    switch (key) {
    case 9:
        if (m_currentTab == 3 && m_tabAreaPanel->m_focusChain.GetFirst() == NULL)
            m_tabAreaPanel->set_focus_child(m_foodEdit);
        return 0;
    case 0x1b:
        deselectViewedPlayer();
        return 0;
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8': {
        int player = key - '0';
        if (m_currentTab == 7) {
            if (player == 0)
                return 0;
            applyDisabledList(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
            m_optionsPlayerDropDown->SetChoice(player - 1);
            action(m_optionsPlayerDropDown, 3, 0, 0);
            setPlayersTabPlayer(player, false, false);
            m_currentPlayer = player;
            fillDisabledLists(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
            return 0;
        }
        if (m_currentTab == 3) {
            if (player == 0 || m_tabAreaPanel->m_focusChain.GetFirst() != NULL)
                return 0;
            m_playersTabPlayerDropDown->SetChoice(player);
            action(m_playersTabPlayerDropDown, 0, 0, 0);
            return 0;
        }
        if (m_currentTab == 4) {
            m_unitsPlayerDropDown->SetChoice(player);
            action(m_unitsPlayerDropDown, 0, 0, 0);
            return 0;
        }
        if (player == 0)
            return 0;
        if (m_currentTab == 5) {
            player--;
            m_diplomacyPlayerDropDown->SetChoice(player);
            action(m_diplomacyPlayerDropDown, 1, 0, 0);
            return 0;
        }
        setPlayersTabPlayer(player, false, false);
        m_currentPlayer = player;
        return 0;
    }
    case 0x7a:
        if (m_performancePanel->getMode() == 0) {
            if (m_performancePanel != NULL && m_performancePanel->m_visible == 0) {
                ui::Rect area(get_screen_size(), get_area_size());
                parent_resized(area);
            }
            m_performancePanel->setMode(7, 0);
        } else if (m_performancePanel->getMode() == 7) {
            m_performancePanel->setMode(0, 0);
        }
        return 0;
    }
    return 0;
}

// 0x66bfd0
void TRIBE_Screen_Sed::parent_resized(const ui::Rect &area)
{
    placePanels();
    ScreenPanel::parent_resized(area);
}

// 0x66c020
void TRIBE_Screen_Sed::revealWholeMap()
{
    World *world = getWorld();
    world->m_map->set_map_visible(1);
    world->m_map->set_map_fog(0);
    world->m_map->m_unifiedVisMap->addBits(0x4000400);
    world->updatePlayerVisibility();
}

// 0x66c0c0 (the copy of ScenarioText::setStringId the compiler kept out of
// line here; game/campaign/basescenario.cpp defines it the same way, its
// other user)
inline void ScenarioText::setStringId(int textId)
{
    m_textId = textId;
    if (textId != -2) {
        _itoa_s(textId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        m_text = text != NULL ? text : "";
    }
}

// 0x66c110
// The brush size's button chosen, and the game's brush (+0xd4): 1, 3, 5, 7
// or 9 tiles across for the sizes 1 to 5, 2 for any other.
void TRIBE_Screen_Sed::setBrushSize(int size)
{
    if (size != 0) {
        m_brushSize = size;
        (&m_tinyBrushButton)[size - 1]->set_radio_button();
        switch (m_brushSize) {
        case 1:
            g_game->brush_size = 1;
            return;
        case 2:
            g_game->brush_size = 3;
            return;
        case 3:
            g_game->brush_size = 5;
            return;
        case 4:
            g_game->brush_size = 7;
            return;
        case 5:
            g_game->brush_size = 9;
            return;
        default:
            g_game->brush_size = 2;
        }
    }
}

// 0x66c1e0
// The height painted (the game's +0xd2, mode 10), chosen in the list.
void TRIBE_Screen_Sed::setPaintedHeight(short height)
{
    g_game->painted_height = height;
    m_terrainList->select_line(1, height, true);
}

// 0x66c210
// The kind of map (1 blank, 2 random, 3 from a seed): the panels of the
// present kind hidden, then those of the new one shown when asked; its
// button chosen. Nothing is done for kind 0.
void TRIBE_Screen_Sed::setMapKind(int mode, int show)
{
    for (int pass = 0; pass < 2; pass++) {
        int kind;
        int visible;
        if (pass == 0) {
            kind = m_mapKind;
            visible = 0;
        } else {
            if (mode == 0)
                return;
            if (show == 0)
                break;
            visible = 1;
            kind = mode;
        }
        switch (kind) {
        case 1:
            m_mapSizeLabel->set_visible(visible);
            m_mapSizeDropDown->set_visible(visible);
            m_defaultTerrainLabel->set_visible(visible);
            m_defaultTerrainDropDown->set_visible(visible);
            break;
        case 2:
            m_mapSizeLabel->set_visible(visible);
            m_mapSizeDropDown->set_visible(visible);
            m_randomMapLocationLabel->set_visible(visible);
            m_randomMapLocationDropDown->set_visible(visible);
            m_usedSeedLabel->set_visible(visible);
            m_usedSeedText->set_visible(visible);
            break;
        case 3:
            m_mapSizeLabel->set_visible(visible);
            m_mapSizeDropDown->set_visible(visible);
            m_randomMapLocationLabel->set_visible(visible);
            m_randomMapLocationDropDown->set_visible(visible);
            m_seedLabel->set_visible(visible);
            m_seedEdit->set_visible(visible);
            if (visible)
                m_tabAreaPanel->set_focus_child(m_seedEdit);
            break;
        }
    }
    m_mapKind = mode;
    (&m_blankMapButton)[mode - 1]->set_radio_button();
}

// 0x66c360
void TRIBE_Screen_Sed::setMessageEditVisible(int unused, int show)
{
    m_messageEdit->set_visible(show);
}

// 0x66c380
// The victory (3 score, 4 time, 5 custom; the others have no panels of
// their own), as 0x66c210 does the kind of map. The custom victory's
// panels hide the map.
void TRIBE_Screen_Sed::setVictoryKind(int mode, int show)
{
    for (int pass = 0; pass < 2; pass++) {
        int kind;
        int visible;
        if (pass == 0) {
            kind = m_victoryKind;
            visible = 0;
        } else {
            if (mode == 0)
                return;
            if (show == 0)
                break;
            visible = 1;
            kind = mode;
        }
        switch (kind) {
        case 3:
            m_scoreLabel->set_visible(visible);
            m_scoreDropDown->set_visible(visible);
            break;
        case 4:
            m_timeLimitLabel->set_visible(visible);
            m_timeLimitDropDown->set_visible(visible);
            break;
        case 5:
            for (int i = 0; i < 3; i++)
                (&m_conquestCheckBox)[i]->set_visible(visible);
            for (int i = 0; i < 2; i++) {
                (&m_anyOneButton)[i]->set_visible(visible);
                (&m_anyOneLabel)[i]->set_visible(visible);
            }
            m_diamondMap->set_visible(visible);
            m_victoryQuantityLabel->set_visible(visible);
            m_conquestConditionLabel->set_visible(visible);
            m_explorationConditionLabel->set_visible(visible);
            m_relicsConditionLabel->set_visible(visible);
            m_explorationEdit->set_visible(visible);
            m_relicsEdit->set_visible(visible);
            if (visible == 1)
                m_tabAreaPanel->set_focus_child(m_explorationEdit);
            break;
        }
    }
    m_victoryKind = mode;
    (&m_standardVictoryButton)[mode - 1]->set_radio_button();
}

// 0x66c4f0
// The game's mode for placing the master chosen (the game's +0xcc) of the
// player at +0x330: 0x15 for a building of class 0x1b (a wall), 8 for any
// other or none.
void TRIBE_Screen_Sed::setPlacingMode()
{
    Game *game = g_game;
    int master = game->placed_master_id;
    if (master != -1) {
        RGE_Master_Static_Object *object = getWorld()->m_players[m_currentPlayer]->m_masterObjects[master];
        if (object != NULL && object->m_masterType == 0x50 && object->m_objectClass == 0x1b) {
            game->set_game_mode(0x15, 0);
            return;
        }
    }
    game->set_game_mode(8, game->sub_game_mode);
}

// 0x66c560
// The terrain tool (+0x320: 1 terrain, 2 elevation, 3 cliffs, 4 map copy,
// 5 erase), as 0x66c210 does the kind of map: the brush's panels and the
// list of terrains or heights for the tool, and the game's mode of the
// tool; the map copy's buttons are enabled while the map has a copy, whose
// larger side is the brush then.
void TRIBE_Screen_Sed::setTerrainTool(int mode, int show)
{
    for (int pass = 0; pass < 2; pass++) {
        int tool;
        int visible;
        if (pass == 0) {
            tool = m_terrainTool;
            visible = 0;
        } else {
            if (mode == 0)
                return;
            if (show == 0)
                break;
            visible = 1;
            tool = mode;
        }
        fillTerrainToolList(tool);
        m_brushSizeTitle->set_visible(visible);
        for (int i = 0; i < 5; i++) {
            (&m_tinyBrushButton)[i]->set_visible(visible);
            (&m_tinyBrushLabel)[i]->set_visible(visible);
        }
        switch (tool) {
        case 1:
            m_terrainList->set_column(0, 0x18, "");
            m_terrainList->set_visible(visible);
            m_terrainListTitle->set_visible(visible);
            if (visible) {
                setPaintedTerrain(m_terrainList->get_selected_value());
                g_game->set_game_mode(9, 0);
            } else {
                g_game->set_game_mode(0, 0);
            }
            break;
        case 2:
            m_terrainList->set_column(0, m_terrainList->get_line_text_rect(0).width - m_terrainScrollBar->m_rect.width, "");
            m_terrainListTitle->set_visible(visible);
            m_terrainList->set_visible(visible);
            if (visible) {
                setPaintedHeight(m_terrainList->get_selection());
                g_game->set_game_mode(10, 0);
            } else {
                g_game->set_game_mode(0, 0);
            }
            break;
        case 3:
            m_terrainList->set_visible(0);
            m_terrainListTitle->set_visible(0);
            m_brushSizeTitle->set_visible(0);
            for (int i = 0; i < 5; i++) {
                (&m_tinyBrushButton)[i]->set_visible(0);
                (&m_tinyBrushLabel)[i]->set_visible(0);
            }
            if (visible)
                g_game->set_game_mode(0x13, 0);
            else
                g_game->set_game_mode(0, 0);
            break;
        case 4:
            m_terrainList->set_visible(0);
            m_terrainListTitle->set_visible(0);
            m_brushSizeTitle->set_visible(0);
            for (int i = 0; i < 5; i++) {
                (&m_tinyBrushButton)[i]->set_visible(0);
                (&m_tinyBrushLabel)[i]->set_visible(0);
            }
            if (visible) {
                m_copyAreaButton->set_visible(visible);
                m_copyModeTitle->set_visible(visible);
                m_rotateLeftButton->set_visible(visible);
                m_rotateRightButton->set_visible(visible);
                m_flipLeftRightButton->set_visible(visible);
                m_flipUpDownButton->set_visible(visible);
                m_changePlayerButton->set_visible(1);
                m_changePlayerButton->set_state(0);
                m_changeToPlayerDropDown->set_visible(0);
                m_changeToPlayerLabel->set_visible(0);
                int width;
                int height;
                if (getWorld()->m_map->getMapCopySize(&width, &height)) {
                    m_rotateLeftButton->set_enabled(true);
                    m_rotateRightButton->set_enabled(true);
                    m_flipLeftRightButton->set_enabled(true);
                    m_flipUpDownButton->set_enabled(true);
                    m_changePlayerButton->set_enabled(true);
                    g_game->brush_size = width > height ? width : height;
                    m_copyAreaButton->set_text(0, 0x29c3);
                    m_copyModeTitle->set_text(0x29c8);
                    g_game->set_game_mode(0x16, 0);
                } else {
                    m_rotateLeftButton->set_enabled(false);
                    m_rotateRightButton->set_enabled(false);
                    m_flipLeftRightButton->set_enabled(false);
                    m_flipUpDownButton->set_enabled(false);
                    m_changePlayerButton->set_enabled(false);
                    m_changePlayerButton->set_state(0);
                    m_changeToPlayerDropDown->set_visible(0);
                    m_changeToPlayerLabel->set_visible(0);
                    m_copyAreaButton->set_text(0, 0x29c2);
                    m_copyModeTitle->set_text(0x29c9);
                    g_game->set_game_mode(0x11, 0);
                }
            } else {
                m_copyAreaButton->set_visible(0);
                m_rotateLeftButton->set_visible(0);
                m_rotateRightButton->set_visible(0);
                m_flipLeftRightButton->set_visible(0);
                m_flipUpDownButton->set_visible(0);
                m_copyModeTitle->set_visible(0);
                m_changePlayerButton->set_visible(0);
                m_changePlayerButton->set_state(0);
                m_changeToPlayerDropDown->set_visible(0);
                m_changeToPlayerLabel->set_visible(0);
                setBrushSize(m_brushSize);
                g_game->set_game_mode(0, 0);
            }
            break;
        case 5:
            m_terrainList->set_column(0, m_terrainList->get_line_text_rect(0).width, "");
            m_terrainList->set_visible(visible);
            m_terrainListTitle->set_visible(visible);
            m_brushSizeTitle->set_visible(visible);
            for (int i = 0; i < 5; i++) {
                (&m_tinyBrushButton)[i]->set_visible(visible);
                (&m_tinyBrushLabel)[i]->set_visible(visible);
            }
            setBrushSize(m_brushSize);
            if (visible) {
                m_terrainList->set_selection(0);
                g_game->set_game_mode(0x7c, m_terrainList->get_selected_value());
            } else {
                g_game->set_game_mode(0, 0);
            }
            break;
        }
    }
    m_terrainTool = mode;
    (&m_paintTerrainButton)[mode - 1]->set_radio_button();
}

// 0x66cb20
void TRIBE_Screen_Sed::setViewsWorld()
{
    m_mainView->set_world(getWorld());
    m_mainView->set_player(getViewedPlayer());
    m_diamondMap->set_world(getWorld());
    m_diamondMap->set_player(getViewedPlayer());
}

// 0x66cb70
// The fields: the resources (+0x48c to +0x498: food, wood, stone, gold, as
// the player's attributes 0 to 3), the population limit (+0x49c, attribute
// 32), the byte of +0x1704 (+0x4d8, the player's +0x2d7), the name and its
// text's number (+0x4a4, +0x4c8), the type, civilization, starting age, AI
// (-2 the new AI, -4 the original one, -3 none, else a file) and colour.
// TODO(decomp): the byte of +0x1704 is read and written at the world index
// of the player, where the other fields use its place (one less).
// Score 0.80: the fields, the setters and getters, their arguments and the
// order match (every direct call lined up); the executable keeps
// the screen and each value in frame slots (this build in registers). The
// executable merges the tails of the AI choices -3 and else (their
// setAiRulesFileName and the String's end) and keeps -2 and -4 apart, where
// this build merges both pairs: one getScenario and setAiRulesFileName
// fewer here. The compiler's cross-jumping only.
void TRIBE_Screen_Sed::setPlayersTabPlayer(int player, bool apply, bool show)
{
    ScenarioPlayerIndexNoGaia place = m_currentPlayer != 0 ? ScenarioPlayerIndexNoGaia(m_currentPlayer - 1) : g_gaiaScenarioPlayerIndex;
    getViewedPlayer()->deselectAll();
    if (apply) {
        int value = atoi(static_cast<EditPanel *>(m_foodEdit)->currentText());
        getScenario()->setPlayerFood(place.m_value, value);
        getWorld()->m_players[m_currentPlayer]->m_attributes[0] = (float)value;
        value = atoi(static_cast<EditPanel *>(m_woodEdit)->currentText());
        getScenario()->setPlayerWood(place.m_value, value);
        getWorld()->m_players[m_currentPlayer]->m_attributes[1] = (float)value;
        value = atoi(static_cast<EditPanel *>(m_stoneEdit)->currentText());
        getScenario()->setPlayerStone(place.m_value, value);
        getWorld()->m_players[m_currentPlayer]->m_attributes[2] = (float)value;
        value = atoi(static_cast<EditPanel *>(m_goldEdit)->currentText());
        getScenario()->setPlayerGold(place.m_value, value);
        getWorld()->m_players[m_currentPlayer]->m_attributes[3] = (float)value;
        value = atoi(static_cast<EditPanel *>(m_popLimitEdit)->currentText());
        getWorld()->m_players[m_currentPlayer]->m_attributes[32] = (float)value;
        value = atoi(static_cast<EditPanel *>(m_basePriorityEdit)->currentText());
        getScenario()->setPlayerBasePriority(ScenarioPlayerIndexNoGaia(m_currentPlayer), (char)value);
        getWorld()->m_players[m_currentPlayer]->m_basePriority = (unsigned char)value;

        char number[0x1e];
        CopyText(number, static_cast<EditPanel *>(m_playerNameIdEdit)->currentText());
        int textId = -2;
        if (number[0] != '\0')
            textId = atoi(number);
        ScenarioText name(textId, String(static_cast<EditPanel *>(m_tribeNameEdit)->currentText()));
        getScenario()->setPlaceName(place, name);
        getScenario()->setPlayerType(place, m_playerTypeDropDown->GetChoice());
        getScenario()->setPlayerCivilization(place, m_civilizationDropDown->GetChoiceValue());
        getScenario()->setPlayerStartingAge(place.m_value, m_startingAgeDropDown->GetChoiceValue());
        int ai = m_personalityDropDown->GetChoiceValue();
        if (ai == -2) {
            getScenario()->setAiRulesType(place, 1);
            getScenario()->setAiRulesFileName(place, g_aiScripts[0].m_fileName);
        } else if (ai == -4) {
            getScenario()->setAiRulesType(place, 3);
            getScenario()->setAiRulesFileName(place, g_aiScripts[1].m_fileName);
        } else if (ai == -3) {
            getScenario()->setAiRulesType(place, 2);
            String file("NoneAi");
            getScenario()->setAiRulesFileName(place, file);
        } else {
            getScenario()->setAiRulesType(place, 0);
            String file(m_personalityDropDown->GetListSelectionText(0));
            getScenario()->setAiRulesFileName(place, file);
        }
        getViewedPlayer()->setColor(m_colorDropDown->GetChoiceValue());
        getScenario()->setPlayerColor(place.m_value, m_colorDropDown->GetChoiceValue());
    }

    m_currentPlayer = player;
    place = player != 0 ? ScenarioPlayerIndexNoGaia(player - 1) : g_gaiaScenarioPlayerIndex;
    m_playersTabPlayerDropDown->SetChoice(player);
    g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(player));
    if (show == true) {
        setPlayerFieldsVisible(1);
        char text[0x20];
        formatText(text, "%d", getScenario()->getPlayerFood(place.m_value));
        static_cast<EditPanel *>(m_foodEdit)->setText(text);
        formatText(text, "%d", getScenario()->getPlayerWood(place.m_value));
        static_cast<EditPanel *>(m_woodEdit)->setText(text);
        formatText(text, "%d", getScenario()->getPlayerStone(place.m_value));
        static_cast<EditPanel *>(m_stoneEdit)->setText(text);
        formatText(text, "%d", getScenario()->getPlayerGold(place.m_value));
        static_cast<EditPanel *>(m_goldEdit)->setText(text);
        formatText(text, "%d", (long)getWorld()->m_players[m_currentPlayer]->m_attributes[32]);
        static_cast<EditPanel *>(m_popLimitEdit)->setText(text);
        formatText(text, "%d", (unsigned char)getScenario()->getPlayerBasePriority(ScenarioPlayerIndexNoGaia(m_currentPlayer)));
        static_cast<EditPanel *>(m_basePriorityEdit)->setText(text);
        static_cast<EditPanel *>(m_tribeNameEdit)->setText(getScenario()->getPlaceName(place)->m_text.cString());
        int textId = getScenario()->getPlaceName(place)->m_textId;
        if (textId == -2) {
            formatText(text, "");
            static_cast<EditPanel *>(m_playerNameIdEdit)->setText(text);
        } else {
            formatText(text, "%d", textId);
            static_cast<EditPanel *>(m_playerNameIdEdit)->setText(text);
            static_cast<EditPanel *>(m_tribeNameEdit)->setText(GetString(textId));
        }
        m_playerTypeDropDown->SetChoice(getScenario()->getPlayerType(place));
        m_civilizationDropDown->SetChoiceByValue(getScenario()->getPlayerCivilization(place));
        m_startingAgeDropDown->SetChoice(m_startingAgeDropDown->GetLineIndexByValue(getScenario()->getPlayerStartingAge(place.m_value)));
        int aiLine = m_personalityDropDown->GetLineIndexByText(getScenario()->getAiRulesFileName(place.m_value).cString());
        unsigned char color = getScenario()->getPlayerColor(place.m_value);
        m_colorDropDown->SetChoiceByValue(color);
        getViewedPlayer()->setColor(color);
        int line;
        if (getScenario()->getAiRulesType(place) == 1)
            line = 0;
        else if (getScenario()->getAiRulesType(place) == 2)
            line = 1;
        else if (getScenario()->getAiRulesType(place) == 3)
            line = 2;
        else
            line = aiLine < 0 ? 0 : aiLine;
        m_personalityDropDown->SetChoice(line);
    }
}

// 0x66d4d0, 0x666290 (lambda)
// A tab chosen (1 Map to 10 Triggers; 11 for the tab shown again): the
// panels of the tab shown are hidden and their choices kept, then those of
// the new tab are shown and given the scenario's values; the tab's button
// is then pressed and the screen laid out again.
// Compares at 0.89 after two attempts: the calls, their arguments and the
// tests follow the executable's in order; the differences are the loops'
// counters (the executable counts down over pointers into the runs of
// panels) and the frame's slots.
void TRIBE_Screen_Sed::showTab(int tab)
{
    m_isTabReady = false;
    int mode = 1;
    for (int pass = 0; pass < 2; pass++) {
        int shown;
        if (pass == 0) {
            mode = m_currentTab;
            shown = 0;
        } else {
            shown = 1;
            if (tab != 11)
                mode = tab;
        }
        switch (mode) {
        case 1: // the map
            m_mapTitle->set_visible(shown);
            for (int i = 0; i < 3; i++) {
                (&m_blankMapButton)[i]->set_visible(shown);
                (&m_blankMapLabel)[i]->set_visible(shown);
            }
            m_generateMapButton->set_visible(shown);
            m_diamondMap->set_visible(shown);
            if (shown)
                setMapKind(m_mapKind, 1);
            else
                setMapKind(0, 0);
            break;
        case 2: // the terrain
            m_brushSizeTitle->set_visible(shown);
            m_brushTypeTitle->set_visible(shown);
            m_terrainListTitle->set_visible(shown);
            m_terrainList->set_visible(shown);
            m_changePlayerButton->set_visible(0);
            m_changePlayerButton->set_state(0);
            m_changeToPlayerDropDown->set_visible(0);
            m_changeToPlayerLabel->set_visible(0);
            for (int i = 0; i < 5; i++) {
                (&m_tinyBrushButton)[i]->set_visible(shown);
                (&m_tinyBrushLabel)[i]->set_visible(shown);
            }
            for (int i = 0; i < 5; i++) {
                (&m_paintTerrainButton)[i]->set_visible(shown);
                (&m_paintTerrainLabel)[i]->set_visible(shown);
            }
            m_diamondMap->set_visible(shown);
            if (shown) {
                setBrushSize(m_brushSize);
                setTerrainTool(m_terrainTool, 1);
            } else {
                setBrushSize(0);
                setTerrainTool(0, 0);
            }
            m_aiMapTypeLabel->set_visible(shown);
            m_aiMapTypeDropDown->set_visible(shown);
            if (shown) {
                int type = g_game->getGameOptions().pointer->getMapType();
                m_aiMapTypeDropDown->ChoiceFromListSelection([type](const TextPanel::Line *line) {
                    ref_ptr<ScenarioEditorMapDropDownInfo> data(
                        static_cast<ScenarioEditorMapDropDownInfo *>(line->m_data.pointer));
                    return (data.pointer->m_file.pointer != NULL ? 0x3b : data.pointer->m_map.pointer->m_id) == type;
                });
                m_tabAreaPanel->set_focus_child(m_terrainList);
            }
            break;
        case 3: // the players
            reinterpret_cast<Panel *>(m_selectedObjectPanel)->set_visible(0);
            m_playersTabPlayerDropDown->set_visible(shown);
            m_playerCountDropDown->set_visible(shown);
            for (int i = 0; i < 5; i++) {
                (&m_foodLabel)[i]->set_visible(shown);
                (&m_foodEdit)[i]->set_visible(shown);
            }
            m_tribeNameEdit->set_visible(shown);
            m_tribeNameLabel->set_visible(shown);
            for (int i = 0; i < 2; i++) {
                (&m_playerTypeLabel)[i]->set_visible(shown);
                (&m_playerTypeDropDown)[i]->set_visible(shown);
            }
            m_playerCountLabel->set_visible(shown);
            m_startingAgeDropDown->set_visible(shown);
            m_startingAgeLabel->set_visible(shown);
            m_playerNameIdEdit->set_visible(shown);
            m_playerNameIdLabel->set_visible(shown);
            m_personalityLabel->set_visible(shown);
            m_personalityDropDown->set_visible(shown);
            m_colorDropDown->set_visible(shown);
            m_colorLabel->set_visible(shown);
            m_basePriorityLabel->set_visible(shown);
            m_basePriorityEdit->set_visible(shown);
            if (shown) {
                m_startingAgeDropDown->SetChoiceByValue(getScenario()->getPlayerStartingAge(m_currentPlayer - 1));
                setPlayersTabPlayer(m_currentPlayer, 0, 1);
                m_foodEdit->set_visible(1);
                m_tabAreaPanel->set_focus_child(NULL);
                m_diamondMap->set_visible(0);
                setPlayerFieldsVisible(shown);
            } else {
                setPlayersTabPlayer(m_currentPlayer, 1, 0);
                m_diamondMap->set_visible(1);
                refreshPlayerLists();
                setPlayerFieldsVisible(shown);
            }
            break;
        case 4: // the units
            m_unitsPlayerDropDown->set_visible(shown);
            m_unitList->set_visible(shown);
            m_garrisonList->set_visible(shown);
            m_garrisonTitle->set_visible(shown);
            m_garrisonDeleteButton->set_visible(shown);
            m_garrisonDeleteLabel->set_visible(shown);
            reinterpret_cast<Panel *>(m_selectedObjectPanel)->set_visible(shown);
            m_placeButton->set_visible(shown);
            m_deleteUnitButton->set_visible(shown);
            m_moveButton->set_visible(shown);
            m_rotateButton->set_visible(shown);
            m_selectButton->set_visible(shown);
            if (shown)
                m_placeButton->set_radio_button();
            m_placeLabel->set_visible(shown);
            m_deleteUnitLabel->set_visible(shown);
            m_moveLabel->set_visible(shown);
            m_rotateLabel->set_visible(shown);
            m_selectLabel->set_visible(shown);
            unk_0x524->set_visible(0);
            unk_0x528->set_visible(0);
            unk_0x52c->set_visible(0);
            unk_0x530->set_visible(0);
            unk_0x534->set_visible(0);
            unk_0x538->set_visible(0);
            unk_0x53c->set_visible(0);
            unk_0x540->set_visible(0);
            unk_0x544->set_visible(0);
            m_unitsCategoryButton->set_visible(shown);
            m_buildingsCategoryButton->set_visible(shown);
            m_heroesCategoryButton->set_visible(shown);
            m_otherCategoryButton->set_visible(shown);
            if (shown)
                m_unitsCategoryButton->set_radio_button();
            m_diamondMap->set_visible(shown);
            if (shown) {
                m_unitCategory = 1;
                setUnitsTabPlayer(m_currentPlayer);
                selectUnitToPlace(static_cast<short>(m_unitList->get_selection()));
                set_focus_child(m_unitList);
                setPlacingMode();
                g_game->set_game_mode(g_game->game_mode, 4);
                if (g_game->placed_master_id != -1 && g_game->getViewedPlayer() != NULL) {
                    WorldPlayer *viewed = g_game->getViewedPlayer();
                    WorldPlayer *player = getWorld()->m_players[viewed->m_index].get();
                    short master = g_game->placed_master_id;
                    m_selectedObjectPanel->setMaster(player->m_masterObjects[master], g_game->getViewedPlayer());
                } else {
                    m_selectedObjectPanel->setMaster(NULL, NULL);
                }
                hideSelectedObjectPanels();
            } else {
                if (static_cast<unsigned int>(m_currentPlayer) < 1 || static_cast<unsigned int>(m_currentPlayer) > 8) {
                    m_currentPlayer = 1;
                    setPlayersTabPlayer(1, 0, 0);
                }
                g_game->set_game_mode(0, 0);
                selectUnitToPlace(-1);
                set_focus_child(m_tabAreaPanel);
            }
            break;
        case 5: // the diplomacy
            if (static_cast<unsigned int>(m_currentPlayer) < 1)
                m_currentPlayer = 1;
            m_diplomacyPlayerDropDown->set_visible(shown);
            for (int i = 0; i <= m_playerCountDropDown->GetChoice(); i++) {
                (&m_player1NumberText)[i]->set_visible(shown);
                if (i == m_currentPlayer - 1) {
                    (&m_player1AlliedVictoryCheckBox)[i]->set_visible(shown);
                } else {
                    (&m_player1AlliedVictoryCheckBox)[i]->set_visible(0);
                    (&m_player1AllyButton)[i * 3]->set_visible(shown);
                    (&m_player1NeutralButton)[i * 3]->set_visible(shown);
                    (&m_player1EnemyButton)[i * 3]->set_visible(shown);
                }
            }
            m_allyLabel->set_visible(shown);
            m_neutralLabel->set_visible(shown);
            m_enemyLabel->set_visible(shown);
            m_alliedVictoryLabel->set_visible(shown);
            m_lockTeamsCheckBox->set_visible(shown);
            m_lockTeamsLabel->set_visible(shown);
            m_playersChooseTeamsCheckBox->set_visible(shown);
            m_playersChooseTeamsLabel->set_visible(shown);
            m_randomStartPointsCheckBox->set_visible(shown);
            m_randomStartPointsLabel->set_visible(shown);
            m_maxTeamsDropDown->set_visible(shown);
            m_maxTeamsLabel->set_visible(shown);
            m_diamondMap->set_visible(shown);
            if (shown)
                fillDiplomacyTab(m_currentPlayer - 1);
            else
                applyDiplomacyTab(m_currentPlayer - 1);
            break;
        case 6: // the victory
            m_victoryConditionTitle->set_visible(shown);
            for (int i = 0; i < 5; i++) {
                (&m_standardVictoryLabel)[i]->set_visible(shown);
                (&m_standardVictoryButton)[i]->set_visible(shown);
            }
            m_diamondMap->set_visible(shown);
            if (shown) {
                fillVictoryTab();
                setVictoryKind(m_victoryKind, 1);
            } else {
                applyVictoryTab();
                setVictoryKind(0, 0);
            }
            break;
        case 7: // the options
            if (!shown) {
                m_diamondMap->set_visible(1);
                applyDisabledList(m_disabledListKind, m_optionsPlayerDropDown->GetChoice());
                m_disabledListKind = shown;
            } else {
                m_disabledListKind = 0;
                m_diamondMap->set_visible(0);
                m_fullTechTreeCheckBox->set_state(static_cast<short>(getScenario()->getRule(2)));
                m_goToViewButton->set_enabled(getScenario()->m_viewX != -1);
                if (m_currentPlayer != 0) {
                    m_optionsPlayerDropDown->SetChoice(m_currentPlayer - 1);
                } else {
                    m_optionsPlayerDropDown->SetChoice(0);
                    m_currentPlayer = 1;
                }
            }
            m_fullTechTreeLabel->set_visible(shown);
            m_fullTechTreeCheckBox->set_visible(shown);
            m_optionsPlayerDropDown->set_visible(shown);
            if (shown)
                m_optionsPlayerDropDown->SetChoice(m_currentPlayer - 1);
            else
                m_currentPlayer = m_optionsPlayerDropDown->GetChoice() + 1;
            m_disabledKindTitle->set_visible(shown);
            m_testingDifficultyLabel->set_visible(shown);
            m_testingDifficultyDropDown->set_visible(shown);
            for (int i = 0; i < 3; i++) {
                (&m_disableBuildingsButton)[i]->set_visible(shown);
                m_disableKindLabels[i]->set_visible(shown);
            }
            m_disabledListLabel->set_visible(shown);
            m_fullListLabel->set_visible(shown);
            m_disabledList->set_visible(shown);
            m_fullList->set_visible(shown);
            m_disableAllButton->set_visible(shown);
            m_enableAllButton->set_visible(shown);
            m_disableButton->set_visible(shown);
            m_enableButton->set_visible(shown);
            m_setViewButton->set_visible(shown);
            m_goToViewButton->set_visible(shown);
            break;
        case 8: { // the messages
            for (int i = 0; i < 6; i++) {
                (&m_instructionsButton)[i]->set_visible(shown);
                (&m_instructionsLabel)[i]->set_visible(shown);
            }
            (&m_instructionsButton)[m_messageIndex]->set_radio_button();
            m_messageStringIdEdit->set_visible(shown);
            m_messageStringIdLabel->set_visible(shown);
            // TODO(decomp): a buffer of 20 bytes, filled as one of 0x1000.
            char number[20];
            if (shown) {
                String help;
                ScenarioText *message = getScenarioMessage(m_messageIndex, &help);
                static_cast<EditPanel *>(m_messageEdit)->setText(message->m_text.cString());
                if (message->m_textId == -2)
                    formatText(number, "");
                else
                    formatText(number, "%d", message->m_textId);
                static_cast<EditPanel *>(m_messageStringIdEdit)->setText(number);
                m_messageEdit->set_help_info(PanelHelp(help, -1));
                setMessageEditVisible(unk_0x338, 1);
                m_diamondMap->set_visible(0);
                m_tabAreaPanel->set_focus_child(m_messageEdit);
            } else {
                String help;
                ScenarioText *message = getScenarioMessage(m_messageIndex, &help);
                String text(static_cast<EditPanel *>(m_messageEdit)->currentText());
                message->m_textId = -2;
                message->m_text = text;
                strcpy_s(number, static_cast<EditPanel *>(m_messageStringIdEdit)->currentText());
                int id = number[0] != '\0' ? atoi(number) : -2;
                message->m_textId = id;
                if (id != -2)
                    message->m_text = localizedText(id);
                setMessageEditVisible(0, 0);
                m_diamondMap->set_visible(1);
                Panel::vfunc_10();
            }
            break;
        }
        case 9: // the cinematics
            for (int i = 0; i < 4; i++) {
                (&m_pregameCinematicLabel)[i]->set_visible(shown);
                (&m_pregameCinematicDropDown)[i]->set_visible(shown);
            }
            if (shown) {
                for (int i = 0; i < 4; i++)
                    (&m_pregameCinematicDropDown)[i]->SetChoice(0);
                m_tabAreaPanel->set_focus_child(m_pregameCinematicDropDown);
                m_pregameCinematicDropDown->SetChoice(m_pregameCinematicDropDown->GetLineIndexByText(getWorld()->scenario()->m_movie.cString()));
                m_victoryCinematicDropDown->SetChoice(m_victoryCinematicDropDown->GetLineIndexByText(getWorld()->scenario()->m_winMovie.cString()));
                m_lossCinematicDropDown->SetChoice(m_lossCinematicDropDown->GetLineIndexByText(getWorld()->scenario()->m_lossMovie.cString()));
                int line = m_instructionMapDropDown->GetLineIndexByText(getWorld()->scenario()->m_missionBitmap.cString());
                if (line == -1) {
                    m_instructionMapDropDown->AddLine(getWorld()->scenario()->m_missionBitmap.cString(), -1);
                    line = m_instructionMapDropDown->GetLineIndexByText(getWorld()->scenario()->m_missionBitmap.cString());
                }
                m_instructionMapDropDown->SetChoice(line);
            } else {
                {
                    String movie(m_pregameCinematicDropDown->GetListSelectionText(0));
                    getWorld()->scenario()->m_movie = movie;
                }
                {
                    String movie(m_victoryCinematicDropDown->GetListSelectionText(0));
                    getWorld()->scenario()->m_winMovie = movie;
                }
                {
                    String movie(m_lossCinematicDropDown->GetListSelectionText(0));
                    getWorld()->scenario()->m_lossMovie = movie;
                }
                {
                    String bitmap(m_instructionMapDropDown->GetListSelectionText(0));
                    getWorld()->scenario()->m_missionBitmap = bitmap;
                }
            }
            break;
        case 10: // the triggers
            m_triggerList->set_visible(shown);
            m_triggersTitle->set_visible(shown);
            m_triggerInfoButton->set_visible(shown);
            m_newTriggerButton->set_visible(shown);
            m_deleteTriggerButton->set_visible(shown);
            m_conditionsEffectsTitle->set_visible(shown);
            m_conditionEffectList->set_visible(shown);
            m_triggerUpButton->set_visible(shown);
            m_triggerDownButton->set_visible(shown);
            m_conditionEffectUpButton->set_visible(shown);
            m_conditionEffectDownButton->set_visible(shown);
            m_newConditionButton->set_visible(shown);
            m_newEffectButton->set_visible(shown);
            m_deleteConditionEffectButton->set_visible(shown);
            m_diamondMap->set_visible(shown);
            reinterpret_cast<Panel *>(m_selectedObjectPanel)->set_visible(0);
            hideTriggerFields();
            if (shown == 1) {
                g_game->set_game_mode(0, 0);
                getViewedPlayer()->deselectAll();
                m_pickedObject = 0;
                m_pickedObjectId = -1;
                m_pickedNextObject = 0;
                m_pickedNextObjectId = -1;
                for (int i = 0; i < 6; i++)
                    m_pickedAreaAndLocation[i] = -1;
                m_pickedObjectIds.clear();
                m_chosenTriggerLine = -1;
                m_chosenConditionEffectLine = -1;
                m_chosenEffectType = -1;
                m_chosenConditionType = -1;
                Panel *order[4] = {m_triggerNameEdit, m_descriptionStringIdEdit, m_descriptionOrderEdit, m_triggerDescriptionEdit};
                set_tab_order(order, 4);
                m_effectMessageEdit->set_tab_order(m_effectMessageIdEdit, m_effectMessageIdEdit);
                m_effectMessageIdEdit->set_tab_order(m_effectMessageEdit, m_effectMessageEdit);
                m_panelNumberEdit->set_tab_order(static_cast<Panel *>(NULL), static_cast<Panel *>(NULL));
                refreshTriggerList(-1);
                m_chosenTriggerLine = m_triggerList->m_selectedLine;
                int trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                refreshConditionEffectList(trigger, 0, -1);
                m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
                showTrigger(trigger);
                m_objectListCategory = 1;
                m_objectListTypeDropDown->SetChoiceByValue(1);
                fillObjectList(m_objectListDropDown, m_objectListCategory);
                m_triggerList->set_scroll_while_held(true);
                m_conditionEffectList->set_scroll_while_held(false);
            } else {
                int trigger = m_triggerList->get_line_value(m_chosenTriggerLine);
                int line = m_chosenConditionEffectLine;
                applyTriggerFields(trigger);
                applyConditionEffectFields(trigger, line);
                m_triggerDescriptionLabel->set_visible(0);
                m_triggerDescriptionEdit->set_visible(0);
                m_descriptionStringIdLabel->set_visible(0);
                m_descriptionStringIdEdit->set_visible(0);
                m_triggerNameLabel->set_visible(0);
                m_triggerNameEdit->set_visible(0);
                m_triggerStateLabel->set_visible(0);
                m_triggerOnButton->set_visible(0);
                m_triggerOffButton->set_visible(0);
                m_triggerLoopingLabel->set_visible(0);
                m_loopingYesButton->set_visible(0);
                m_loopingNoButton->set_visible(0);
                m_descriptionOrderEdit->set_visible(0);
                m_descriptionOrderLabel->set_visible(0);
                m_objectiveLabel->set_visible(0);
                m_objectiveYesButton->set_visible(0);
                m_objectiveNoButton->set_visible(0);
            }
            break;
        }
    }
    if (tab != 11) {
        m_currentTab = tab;
        if (tab != 0)
            (&m_mapTabButton)[tab - 1]->set_radio_button();
        ui::Position position = get_screen_size();
        ui::Position size = get_area_size();
        ui::Rect area(position.x, position.y, size.x, size.y);
        parent_resized(area);
    }
    m_isTabReady = true;
}

// 0x66e9e0
// A text of the string tables into a buffer of a size (Panel's get_string
// with its arguments in another order).
int TRIBE_Screen_Sed::copyStringText(char *buffer, int id, int size)
{
    return get_string(id, buffer, size);
}

// 0x66ea00
// The terrain painted (the game's byte at +0xd1, mode 9), chosen in the list.
void TRIBE_Screen_Sed::setPaintedTerrain(unsigned char terrain)
{
    g_game->painted_terrain = terrain;
    m_terrainList->select_line(1, (short)m_terrainList->get_line_index_by_value(terrain), true);
}
