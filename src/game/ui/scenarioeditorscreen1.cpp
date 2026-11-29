// scenarioeditorscreen1.cpp: the scenario editor's screen (TRIBE_Screen_Sed),
// its functions from 0x66ea40 on.
//
// Original path: game/ui/scenarioeditorscreen1.cpp (the source path 0x66ea40
// passes). Where the file ends is not known: every TRIBE_Screen_Sed function
// from 0x66ea40 to about 0x685000 is put here. Partly reconstructed: the
// functions the editor's construction and its first frames reach.

// The developer's trigger dump (0x6828e0) calls strncat, which /sdl rejects
// without this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/scenarioeditorscreen.h"
#include "terrain.h"
#include "game/dlc/dlcpackageterrain.h"
#include "engine/ui/formfield.h"
#include "engine/core/strformat.h"
#include "game/filetypes/randommap/randommapfile.h"
#include "game/settings/randommapgroupmanager.h"
#include "game/settings/mapinfo.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/sprite.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/textpanel.h"
#include "game/baseworld.h"
#include "game/campaign/basescenario.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/dlcpackageunit.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/game.h"
#include "game/gamescope.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/ui/scenarioeditorpanelobject.h"
#include "game/ui/savefilescreen.h"
#include "game/ui/scenariocreatedialog.h"
#include "game/ui/mainmenuscreen.h"
#include "game/ui/statusmessage.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "game/world.h"
#include "game/ui/messagepanel.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayergaia.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterplayer.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "techtree.h"
#include "techtreelayout.h"
#include "tmasterobject.h"
#include "tvw_dmap.h"
#include "tvw_main.h"
#include "unit.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// ScenarioServer's inline getter (game/campaign/scenarioserver.h), defined
// here, where DlcOptions is complete.
inline ref_ptr<const DlcOptions> ScenarioServer::getDlcOptions()
{
    return m_dlcOptions;
}

// Raises DAT_00af2740 while the world's new game runs (baseworld.cpp's, the
// same inline object).
struct NewGameScope {
    NewGameScope() { DAT_00af2740++; }
    ~NewGameScope() { DAT_00af2740--; }
};

// ---- 0x66ea40 to 0x675000 ----
//
// In this part but not written: 0x66ef00, PanelHelp's constructor of a text
// and a number, which the compiler keeps out of line once 0x66f4e0 has used
// up its budget for inlining (engine/ui/panel.h).

// A text of the string tables, "" when there is none. Inline (forced: the
// binary expands it at each of 0x66f4e0's hundred uses).
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A LocalizedString's text, as LocalizedString::GetText (inline here, forced:
// the units' lists 0x67dc10 and 0x67dea0 expand it).
static __forceinline const char *localizedText(const LocalizedString &text)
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
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// Whether a LocalizedString's text is in the string tables (a text not
// looked up is). Inline; 0x67b500 is the copy the compiler kept out of line
// for 0x67ea60's predicate.
static inline bool isRegistered(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return true;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, s_number, 100, 10);
        return g_localization->GetStringInternal(s_number, NULL);
    }
    if (text.m_keyOrText.Length() > 0)
        return g_localization->GetStringInternal(text.m_keyOrText.cString(), NULL);
    return false;
}

// The unit of a number in the packages' lists (unit.h), the last
// expansion's first, as AddUnit looks; null for none. Inline.
static inline Unit *findPackageUnit(int id)
{
    for (int i = 0; i < static_cast<int>(g_unitsDlc3.size()); i++)
        if (g_unitsDlc3[i].pointer->m_id == id)
            return g_unitsDlc3[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsDlc2.size()); i++)
        if (g_unitsDlc2[i].pointer->m_id == id)
            return g_unitsDlc2[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsDlc1.size()); i++)
        if (g_unitsDlc1[i].pointer->m_id == id)
            return g_unitsDlc1[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsForgottenBase.size()); i++)
        if (g_unitsForgottenBase[i].pointer->m_id == id)
            return g_unitsForgottenBase[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsConquerors.size()); i++)
        if (g_unitsConquerors[i].pointer->m_id == id)
            return g_unitsConquerors[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsBase.size()); i++)
        if (g_unitsBase[i].pointer->m_id == id)
            return g_unitsBase[i].pointer;
    for (int i = 0; i < static_cast<int>(g_unitsExpansionsKings.size()); i++)
        if (g_unitsExpansionsKings[i].pointer->m_id == id)
            return g_unitsExpansionsKings[i].pointer;
    return NULL;
}

// The game's content options, a counted copy. Forced inline: the
// executable expands it with its named result's flag (0x66ea40, 0x67dea0).
static __forceinline ref_ptr<const DlcOptions> contentOf(GameOptions *options)
{
    ref_ptr<const DlcOptions> content(options->mrefDlcOptions);
    return content;
}

// The formatting into a buffer the executable inlines, with a size of
// 0x1000 whatever the buffer's, its arguments taken by value (as world.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

// 0x66ea40
// Compares at 0.88 (0.95 when written, before other functions of the file
// were added): the calls, the random draws at :2649 and :2655 and the
// stores are the executable's in order; the executable expands the unused
// vector's destruction, which this build calls out of line now (the
// compiler's inlining budget). contentOf gives the content's
// counted temporary the executable's flag.
void TRIBE_Screen_Sed::selectUnitToPlace(short line)
{
    if (line == -1) {
        g_game->setPlacedMaster(-1, 0, 0);
    } else {
        // TODO(decomp): the package units are listed and not used.
        std::vector<ref_ptr<DlcPackageUnit>> units =
            contentOf(getWorld()->getGameOptions()).pointer->getUnits();
        int id = m_unitList->get_selected_value();
        Unit *unit = findPackageUnit(id);
        unsigned short frame = 0;
        if (unit != NULL) {
            RGE_Master_Static_Object *master = getWorld()->getViewPlayer()->m_masterObjects[unit->m_id];
            RGE_Sprite *sprite;
            if (master != NULL && (sprite = master->m_standingSprite) != NULL && (sprite->m_sequenceType & 4) != 0) {
                if (sprite->m_angleCount == 1) {
                    short count = sprite->m_frameCount;
                    unsigned short drawn =
                        static_cast<unsigned short>(debug_rand(__FILE__, __LINE__) * count / 0x7fff); // :2649
                    frame = static_cast<short>(drawn) < count ? drawn : static_cast<unsigned short>(count - 1);
                } else {
                    short count = sprite->m_angleCount;
                    frame = static_cast<unsigned short>(debug_rand(__FILE__, __LINE__) * count / 0x7fff); // :2655
                    if (static_cast<short>(frame) >= count)
                        frame = static_cast<unsigned short>(count - 1);
                }
            }
            g_game->setPlacedMaster(static_cast<short>(unit->m_id), 0, frame);
        }
    }
    m_unitList->select_line(1, line, true);
}

// 0x66ee00
void TRIBE_Screen_Sed::setUnitsTabPlayer(int player)
{
    WorldPlayer *previous = g_game->getViewedPlayer();
    float viewX = previous->m_viewX;
    short mapX = previous->m_mapX;
    short mapY = previous->m_mapY;
    float viewY = previous->m_viewY;
    g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(player));
    m_currentPlayer = player;
    WorldPlayer *viewed = g_game->getViewedPlayer();
    viewed->setViewPosition(viewX, viewY, 0);
    viewed->setMapPosition(mapX, mapY);
    m_mainView->set_player(viewed);
    m_diamondMap->set_player(viewed);
    m_unitsPlayerDropDown->SetChoice(player);
    if (viewed == NULL)
        m_unitList->remove_all_lines();
    else
        fillUnitList(m_unitList, m_unitCategory);
}

// 0x66ef70
int TRIBE_Screen_Sed::fill_file_list(DropDownPanel *list, StoragePoint point, const char *extension, bool clear,
                                     int value, bool addNone, bool addRandom, bool fullNames)
{
    if (extension == NULL || *extension == '\0')
        return 0;
    if (clear)
        list->ClearChoice();
    if (addNone)
        list->AddLine(0x2775, value); // " <None> "
    if (addRandom)
        list->AddLine(0x277b, value); // "Random"
    String pattern("*%s", extension);
    std::vector<TFileInfo> files;
    g_fileSystem->FindAllMatchingFiles(pattern.cString(), point, &files, (FindFlags)0x41);
    int count = 0;
    for (unsigned int i = 0; i < files.size(); i++) {
        count++;
        if (fullNames) {
            list->AddLine(files[i].name.cString(), value == -1 ? count : value);
        } else {
            String base = GetBaseName(files[i].name);
            list->AddLine(base.cString(), value == -1 ? count : value);
        }
    }
    return count;
}

// 0x66f1f0
void TRIBE_Screen_Sed::refreshPlayerLists()
{
    unsigned int count = m_playerCountDropDown->GetChoice() + 1;
    for (unsigned int i = 0; i < 8; i++)
        getScenario()->setPlayerState(ScenarioPlayerIndexNoGaia(i), i < count);
    m_optionsPlayerDropDown->ClearChoice();
    m_diplomacyPlayerDropDown->ClearChoice();
    m_playersTabPlayerDropDown->ClearChoice();
    m_unitsPlayerDropDown->ClearChoice();
    m_garrisonList->remove_all_lines();
    m_sourcePlayerDropDown->ClearChoice();
    m_targetPlayerDropDown->ClearChoice();
    m_unitsPlayerDropDown->AddLine(0x2776, 0); // "Gaia"
    m_playersTabPlayerDropDown->AddLine(0x2776, 0);
    for (unsigned int i = 1; i <= count; i++) {
        int name = 0x2864 + i; // "Player 1" on
        m_unitsPlayerDropDown->AddLine(name, i);
        m_optionsPlayerDropDown->AddLine(name, i);
        m_diplomacyPlayerDropDown->AddLine(name, i);
        m_playersTabPlayerDropDown->AddLine(name, i);
        m_sourcePlayerDropDown->AddLine(name, i);
        m_targetPlayerDropDown->AddLine(name, i);
    }
    if (static_cast<unsigned int>(m_currentPlayer) >= count)
        setPlayersTabPlayer(count, 0, 0);
    m_optionsPlayerDropDown->SetChoice(m_currentPlayer - 1);
    m_testingDifficultyDropDown->SetChoiceByValue(g_game->getGameOptions().pointer->getDifficulty().pointer->m_id);
    m_diplomacyPlayerDropDown->SetChoice(m_currentPlayer - 1);
    m_playersTabPlayerDropDown->SetChoice(m_currentPlayer);
    m_unitsPlayerDropDown->SetChoice(m_currentPlayer);
    m_sourcePlayerDropDown->SetChoice(m_currentPlayer - 1);
    m_targetPlayerDropDown->SetChoice(m_currentPlayer - 1);
}

// 0x66f450
int TRIBE_Screen_Sed::fill_starting_ages(int unused)
{
    m_startingAgeDropDown->ClearChoice();
    m_startingAgeDropDown->AddLine(0x1069, 2); // "Dark Age"
    m_startingAgeDropDown->AddLine(0x106a, 3);
    m_startingAgeDropDown->AddLine(0x106b, 4);
    m_startingAgeDropDown->AddLine(0x106c, 5);
    m_startingAgeDropDown->AddLine(0x106d, 6); // "Post-Imperial Age"
    m_startingAgeDropDown->SetChoice(0);
    m_startingAgeDropDown->set_visible(0);
    return 1;
}


// 0x66f4e0
// The editor's panels, all hidden: the tabs and the menu's buttons on the
// screen, the rest on the panel at +0x350 (and the units' list and the
// triggers' panels on the screen), each with its help text; the radio
// groups, the lists of fixed choices, the tab orders. A panel that cannot
// be made ends it. The members' arrays are reached through their first
// member (the header keeps them one by one). Same 0.949: the calls and
// their arguments are the executable's in order; this build inlines the
// difficulty's getter and ref_ptr's assignment and destructor where the
// executable calls them (0x515990, 0x5d8170, 0x430cb0) and lays the frame
// out otherwise.
// FontSet's fill is std::array::fill in
// textpanel.h (the executable's count-down loop, which lifts the
// in-game dialogs' constructors); here the compiler expands
// FontSet(int) where the executable calls its out-of-line copy
// (0x472500): the inliner's choice, not the source.
void TRIBE_Screen_Sed::createPanels()
{
    if (!make_button(this, &m_mapTabButton, 0x271a, 1))
        return; // "Map"
    // help: "Click to create a randomly generated or custom map."
    m_mapTabButton->set_help_info(PanelHelp(localizedText(0x7724), -1));
    if (!make_button(this, &m_terrainTabButton, 0x271b, 1))
        return; // "Terrain"
    // help: "Click to place resources, elevation, cliffs, forests, and wa"
    m_terrainTabButton->set_help_info(PanelHelp(localizedText(0x7725), -1));
    if (!make_button(this, &m_playersTabButton, 0x271c, 1))
        return; // "Players"
    // help: "Click to choose the starting age, starting stockpiles, civil"
    m_playersTabButton->set_help_info(PanelHelp(localizedText(0x7726), -1));
    if (!make_button(this, &m_unitsTabButton, 0x271d, 1))
        return; // "Units"
    // help: "Click to place buildings, villagers, military units, and shi"
    m_unitsTabButton->set_help_info(PanelHelp(localizedText(0x7727), -1));
    if (!make_button(this, &m_diplomacyTabButton, 0x2722, 1))
        return; // "Diplomacy"
    // help: "Click to choose the diplomatic stance of players (ally, neut"
    m_diplomacyTabButton->set_help_info(PanelHelp(localizedText(0x772c), -1));
    if (!make_button(this, &m_globalVictoryTabButton, 0x2723, 1))
        return; // "Global Victory"
    // help: "Click to select one or more victory conditions that all play"
    m_globalVictoryTabButton->set_help_info(PanelHelp(localizedText(0x772d), -1));
    if (!make_button(this, &m_optionsTabButton, 0x2721, 1))
        return; // "Options"
    // help: "Click to enable the full tech tree or to disable technology "
    m_optionsTabButton->set_help_info(PanelHelp(localizedText(0x772b), -1));
    if (!make_button(this, &m_messagesTabButton, 0x271f, 1))
        return; // "Messages"
    // help: "Click to write scenario instructions, hints, a victory messa"
    m_messagesTabButton->set_help_info(PanelHelp(localizedText(0x7729), -1));
    if (!make_button(this, &m_cinematicsTabButton, 0x2720, 1))
        return; // "Cinematics"
    // help: "Click to choose the cinematics that play at the beginning an"
    m_cinematicsTabButton->set_help_info(PanelHelp(localizedText(0x772a), -1));
    if (!make_button(this, &m_triggersTabButton, 0x2725, 1))
        return; // "Triggers"
    // help: "Click to set up triggers for the scenario."
    m_triggersTabButton->set_help_info(PanelHelp(localizedText(0x772e), -1));
    ButtonPanel **tabs = &m_mapTabButton;
    for (int i = 0; i < 10; i++) {
        tabs[i]->set_radio_info(tabs, 10);
        tabs[i]->set_visible(1);
    }
    if (!make_button(this, &m_menuButton, 0x2724, 0))
        return; // "Menu"
    // help: "Click to display the menu."
    m_menuButton->set_help_info(PanelHelp(localizedText(0x77b0), -1));
    m_menuButton->set_visible(1);
    if (!make_button(this, &m_helpButton, 0xfa9, 0))
        return; // "?"
    m_helpButton->set_visible(0);
    if (!make_text(m_tabAreaPanel, &m_mapTitle, 0x29a6))
        return; // "Map"
    m_blankMapButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to display the default terrain with no resources (wood"
    m_blankMapButton->set_help_info(PanelHelp(localizedText(0x7733), -1));
    m_randomMapButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to display a random distribution of land, water, and r"
    m_randomMapButton->set_help_info(PanelHelp(localizedText(0x7734), -1));
    m_seedMapButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to display a random distribution of land, water, and r"
    m_seedMapButton->set_help_info(PanelHelp(localizedText(0x7735), -1));
    if (!make_text(m_tabAreaPanel, &m_blankMapLabel, 0x299c))
        return; // "Blank Map"
    if (!make_text(m_tabAreaPanel, &m_randomMapLabel, 0x299d))
        return; // "Random Map"
    if (!make_text(m_tabAreaPanel, &m_seedMapLabel, 0x299e))
        return; // "Seed Map"
    if (!make_text(m_tabAreaPanel, &m_defaultTerrainLabel, 0x299f))
        return; // "Default Terrain"
    if (!make_drop_down(m_tabAreaPanel, &m_defaultTerrainDropDown))
        return;
    // help: "Select the default terrain."
    m_defaultTerrainDropDown->set_help_info(PanelHelp(localizedText(0x773a), -1));
    m_defaultTerrainDropDown->SetColumn(0, 0x18);
    m_generatingMapText = create_text(m_mainView, 0x29a5, 0, 0, m_rect.width, m_rect.height - 200, FontSetOf(1), true, true,
                            false, -1, false); // "~ Generating Map ~"
    m_generatingMapText->set_visible(0);
    if (!make_text(m_tabAreaPanel, &m_mapSizeLabel, 0x29a0))
        return; // "Map Size"
    if (!make_drop_down(m_tabAreaPanel, &m_mapSizeDropDown))
        return;
    // help: "Select the map size. The larger the map, the longer the game"
    m_mapSizeDropDown->set_help_info(PanelHelp(localizedText(0x7736), -1));
    if (!make_text(m_tabAreaPanel, &m_randomMapLocationLabel, 0x29a1))
        return; // "Random Map location"
    make_drop_down(m_tabAreaPanel, &m_randomMapLocationDropDown);
    m_randomMapLocationDropDown->SetColumn(0, 0x18);
    // help: "Select the distribution of land and water on the map."
    m_randomMapLocationDropDown->set_help_info(PanelHelp(localizedText(0x7737), -1));
    if (!make_text(m_tabAreaPanel, &m_seedLabel, 0x29a2))
        return; // "Seed"
    if (!make_input(m_tabAreaPanel, &m_seedEdit, "0", 5, 3, 0, 0))
        return;
    // help: "Type the number of the seed map to use. For example, if you "
    m_seedEdit->set_help_info(PanelHelp(localizedText(0x7738), -1));
    if (!make_text(m_tabAreaPanel, &m_usedSeedLabel, 0x29a3))
        return; // "Seed"
    if (!make_text(m_tabAreaPanel, &m_usedSeedText, "0"))
        return;
    if (!make_button(m_tabAreaPanel, &m_generateMapButton, 0x29a4, 0))
        return; // "Generate Map"
    // help: "Click to create the map."
    m_generateMapButton->set_help_info(PanelHelp(localizedText(0x7739), -1));
    for (int i = 0; i < 3; i++)
        (&m_blankMapButton)[i]->set_radio_info(&m_blankMapButton, 3);
    if (!make_text(m_tabAreaPanel, &m_aiMapTypeLabel, 0x29a7))
        return; // "AI Map Type"
    make_drop_down(m_tabAreaPanel, &m_aiMapTypeDropDown);
    // help: "Select the map type for the AI."
    m_aiMapTypeDropDown->set_help_info(PanelHelp(localizedText(0x773b), -1));
    m_aiMapTypeDropDown->SetColumn(0, 0x18);
    if (!make_text(m_tabAreaPanel, &m_brushSizeTitle, 0x29af))
        return; // "Brush Size"
    if (!make_text(m_tabAreaPanel, &m_terrainListTitle, 0x29bc))
        return; // "Terrain"
    m_tinyBrushButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to select the brush size."
    m_tinyBrushButton->set_help_info(PanelHelp(localizedText(0x773d), -1));
    m_smallBrushButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to select the brush size."
    m_smallBrushButton->set_help_info(PanelHelp(localizedText(0x773e), -1));
    m_mediumBrushButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to select the brush size."
    m_mediumBrushButton->set_help_info(PanelHelp(localizedText(0x773f), -1));
    m_largeBrushButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to select the brush size."
    m_largeBrushButton->set_help_info(PanelHelp(localizedText(0x7740), -1));
    m_hugeBrushButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to select the brush size."
    m_hugeBrushButton->set_help_info(PanelHelp(localizedText(0x7741), -1));
    if (!make_text(m_tabAreaPanel, &m_tinyBrushLabel, 0x29b0))
        return; // "Tiny"
    if (!make_text(m_tabAreaPanel, &m_smallBrushLabel, 0x29b1))
        return; // "Small"
    if (!make_text(m_tabAreaPanel, &m_mediumBrushLabel, 0x29b2))
        return; // "Medium"
    if (!make_text(m_tabAreaPanel, &m_largeBrushLabel, 0x29b3))
        return; // "Large"
    if (!make_text(m_tabAreaPanel, &m_hugeBrushLabel, 0x29b4))
        return; // "Huge"
    if (!make_text(m_tabAreaPanel, &m_brushTypeTitle, 0x29b9))
        return; // "Brush Type"
    m_paintTerrainButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to paint background terrain, such as grass, forest, an"
    m_paintTerrainButton->set_help_info(PanelHelp(localizedText(0x7742), -1));
    m_elevationButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to paint hills."
    m_elevationButton->set_help_info(PanelHelp(localizedText(0x7743), -1));
    m_cliffsButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to paint cliffs. To paint cliffs, drag the mouse. To d"
    m_cliffsButton->set_help_info(PanelHelp(localizedText(0x7744), -1));
    m_mapCopyButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to make a copy of sections of the map."
    m_mapCopyButton->set_help_info(PanelHelp(localizedText(0x7747), -1));
    m_eraseButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to erase units and buildings from the map."
    m_eraseButton->set_help_info(PanelHelp(localizedText(0x7748), -1));
    if (!make_text(m_tabAreaPanel, &m_paintTerrainLabel, 0x271a))
        return; // "Map"
    if (!make_text(m_tabAreaPanel, &m_elevationLabel, 0x2987))
        return; // "Elevation"
    if (!make_text(m_tabAreaPanel, &m_cliffsLabel, 0x29ba))
        return; // "Cliffs"
    if (!make_text(m_tabAreaPanel, &m_mapCopyLabel, 0x29bd))
        return; // "Map Copy"
    if (!make_text(m_tabAreaPanel, &m_eraseLabel, 0x29be))
        return; // "Erase"
    make_list(m_tabAreaPanel, &m_terrainList, &m_terrainScrollBar);
    // help: "Select the terrain to paint or erase."
    m_terrainList->set_help_info(PanelHelp(localizedText(0x7745), -1));
    m_terrainList->set_column(0, 0x18, "");
    if (!make_button(m_tabAreaPanel, &m_copyAreaButton, 0x29bb, 0))
        return; // "Clean Up"
    // help: "Click to toggle map copy mode on and off."
    m_copyAreaButton->set_help_info(PanelHelp(localizedText(0x77dd), -1));
    if (!make_button(m_tabAreaPanel, &m_rotateLeftButton, 0x29c4, 0))
        return; // "Rotate Left"
    // help: "Click to rotate left."
    m_rotateLeftButton->set_help_info(PanelHelp(localizedText(0x77df), -1));
    if (!make_button(m_tabAreaPanel, &m_rotateRightButton, 0x29c5, 0))
        return; // "Rotate Right"
    // help: "Click to rotate right."
    m_rotateRightButton->set_help_info(PanelHelp(localizedText(0x77de), -1));
    if (!make_button(m_tabAreaPanel, &m_flipLeftRightButton, 0x29c6, 0))
        return; // "Flip Left/Right"
    // help: "Click to flip left/right."
    m_flipLeftRightButton->set_help_info(PanelHelp(localizedText(0x77e0), -1));
    if (!make_button(m_tabAreaPanel, &m_flipUpDownButton, 0x29c7, 0))
        return; // "Flip Up/Down"
    // help: "Click to flip up/down."
    m_flipUpDownButton->set_help_info(PanelHelp(localizedText(0x77e1), -1));
    if (!make_text(m_tabAreaPanel, &m_copyModeTitle, 0x29c8))
        return; // "Paint Mode"
    if (!make_button(m_tabAreaPanel, &m_changePlayerButton, 0x29cc, 0))
        return; // "No Change Player"
    // help: "Click to change the player ownership of the copied map selec"
    m_changePlayerButton->set_help_info(PanelHelp(localizedText(0x77e2), -1));
    m_changePlayerButton->m_type = ButtonPanel::MULTI_STATE;
    m_changePlayerButton->set_face_count(2);
    m_changePlayerButton->set_text(0, 0x29cc); // "No Change Player"
    m_changePlayerButton->set_text(1, 0x29ca); // "Yes Change Player"
    m_changePlayerButton->set_state(0);
    if (!make_text(m_tabAreaPanel, &m_changeToPlayerLabel, 0x29cb))
        return; // "Player to Change to"
    if (!make_drop_down(m_tabAreaPanel, &m_changeToPlayerDropDown))
        return;
    // help: "Select the player ID to change ownership to."
    m_changeToPlayerDropDown->set_help_info(PanelHelp(localizedText(0x77e3), -1));
    for (int i = 0; i < 5; i++)
        (&m_tinyBrushButton)[i]->set_radio_info(&m_tinyBrushButton, 5);
    for (int i = 0; i < 5; i++)
        (&m_paintTerrainButton)[i]->set_radio_info(&m_paintTerrainButton, 5);
    m_placeButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click here, select an item from the list box, then click a l"
    m_placeButton->set_help_info(PanelHelp(localizedText(0x775c), -1));
    m_deleteUnitButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click here, then click an item on the map to delete it."
    m_deleteUnitButton->set_help_info(PanelHelp(localizedText(0x775b), -1));
    m_moveButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click here, then drag an item on the map to move it."
    m_moveButton->set_help_info(PanelHelp(localizedText(0x775d), -1));
    m_rotateButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click here, then click an item on the map to rotate it."
    m_rotateButton->set_help_info(PanelHelp(localizedText(0x775e), -1));
    m_selectButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click here, to be able to select items on the map"
    m_selectButton->set_help_info(PanelHelp(localizedText(0x775a), -1));
    if (!make_text(m_tabAreaPanel, &m_placeLabel, 0x2777))
        return; // "Place"
    if (!make_text(m_tabAreaPanel, &m_deleteUnitLabel, 0x2778))
        return; // "Delete"
    if (!make_text(m_tabAreaPanel, &m_moveLabel, 0x2779))
        return; // "Move"
    if (!make_text(m_tabAreaPanel, &m_rotateLabel, 0x277a))
        return; // "Rotate"
    if (!make_text(m_tabAreaPanel, &m_selectLabel, 0x277c))
        return; // "Select"
    for (int i = 0; i < 5; i++)
        (&m_placeButton)[i]->set_radio_info(&m_placeButton, 5);
    m_placeButton->set_radio_button();
    make_list(this, &m_unitList, &m_unitScrollBar);
    // help: "Select the unit to place on the map."
    m_unitList->set_help_info(PanelHelp(localizedText(0x775f), -1));
    m_unitList->set_column(0, 0x18, "");
    m_unitList->move_to_top();
    make_list(m_tabAreaPanel, &m_garrisonList, &m_garrisonScrollBar);
    // help: "Select the unit to place on the map."
    m_garrisonList->set_help_info(PanelHelp(localizedText(0x775f), -1));
    m_garrisonList->move_to_bottom();
    if (!make_text(m_tabAreaPanel, &m_garrisonTitle, 0x277d))
        return; // "Garrison"
    if (!make_button(m_tabAreaPanel, &m_garrisonDeleteButton, -2, 1))
        return;
    if (!make_text(m_tabAreaPanel, &m_garrisonDeleteLabel, 0x277e))
        return; // "Garrison Delete"
    for (int i = 0; i < 9; i++) {
        if (!make_button(m_tabAreaPanel, &(&unk_0x524)[i], -2, 1))
            return;
    }
    if (!make_drop_down(m_tabAreaPanel, &m_unitsPlayerDropDown))
        return;
    // help: "Select the player to place units for."
    m_unitsPlayerDropDown->set_help_info(PanelHelp(localizedText(0x7760), -1));
    const ui::Font *font = g_fontManager->GetFont(10);
    m_unitsCategoryButton = make_picture_button(this, 1);
    // help: "Click to display units in the list."
    m_unitsCategoryButton->set_help_info(PanelHelp(localizedText(0x7761), -1));
    m_unitsCategoryButton->set_text(0, 0x277f); // "Units"
    m_unitsCategoryButton->SetFont(font);
    m_buildingsCategoryButton = make_picture_button(this, 1);
    // help: "Click to display buildings in the list. Walls and towers tha"
    m_buildingsCategoryButton->set_help_info(PanelHelp(localizedText(0x7762), -1));
    m_buildingsCategoryButton->set_text(0, 0x2780); // "Building"
    m_buildingsCategoryButton->SetFont(font);
    m_heroesCategoryButton = make_picture_button(this, 1);
    // help: "Click to display heroes in the list."
    m_heroesCategoryButton->set_help_info(PanelHelp(localizedText(0x7763), -1));
    m_heroesCategoryButton->set_text(0, 0x2782); // "Heroes"
    m_heroesCategoryButton->SetFont(font);
    m_otherCategoryButton = make_picture_button(this, 1);
    // help: "Click to display miscellaneous items in the list, such as fl"
    m_otherCategoryButton->set_help_info(PanelHelp(localizedText(0x7764), -1));
    m_otherCategoryButton->set_text(0, 0x2781); // "Other"
    m_otherCategoryButton->SetFont(font);
    m_unitsCategoryButton->set_radio_info(&m_unitsCategoryButton, 4);
    m_buildingsCategoryButton->set_radio_info(&m_unitsCategoryButton, 4);
    m_heroesCategoryButton->set_radio_info(&m_unitsCategoryButton, 4);
    m_otherCategoryButton->set_radio_info(&m_unitsCategoryButton, 4);
    m_unitsCategoryButton->set_radio_button();
    m_unitCategory = 1;
    m_unitButtonShape = TShape::Load("btnunit.shp", 0xc62a, StoragePoint(0x12));
    for (int i = 1; i <= 5; i++) {
        char name[100];
        formatMessage(name, "ico_bld%d.shp", i);
        m_buildingIconShapes[i] = TShape::Load(name, 0xc612, StoragePoint(0x12));
    }
    m_buildingIconShapes[0] = m_buildingIconShapes[1];
    font = g_fontManager->GetFont(10);
    m_selectedObjectPanel =
        new TRIBE_Scenario_Editor_Panel_Object(m_renderArea, m_tabAreaPanel, font, m_unitButtonShape.pointer, m_buildingIconShapes, NULL);
    m_selectedObjectPanel->set_visible(0);
    m_selectedObjectPanel->move_to_bottom();
    m_unitsPlayerDropDown->move_to_top();
    if (!make_text(m_tabAreaPanel, &m_playerCountLabel, 0x2864))
        return; // "Number of Players"
    if (!make_text(m_tabAreaPanel, &m_startingAgeLabel, 0x2815))
        return; // "Starting Age"
    m_startingAgeLabel->move_to_top();
    if (!make_drop_down(m_tabAreaPanel, &m_startingAgeDropDown))
        return;
    // help: "Select the starting age for the player's civilization.  Diff"
    m_startingAgeDropDown->set_help_info(PanelHelp(localizedText(0x7756), -1));
    fill_starting_ages(0);
    m_startingAgeDropDown->move_to_top();
    if (!make_drop_down(m_tabAreaPanel, &m_playersTabPlayerDropDown))
        return;
    // help: "Select the player to customize."
    m_playersTabPlayerDropDown->set_help_info(PanelHelp(localizedText(0x774a), -1));
    if (!make_drop_down(m_tabAreaPanel, &m_playerCountDropDown))
        return;
    // help: "Select the number of players."
    m_playerCountDropDown->set_help_info(PanelHelp(localizedText(0x774b), -1));
    if (!make_text(m_tabAreaPanel, &m_foodLabel, 0x280b))
        return; // "Food"
    if (!make_text(m_tabAreaPanel, &m_woodLabel, 0x280c))
        return; // "Wood"
    if (!make_text(m_tabAreaPanel, &m_stoneLabel, 0x280d))
        return; // "Stone"
    if (!make_text(m_tabAreaPanel, &m_goldLabel, 0x280e))
        return; // "Gold"
    if (!make_text(m_tabAreaPanel, &m_popLimitLabel, 0x2819))
        return; // "Pop Limit"
    for (int i = 0; i < 5; i++) {
        if (!make_input(m_tabAreaPanel, &(&m_foodEdit)[i], "0", 5, 3, 0, 0))
            return;
    }
    // help: "Type the amount of food the player has at the beginning of t"
    m_foodEdit->set_help_info(PanelHelp(localizedText(0x774c), 1));
    // help: "Type the amount of wood the player has at the beginning of t"
    m_woodEdit->set_help_info(PanelHelp(localizedText(0x774d), 1));
    // help: "Type the amount of stone the player has at the beginning of "
    m_stoneEdit->set_help_info(PanelHelp(localizedText(0x774f), 1));
    // help: "Type the amount of gold the player has at the beginning of t"
    m_goldEdit->set_help_info(PanelHelp(localizedText(0x774e), 1));
    // help: "Set the population limit for this player."
    m_popLimitEdit->set_help_info(PanelHelp(localizedText(0x7757), 1));
    if (!make_text(m_tabAreaPanel, &m_tribeNameLabel, 0x280a))
        return; // "Tribe Name"
    if (!make_input(m_tabAreaPanel, &m_tribeNameEdit, "", 0x1c, 0, 1, 1))
        return;
    // help: "Type a civilization name if you want to replace the civiliza"
    m_tribeNameEdit->set_help_info(PanelHelp(localizedText(0x7750), 1));

    make_text(m_tabAreaPanel, &m_playerNameIdLabel, s_playerNameFieldText.GetText());
    make_input(m_tabAreaPanel, &m_playerNameIdEdit, "", 0xa, 3, 0, 0);
    // help: "Type a string table number for the player name."
    m_playerNameIdEdit->set_help_info(PanelHelp(localizedText(0x77e6), -1));
    if (!make_text(m_tabAreaPanel, &m_playerTypeLabel, 0x2810))
        return; // "Player Type"
    if (!make_text(m_tabAreaPanel, &m_civilizationLabel, 0x2811))
        return; // "Civilization"
    for (int i = 0; i < 2; i++) {
        if (!make_drop_down(m_tabAreaPanel, &(&m_playerTypeDropDown)[i]))
            return;
    }
    // help: "Select whether the position is played by the computer, a hum"
    m_playerTypeDropDown->set_help_info(PanelHelp(localizedText(0x7751), -1));
    // help: "Select the player's civilization. Each civilization has spec"
    m_civilizationDropDown->set_help_info(PanelHelp(localizedText(0x7752), -1));
    m_civilizationDropDown->SetColumn(0, 0x18);
    if (!make_drop_down(m_tabAreaPanel, &m_personalityDropDown))
        return;
    // help: "Select the personality of the computer player. Typically, yo"
    m_personalityDropDown->set_help_info(PanelHelp(localizedText(0x7755), -1));
    if (!make_drop_down(m_tabAreaPanel, &m_colorDropDown))
        return;
    // help: "Select the player color."
    m_colorDropDown->set_help_info(PanelHelp(localizedText(0x77e5), -1));
    if (!make_text(m_tabAreaPanel, &m_personalityLabel, 0x2812))
        return; // "Personality"
    if (!make_text(m_tabAreaPanel, &m_colorLabel, 0x2818))
        return; // "Color"
    if (!make_text(m_tabAreaPanel, &m_basePriorityLabel, 0x281a))
        return; // "Base Priority"
    if (!make_input(m_tabAreaPanel, &m_basePriorityEdit, "0", 1, 3, 1, 1))
        return;
    // help: "Set the priority this base has in Group By Team battles. Hig"
    m_basePriorityEdit->set_help_info(PanelHelp(localizedText(0x7758), -1));
    Panel *playerFields[8] = {m_foodEdit, m_woodEdit, m_stoneEdit, m_goldEdit,
                              m_popLimitEdit, m_basePriorityEdit, m_tribeNameEdit, m_playerNameIdEdit};
    set_tab_order(playerFields, 8);
    if (!make_check_box(m_tabAreaPanel, &m_conquestCheckBox))
        return;
    // help: "Select to set Conquest as one of the victory conditions. The"
    m_conquestCheckBox->set_help_info(PanelHelp(localizedText(0x7768), -1));
    if (!make_check_box(m_tabAreaPanel, &m_explorationCheckBox))
        return;
    // help: "Select to set Exploration as one of the victory conditions. "
    m_explorationCheckBox->set_help_info(PanelHelp(localizedText(0x776a), -1));
    if (!make_check_box(m_tabAreaPanel, &m_relicsCheckBox))
        return;
    // help: "Select to set Relics as one of the victory conditions. The f"
    m_relicsCheckBox->set_help_info(PanelHelp(localizedText(0x776c), -1));
    m_anyOneButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to allow players to achieve any one of the custom vict"
    m_anyOneButton->set_help_info(PanelHelp(localizedText(0x7765), -1));
    m_allButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to require players to achieve all of the custom victor"
    m_allButton->set_help_info(PanelHelp(localizedText(0x7767), -1));
    for (int i = 0; i < 2; i++)
        (&m_anyOneButton)[i]->set_radio_info(&m_anyOneButton, 2);
    m_anyOneButton->set_radio_button();
    if (!make_text(m_tabAreaPanel, &m_anyOneLabel, 0x288a))
        return; // "Any One"
    if (!make_text(m_tabAreaPanel, &m_allLabel, 0x288b))
        return; // "All"
    if (!make_text(m_tabAreaPanel, &m_victoryQuantityLabel, 0x288c))
        return; // "Quantity"
    if (!make_text(m_tabAreaPanel, &m_whichConditionsLabel, 0x288d))
        return; // "Which Conditions"
    if (!make_text(m_tabAreaPanel, &m_victoryConditionTitle, 0x10e0))
        return; // "Victory Condition"
    if (!make_text(m_tabAreaPanel, &m_conquestConditionLabel, 0x10e1))
        return; // "Conquest"
    if (!make_text(m_tabAreaPanel, &m_explorationConditionLabel, 0x10e2))
        return; // "Exploration"
    if (!make_text(m_tabAreaPanel, &unk_0x5b0, 0x10e7))
        return; // "Standard"
    if (!make_text(m_tabAreaPanel, &m_relicsConditionLabel, 0x10e4))
        return; // "Relics"
    if (!make_input(m_tabAreaPanel, &m_explorationEdit, " ", 3, 3, 0, 0))
        return;
    // help: "Type the percentage of the map that must be explored for an "
    m_explorationEdit->set_help_info(PanelHelp(localizedText(0x776f), -1));
    if (!make_input(m_tabAreaPanel, &m_relicsEdit, " ", 2, 3, 0, 0))
        return;
    Panel *explorationFields[2] = {m_explorationEdit, m_relicsEdit};
    set_tab_order(explorationFields, 2);
    make_text(m_tabAreaPanel, &m_standardVictoryLabel, 0x10ec); // "Standard"
    make_text(m_tabAreaPanel, &m_conquestVictoryLabel, 0x10e1); // "Conquest"
    make_text(m_tabAreaPanel, &m_scoreVictoryLabel, 0x10ea); // "Score"
    make_text(m_tabAreaPanel, &m_timeLimitVictoryLabel, 0x10e9); // "Time Limit"
    make_text(m_tabAreaPanel, &m_customVictoryLabel, 0x10eb); // "Custom"
    make_text(m_tabAreaPanel, &m_suddenDeathLabel, ::GetString("SUDDEN_DEATH_MODE"));
    m_standardVictoryButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to set the victory condition to Standard. The first pl"
    m_standardVictoryButton->set_help_info(PanelHelp(localizedText(0x77ba), -1));
    m_conquestVictoryButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to set the victory condition to Conquest. The first ci"
    m_conquestVictoryButton->set_help_info(PanelHelp(localizedText(0x77bb), -1));
    m_scoreVictoryButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to set the victory condition to Score. The first playe"
    m_scoreVictoryButton->set_help_info(PanelHelp(localizedText(0x77bc), -1));
    m_timeLimitVictoryButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to set the victory condition to Time Limit. The player"
    m_timeLimitVictoryButton->set_help_info(PanelHelp(localizedText(0x77bd), -1));
    m_customVictoryButton = make_picture_button(m_tabAreaPanel, 0);
    // help: "Click to set one or more custom victory conditions."
    m_customVictoryButton->set_help_info(PanelHelp(localizedText(0x77be), -1));
    m_suddenDeathButton = make_picture_button(m_tabAreaPanel, 0);
    m_suddenDeathButton->set_help_info(PanelHelp(::GetString("SUDDEN_DEATH_MODE_ROLLOVER"), -1));
    for (int i = 0; i < 5; i++)
        (&m_standardVictoryButton)[i]->set_radio_info(&m_standardVictoryButton, 5);
    m_conquestVictoryButton->set_radio_button();
    if (!make_text(m_tabAreaPanel, &m_scoreLabel, 0x10ea))
        return; // "Score"
    if (!make_drop_down(m_tabAreaPanel, &m_scoreDropDown))
        return;
    // help: "Select the score required to win the game."
    m_scoreDropDown->set_help_info(PanelHelp(localizedText(0x77bf), -1));
    m_scoreDropDown->ClearChoice();
    m_scoreDropDown->AddLine("14000", 0x36b0);
    m_scoreDropDown->AddLine("13000", 0x32c8);
    m_scoreDropDown->AddLine("12000", 0x2ee0);
    m_scoreDropDown->AddLine("11000", 0x2af8);
    m_scoreDropDown->AddLine("10000", 0x2710);
    m_scoreDropDown->AddLine("9000", 0x2328);
    m_scoreDropDown->AddLine("8000", 0x1f40);
    m_scoreDropDown->AddLine("7000", 0x1b58);
    m_scoreDropDown->AddLine("6000", 0x1770);
    m_scoreDropDown->AddLine("5000", 0x1388);
    m_scoreDropDown->AddLine("4000", 0xfa0);
    if (!make_text(m_tabAreaPanel, &m_timeLimitLabel, 0x10e9))
        return; // "Time Limit"
    if (!make_drop_down(m_tabAreaPanel, &m_timeLimitDropDown))
        return;
    // help: "Select the time limit for the game."
    m_timeLimitDropDown->set_help_info(PanelHelp(localizedText(0x77c0), -1));
    m_timeLimitDropDown->ClearChoice();
    m_timeLimitDropDown->AddLine(0x2634, 0x3a98); // "1,500 years (2:00 hr)"
    m_timeLimitDropDown->AddLine(0x2635, 0x32c8); // "1,300 years (1:45 hr)"
    m_timeLimitDropDown->AddLine(0x2636, 0x2af8); // "1,100 years (1:30 hr)"
    m_timeLimitDropDown->AddLine(0x2637, 0x2328); // "900 years (1:15 hr)"
    m_timeLimitDropDown->AddLine(0x2638, 0x1b58); // "700 years (60 min)"
    m_timeLimitDropDown->AddLine(0x2639, 0x1388); // "500 years (40 min)"
    m_timeLimitDropDown->AddLine(0x263a, 0xbb8); // "300 years (25 min)"
    for (int i = 0; i < 6; i++)
        (&m_instructionsButton)[i] = make_picture_button(m_tabAreaPanel, 0);
    m_messageIndex = 0;
    // help: "Click to type the scenario instructions."
    m_instructionsButton->set_help_info(PanelHelp(localizedText(0x7780), -1));
    // help: "Click to type the hints text for this scenario (optional)."
    m_hintsButton->set_help_info(PanelHelp(localizedText(0x7781), -1));
    // help: "Click to type the victory message that appears for the winne"
    m_victoryMessageButton->set_help_info(PanelHelp(localizedText(0x7782), -1));
    // help: "Click to type the loss message that appears for the loser(s)"
    m_lossMessageButton->set_help_info(PanelHelp(localizedText(0x7783), -1));
    // help: "Click to type historical background information for this sce"
    m_historyButton->set_help_info(PanelHelp(localizedText(0x7784), -1));
    // help: "Click to type Scout background information for this scenario"
    m_scoutButton->set_help_info(PanelHelp(localizedText(0x7785), -1));
    if (!make_text(m_tabAreaPanel, &m_messageStringIdLabel, 0x2a3a))
        return; // "String Table"
    if (!make_input(m_tabAreaPanel, &m_messageStringIdEdit, "", 6, 3, 0, 0))
        return;
    // help: "Type a string table number for this text."
    m_messageStringIdEdit->set_help_info(PanelHelp(localizedText(0x7786), -1));
    if (!make_input(m_tabAreaPanel, &m_messageEdit, "", 0xfff, 7, 1, 1))
        return;

    m_messageEdit->set_help_info(PanelHelp(String(""), -1));
    if (!make_text(m_tabAreaPanel, &m_instructionsLabel, 0x2a36))
        return; // "Scenario Instructions"
    if (!make_text(m_tabAreaPanel, &m_hintsLabel, 0x2a37))
        return; // "Hints"
    if (!make_text(m_tabAreaPanel, &m_victoryMessageLabel, 0x2a38))
        return; // "Victory"
    if (!make_text(m_tabAreaPanel, &m_lossMessageLabel, 0x2a39))
        return; // "Loss"
    if (!make_text(m_tabAreaPanel, &m_historyLabel, 0x2a31))
        return; // "History"
    if (!make_text(m_tabAreaPanel, &m_scoutLabel, 0x2a3b))
        return; // "Scout"
    for (int i = 0; i < 6; i++)
        (&m_instructionsButton)[i]->set_radio_info(&m_instructionsButton, 6);
    Panel *messageFields[2] = {m_messageEdit, m_messageStringIdEdit};
    set_tab_order(messageFields, 2);
    if (!make_text(m_tabAreaPanel, &m_pregameCinematicLabel, 0x2af9))
        return; // "Pregame Cinematic"
    if (!make_text(m_tabAreaPanel, &m_victoryCinematicLabel, 0x2afa))
        return; // "Victory Cinematic"
    if (!make_text(m_tabAreaPanel, &m_lossCinematicLabel, 0x2afb))
        return; // "Loss Cinematic"
    if (!make_text(m_tabAreaPanel, &m_instructionMapLabel, 0x2afc))
        return; // "Scenario Instruction Map"
    for (int i = 0; i < 4; i++) {
        if (!make_drop_down(m_tabAreaPanel, &(&m_pregameCinematicDropDown)[i]))
            return;
    }
    // help: "Select the cinematic that plays before a scenario begins (op"
    m_pregameCinematicDropDown->set_help_info(PanelHelp(localizedText(0x7788), -1));
    // help: "Select the victory cinematic that plays for the winner(s) of"
    m_victoryCinematicDropDown->set_help_info(PanelHelp(localizedText(0x7789), -1));
    // help: "Select the loss cinematic that plays for the loser(s) of the"
    m_lossCinematicDropDown->set_help_info(PanelHelp(localizedText(0x778a), -1));
    // help: "Select the mission briefing map that appears before a campai"
    m_instructionMapDropDown->set_help_info(PanelHelp(localizedText(0x778b), -1));
    if (!make_text(m_tabAreaPanel, &m_fullTechTreeLabel, 0x2604))
        return; // "Full Tech Tree"
    if (!make_check_box(m_tabAreaPanel, &m_fullTechTreeCheckBox))
        return;
    // help: "Select to disable the special attributes of each civilizatio"
    m_fullTechTreeCheckBox->set_help_info(PanelHelp(localizedText(0x778d), -1));
    if (!make_text(m_tabAreaPanel, &m_disabledKindTitle, ""))
        return;
    if (!make_drop_down(m_tabAreaPanel, &m_optionsPlayerDropDown))
        return;
    // help: "Select the player to customize."
    m_optionsPlayerDropDown->set_help_info(PanelHelp(localizedText(0x778f), -1));
    for (int i = 0; i < 3; i++) {
        (&m_disableBuildingsButton)[i] = make_picture_button(m_tabAreaPanel, 0);
        if (!make_text(m_tabAreaPanel, &m_disableKindLabels[i], 0x32db + i)) // "Buildings", ...
            return;
    }
    for (int i = 0; i < 3; i++)
        (&m_disableBuildingsButton)[i]->set_radio_info(&m_disableBuildingsButton, 3);
    // help: "Select to display a list of buildings to disable."

    m_disableBuildingsButton->set_help_info(PanelHelp(localizedText(0x77f0), -1));
    // help: "Select to display a list of units to disable."

    m_disableUnitsButton->set_help_info(PanelHelp(localizedText(0x77f1), -1));
    // help: "Select to display a list of technologies to disable."
    m_disableTechsButton->set_help_info(PanelHelp(localizedText(0x77f2), -1));
    if (!make_text(m_tabAreaPanel, &m_testingDifficultyLabel, 0x32da))
        return; // "Testing Difficulty"
    if (!make_drop_down(m_tabAreaPanel, &m_testingDifficultyDropDown))
        return;
    // help: "Select the testing difficulty for the scenario."
    m_testingDifficultyDropDown->set_help_info(PanelHelp(localizedText(0x77ed), -1));
    m_testingDifficultyDropDown->AddLine(0x2bd4, 4); // "Easiest"
    m_testingDifficultyDropDown->AddLine(0x2bd3, 3); // "Standard"
    m_testingDifficultyDropDown->AddLine(0x2bd2, 2); // "Moderate"
    m_testingDifficultyDropDown->AddLine(0x2bd1, 1); // "Hard"
    m_testingDifficultyDropDown->AddLine(0x2bd0, 0); // "Hardest"
    m_savedDifficulty = g_game->getGameOptions().pointer->getDifficulty();
    g_game->m_testDifficulty = m_savedDifficulty.pointer->m_id;
    if (!make_text(m_tabAreaPanel, &m_disabledListLabel, 0x32de))
        return; // "Disabled List"
    if (!make_text(m_tabAreaPanel, &m_fullListLabel, 0x32df))
        return; // "Full List"
    make_list(m_tabAreaPanel, &m_disabledList, &m_disabledListScrollBar);
    // help: "list of what is disabled"
    m_disabledList->set_help_info(PanelHelp(localizedText(0x77e8), -1));
    make_list(m_tabAreaPanel, &m_fullList, &m_fullListScrollBar);
    // help: "Select the building you want to disable."
    m_fullList->set_help_info(PanelHelp(localizedText(0x77e7), -1));
    if (!make_button(m_tabAreaPanel, &m_disableAllButton, 0x32e0, 0))
        return; // "<<"
    // help: "Click to move all items in the list into the disabled list o"
    m_disableAllButton->set_help_info(PanelHelp(localizedText(0x77eb), -1));
    if (!make_button(m_tabAreaPanel, &m_enableAllButton, 0x32e1, 0))
        return; // ">>"
    // help: "Click to move all items out of the disabled list."
    m_enableAllButton->set_help_info(PanelHelp(localizedText(0x77ec), -1));
    if (!make_button(m_tabAreaPanel, &m_disableButton, 0x32e2, 0))
        return; // "<"
    // help: "Click to move the selected item into the disabled list on th"
    m_disableButton->set_help_info(PanelHelp(localizedText(0x77e9), -1));
    if (!make_button(m_tabAreaPanel, &m_enableButton, 0x32e3, 0))
        return; // ">"
    // help: "Click to move the selected item out of the disabled list."
    m_enableButton->set_help_info(PanelHelp(localizedText(0x77ea), -1));
    if (!make_button(m_tabAreaPanel, &m_setViewButton, 0x32e6, 0))
        return; // "Set View"
    // help: "Click to set the player's starting view."
    m_setViewButton->set_help_info(PanelHelp(localizedText(0x77ee), -1));
    if (!make_button(m_tabAreaPanel, &m_goToViewButton, 0x32e7, 0))
        return; // "Go to View"
    // help: "Click to go to the player's starting view."
    m_goToViewButton->set_help_info(PanelHelp(localizedText(0x77ef), -1));
    for (int i = 0; i < 8; i++) {
        char number[128];
        formatMessage(number, "%d", i + 1);
        if (!make_text(m_tabAreaPanel, &(&m_player1NumberText)[i], number))
            return;
    }
    if (!make_drop_down(m_tabAreaPanel, &m_diplomacyPlayerDropDown))
        return;
    // help: "Select the player to customize."
    m_diplomacyPlayerDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x77a1), -1));
    for (int i = 0; i < 8; i++) {
        ButtonPanel **stances = &(&m_player1AllyButton)[i * 3];
        stances[0] = make_picture_button(m_tabAreaPanel, 0);
        stances[0]->set_help_info(PanelHelp(StyledPanel::GetString(0x77a3), -1));
        stances[1] = make_picture_button(m_tabAreaPanel, 0);
        stances[1]->set_help_info(PanelHelp(StyledPanel::GetString(0x77a4), -1));
        stances[2] = make_picture_button(m_tabAreaPanel, 0);
        stances[2]->set_help_info(PanelHelp(StyledPanel::GetString(0x77a5), -1));
        stances[0]->set_radio_info(stances, 3);
        stances[1]->set_radio_info(stances, 3);
        stances[2]->set_radio_info(stances, 3);
        stances[1]->set_radio_button();
        if (!make_check_box(m_tabAreaPanel, &(&m_player1AlliedVictoryCheckBox)[i]))
            return;
        (&m_player1AlliedVictoryCheckBox)[i]->set_help_info(PanelHelp(StyledPanel::GetString(0x77a2), -1));
    }
    if (!make_text(m_tabAreaPanel, &m_allyLabel, 0x29cd))
        return; // "Ally"
    if (!make_text(m_tabAreaPanel, &m_neutralLabel, 0x29ce))
        return; // "Neutral"
    if (!make_text(m_tabAreaPanel, &m_enemyLabel, 0x29cf))
        return; // "Enemy"
    if (!make_text(m_tabAreaPanel, &m_alliedVictoryLabel, 0x29d0))
        return; // "Allied Victory"
    if (!make_check_box(m_tabAreaPanel, &m_lockTeamsCheckBox))
        return;
    if (!make_text(m_tabAreaPanel, &m_lockTeamsLabel, 0x34d3))
        return; // "Lock Teams"
    // help: "Click to Lock Teams. In Multiplayer maps this will force the"
    m_lockTeamsCheckBox->set_help_info(PanelHelp(StyledPanel::GetString(0x77a6), -1));
    if (!make_check_box(m_tabAreaPanel, &m_playersChooseTeamsCheckBox))
        return;
    if (!make_text(m_tabAreaPanel, &m_playersChooseTeamsLabel, 0x3343))
        return; // "Players Choose Teams"
    // help: "Click to allow players to choose their team when playing thi"
    m_playersChooseTeamsCheckBox->set_help_info(PanelHelp(StyledPanel::GetString(0x77a7), -1));
    if (!make_check_box(m_tabAreaPanel, &m_randomStartPointsCheckBox))
        return;
    if (!make_text(m_tabAreaPanel, &m_randomStartPointsLabel, 0x3344))
        return; // "Random Start Points"
    // help: "Click to Enable Random Start Points for all players. If this"
    m_randomStartPointsCheckBox->set_help_info(PanelHelp(StyledPanel::GetString(0x77a8), -1));
    if (!make_drop_down(m_tabAreaPanel, &m_maxTeamsDropDown))
        return;
    if (!make_text(m_tabAreaPanel, &m_maxTeamsLabel, 0x3345))
        return; // "Max Number of Teams"
    // help: "If Players_Choose_Teams is set, this is the maximum number o"
    m_maxTeamsDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x77a9), -1));
    if (!make_text(this, &m_triggersTitle, 0x29db))
        return; // "Scenario Triggers"
    m_triggersTitle->set_alignment(0, 0, 0);
    make_list(this, &m_triggerList, &m_triggerScrollBar);
    // help: "Select a scenario trigger."
    m_triggerList->set_help_info(PanelHelp(StyledPanel::GetString(0x77f6), -1));
    m_triggerList->move_to_top();
    if (!make_button(this, &m_triggerInfoButton, 0x29d5, 0))
        return; // "Info"
    // help: "Click to display basic trigger information."
    m_triggerInfoButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77f7), -1));
    if (!make_button(this, &m_newTriggerButton, 0x29d6, 0))
        return; // "New"
    // help: "Click to add a new trigger."
    m_newTriggerButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77f8), -1));
    if (!make_button(this, &m_deleteTriggerButton, 0x29d7, 0))
        return; // "Delete"
    // help: "Click to delete the selected trigger."
    m_deleteTriggerButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77f9), -1));
    if (!make_button(this, &m_triggerUpButton, "^", 0, 0, 0))
        return;
    // help: "Click to move the selected trigger up in the list."
    m_triggerUpButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77fa), -1));
    if (!make_button(this, &m_triggerDownButton, "v", 0, 0, 0))
        return;
    // help: "Click to move the selected trigger down in the list."
    m_triggerDownButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77fb), -1));
    if (!make_text(this, &m_conditionsEffectsTitle, 0x29dc))
        return; // "Conditions && Effects"
    m_conditionsEffectsTitle->set_alignment(0, 0, 0);
    m_conditionsEffectsTitle->set_alignment(0, 0, 0);
    make_list(this, &m_conditionEffectList, &m_conditionEffectScrollBar);
    // help: "Select a condition or effect."
    m_conditionEffectList->set_help_info(PanelHelp(StyledPanel::GetString(0x77fc), -1));
    m_conditionEffectList->move_to_top();
    if (!make_button(this, &m_conditionEffectUpButton, "^", 0, 0, 0))
        return;
    // help: "Click to move the selected condition or effect up in the lis"
    m_conditionEffectUpButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77fd), -1));
    if (!make_button(this, &m_conditionEffectDownButton, "v", 0, 0, 0))
        return;
    // help: "Click to move the selected condition or effect down in the l"
    m_conditionEffectDownButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77fe), -1));
    if (!make_button(this, &m_newConditionButton, 0x29d8, 0))
        return; // "New Cond"
    // help: "Click to add a new condition."
    m_newConditionButton->set_help_info(PanelHelp(StyledPanel::GetString(0x77ff), -1));
    if (!make_button(this, &m_newEffectButton, 0x29d9, 0))
        return; // "New Effect"
    // help: "Click to add a new effect."
    m_newEffectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7800), -1));
    if (!make_button(this, &m_deleteConditionEffectButton, 0x29da, 0))
        return; // "Delete"
    // help: "Click to delete the selected condition or effect."
    m_deleteConditionEffectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7801), -1));
    if (!make_text(m_tabAreaPanel, &m_sourcePlayerLabel, 0x29f7))
        return; // "Source Player"
    if (!make_drop_down(m_tabAreaPanel, &m_sourcePlayerDropDown))
        return;
    // help: "Select a source player."
    m_sourcePlayerDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7802), -1));
    if (!make_text(m_tabAreaPanel, &m_triggerDescriptionLabel, 0x29df))
        return; // "Trigger Description"
    if (!make_input(m_tabAreaPanel, &m_triggerDescriptionEdit, "", 0xfff, 7, 1, 1))
        return;
    // help: "Type a description of the trigger."
    m_triggerDescriptionEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7803), -1));
    if (!make_text(m_tabAreaPanel, &m_descriptionStringIdLabel, 0x29e0))
        return; // "String Table ID"
    if (!make_input(m_tabAreaPanel, &m_descriptionStringIdEdit, "", 0x14, 3, 0, 0))
        return;
    // help: "Type a string table number for the description."
    m_descriptionStringIdEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7804), -1));
    if (!make_text(m_tabAreaPanel, &m_triggerNameLabel, 0x29de))
        return; // "Trigger Name"
    if (!make_input(m_tabAreaPanel, &m_triggerNameEdit, "", 0xfff, 0, 1, 1))
        return;
    // help: "Enter a name for the new trigger."
    m_triggerNameEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7805), -1));
    font = g_fontManager->GetFont(10);
    if (!make_text(m_tabAreaPanel, &m_triggerStateLabel, 0x29fe))
        return; // "Trigger Starting State"
    m_triggerOnButton = make_picture_button(m_tabAreaPanel, 1);
    // help: "Click to set the trigger starting state to on."
    m_triggerOnButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7806), -1));
    m_triggerOnButton->set_text(0, 0x29ff); // "On"
    m_triggerOnButton->SetFont(font);
    m_triggerOffButton = make_picture_button(m_tabAreaPanel, 1);
    // help: "Click to set the trigger starting state to off."
    m_triggerOffButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7807), -1));
    m_triggerOffButton->set_text(0, 0x2a00); // "Off"
    m_triggerOffButton->SetFont(font);
    if (!make_text(m_tabAreaPanel, &m_triggerLoopingLabel, 0x2a01))
        return; // "Trigger Looping"
    m_loopingYesButton = make_picture_button(m_tabAreaPanel, 1);
    // help: "Click to set the trigger loopability state to yes."
    m_loopingYesButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7808), -1));
    m_loopingYesButton->set_text(0, 0x2a02); // "Yes"
    m_loopingYesButton->SetFont(font);
    m_loopingNoButton = make_picture_button(m_tabAreaPanel, 1);
    // help: "Click to set the trigger loopability state to no."
    m_loopingNoButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7809), -1));
    m_loopingNoButton->set_text(0, 0x2a03); // "No"
    m_loopingNoButton->SetFont(font);
    if (!make_text(m_tabAreaPanel, &m_descriptionOrderLabel, 0x2a12))
        return; // "Description Order"
    if (!make_input(m_tabAreaPanel, &m_descriptionOrderEdit, "", 0xfff, 3, 0, 0))
        return;
    // help: "Type a number to set the description order."
    m_descriptionOrderEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x780a), -1));
    if (!make_text(m_tabAreaPanel, &m_objectiveLabel, 0x2a11))
        return; // "Display as Objective"
    m_objectiveYesButton = make_picture_button(m_tabAreaPanel, 1);
    m_objectiveYesButton->set_text(0, 0x2a02); // "Yes"
    // help: "Click to display this trigger objective."
    m_objectiveYesButton->set_help_info(PanelHelp(StyledPanel::GetString(0x780b), -1));
    m_objectiveYesButton->SetFont(font);
    m_objectiveNoButton = make_picture_button(m_tabAreaPanel, 1);
    // help: "Click to not display this trigger objective."
    m_objectiveNoButton->set_help_info(PanelHelp(StyledPanel::GetString(0x780c), -1));
    m_objectiveNoButton->set_text(0, 0x2a03); // "No"
    m_objectiveNoButton->SetFont(font);
    if (!make_text(m_tabAreaPanel, &m_conditionTypeLabel, 0x29e1))
        return; // "Conditions List"
    if (!make_drop_down(m_tabAreaPanel, &m_conditionTypeDropDown))
        return;
    // help: "Select a type of condition."
    m_conditionTypeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x780d), -1));
    if (!make_text(m_tabAreaPanel, &m_effectTypeLabel, 0x29e2))
        return; // "Effects List"
    if (!make_drop_down(m_tabAreaPanel, &m_effectTypeDropDown))
        return;
    // help: "Select a type of effect."
    m_effectTypeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x780e), -1));
    if (!make_text(m_tabAreaPanel, &m_timerLabel, 0x29e3))
        return; // "Timer"
    if (!make_input(m_tabAreaPanel, &m_timerEdit, "", 0xa, 3, 0, 0))
        return;
    // help: "Type a timer value."
    m_timerEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x780f), -1));
    if (!make_button(m_tabAreaPanel, &m_setAreaButton, 0x29e4, 0))
        return; // "Set Area"
    // help: "Click to set a destination area."
    m_setAreaButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7810), -1));
    if (!make_button(m_tabAreaPanel, &m_goToAreaButton, 0x29e5, 0))
        return; // "Go to Area"
    // help: "Click to go to the destination area."
    m_goToAreaButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7811), -1));
    if (!make_button(m_tabAreaPanel, &m_setLocationButton, 0x29fc, 0))
        return; // "Set Location"
    // help: "Click to set a location."
    m_setLocationButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7812), -1));
    if (!make_button(m_tabAreaPanel, &m_goToLocationButton, 0x29fd, 0))
        return; // "Go to Location"
    // help: "Click to go to a location."
    m_goToLocationButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7813), -1));
    if (!make_button(m_tabAreaPanel, &m_setObjectButton, 0x29e6, 0))
        return; // "Set Object"
    // help: "Click to set the target object."
    m_setObjectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7814), -1));
    if (!make_button(m_tabAreaPanel, &m_goToObjectButton, 0x29e7, 0))
        return; // "Go to Object"
    // help: "Click to go to the target object."
    m_goToObjectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7815), -1));
    if (!make_button(m_tabAreaPanel, &m_setObjectsButton, 0x2a06, 0))
        return; // "Set Objects"
    // help: "Click to set target objects."
    m_setObjectsButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7818), -1));
    if (!make_button(m_tabAreaPanel, &m_goToObjectsButton, 0x2a07, 0))
        return; // "Go to Objects"
    // help: "Click to go to target objects."
    m_goToObjectsButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7819), -1));
    if (!make_button(m_tabAreaPanel, &m_setNextObjectButton, 0x29e8, 0))
        return; // "Set Next Object"
    // help: "Click to set the next target object."
    m_setNextObjectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7816), -1));
    if (!make_button(m_tabAreaPanel, &m_goToNextObjectButton, 0x29e9, 0))
        return; // "Go to Next Object"
    // help: "Click to go to the next target object."
    m_goToNextObjectButton->set_help_info(PanelHelp(StyledPanel::GetString(0x7817), -1));
    if (!make_text(m_tabAreaPanel, &m_objectListTypeLabel, 0x2a0c))
        return; // "Object List Type"
    if (!make_drop_down(m_tabAreaPanel, &m_objectListTypeDropDown))
        return;
    // help: "Select the type of objects the object list holds."
    m_objectListTypeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x781a), -1));
    if (!make_text(m_tabAreaPanel, &m_objectListLabel, 0x29ea))
        return; // "Object List"
    if (!make_drop_down(m_tabAreaPanel, &m_objectListDropDown))
        return;
    // help: "Select an object from the list."
    m_objectListDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x781b), -1));
    m_objectListDropDown->SetColumn(0, 0x18);
    if (!make_text(m_tabAreaPanel, &m_attributeLabel, 0x29ee))
        return; // "Attributes List"
    if (!make_drop_down(m_tabAreaPanel, &m_attributeDropDown))
        return;
    // help: "Select a player attribute."
    m_attributeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x781f), -1));
    if (!make_text(m_tabAreaPanel, &m_tributeLabel, 0x29f8))
        return; // "Tribute List"
    if (!make_drop_down(m_tabAreaPanel, &m_tributeDropDown))
        return;
    // help: "Select what to tribute."
    m_tributeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7820), -1));
    if (!make_text(m_tabAreaPanel, &m_quantityLabel, 0x29eb))
        return; // "Quantity"
    if (!make_input(m_tabAreaPanel, &m_quantityEdit, "", 0xa, 2, 0, 0))
        return;
    // help: "Type an amount."
    m_quantityEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x781c), -1));
    if (!make_text(m_tabAreaPanel, &m_panelNumberLabel, 0x2a13))
        return; // "Number"
    if (!make_input(m_tabAreaPanel, &m_panelNumberEdit, "", 1, 3, 0, 0))
        return;
    // help: "Type the instruction panel number (0 = top, 1 = middle, 2 = "
    m_panelNumberEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x782a), -1));
    if (!make_text(m_tabAreaPanel, &m_technologyLabel, 0x29ec))
        return; // "Technologies"
    if (!make_drop_down(m_tabAreaPanel, &m_technologyDropDown))
        return;
    // help: "Select a technology."
    m_technologyDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x781d), -1));
    if (!make_text(m_tabAreaPanel, &m_targetPlayerLabel, 0x29ed))
        return; // "Target Player"
    if (!make_drop_down(m_tabAreaPanel, &m_targetPlayerDropDown))
        return;
    // help: "Select a target player."
    m_targetPlayerDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x781e), -1));
    if (!make_text(m_tabAreaPanel, &m_triggerChoiceLabel, 0x29f6))
        return; // "Trigger List"
    if (!make_drop_down(m_tabAreaPanel, &m_triggerChoiceDropDown))
        return;
    // help: "Select a scenario trigger."
    m_triggerChoiceDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7821), -1));
    if (!make_text(m_tabAreaPanel, &m_soundFileLabel, 0x29f0))
        return; // "Sound File"
    if (!make_drop_down(m_tabAreaPanel, &m_soundFileDropDown))
        return;
    // help: "Select a sound file."
    m_soundFileDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7822), -1));
    if (!make_drop_down(m_tabAreaPanel, &m_wavFileDropDown))
        return;
    if (!make_text(m_tabAreaPanel, &m_soundIdLabel, 0x29fb))
        return; // "Sound Resource ID"
    if (!make_input(m_tabAreaPanel, &m_soundIdEdit, "", 0xa, 3, 0, 0))
        return;
    // help: "Type a sound resource ID."
    m_soundIdEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7823), -1));
    if (!make_text(m_tabAreaPanel, &m_effectMessageLabel, 0x29f1))
        return; // "Message"
    if (!make_input(m_tabAreaPanel, &m_effectMessageEdit, "", 0xc8, 7, 1, 1))
        return;
    // help: "Type message text."
    m_effectMessageEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7824), -1));
    if (!make_text(m_tabAreaPanel, &m_effectMessageIdLabel, 0x29e0))
        return; // "String Table ID"
    if (!make_input(m_tabAreaPanel, &m_effectMessageIdEdit, "", 0x14, 3, 0, 0))
        return;
    // help: "Type a message resource ID."
    m_effectMessageIdEdit->set_help_info(PanelHelp(StyledPanel::GetString(0x7825), -1));
    if (!make_text(m_tabAreaPanel, &m_diplomacyStateLabel, 0x29f2))
        return; // "Diplomacy State"
    if (!make_drop_down(m_tabAreaPanel, &m_diplomacyStateDropDown))
        return;
    // help: "Select a diplomacy state."
    m_diplomacyStateDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7826), -1));
    if (!make_text(m_tabAreaPanel, &m_aiTriggerLabel, 0x29f3))
        return; // "AI Trigger Number"
    if (!make_drop_down(m_tabAreaPanel, &m_aiTriggerDropDown))
        return;
    // help: "Select an AI script."
    m_aiTriggerDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7827), -1));
    if (!make_text(m_tabAreaPanel, &m_aiSignalLabel, 0x2a14))
        return; // "AI Signal Value"
    if (!make_drop_down(m_tabAreaPanel, &m_aiSignalDropDown))
        return;
    if (!make_text(m_tabAreaPanel, &m_objectGroupLabel, 0x2a04))
        return; // "Object Group"
    if (!make_drop_down(m_tabAreaPanel, &m_objectGroupDropDown))
        return;
    // help: "Select an object grouping."
    m_objectGroupDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7828), -1));
    if (!make_text(m_tabAreaPanel, &m_objectTypeLabel, 0x2a05))
        return; // "Object Type"
    if (!make_drop_down(m_tabAreaPanel, &m_objectTypeDropDown))
        return;
    // help: "Select an object type."
    m_objectTypeDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x7829), -1));
    if (!make_text(m_tabAreaPanel, &m_difficultyLevelLabel, 0x2a16))
        return; // "Difficulty Level"
    if (!make_drop_down(m_tabAreaPanel, &m_difficultyLevelDropDown))
        return;
    // help: "Select a difficulty level"
    m_difficultyLevelDropDown->set_help_info(PanelHelp(StyledPanel::GetString(0x782c), -1));
    if (!make_check_box(m_tabAreaPanel, &m_inverseConditionCheckBox))
        return;
    if (!make_text(m_tabAreaPanel, &m_inverseConditionLabel, 0x2a23))
        return; // "Inverse Condition"
    if (!make_text(m_tabAreaPanel, &m_attackStanceLabel, 0x2a24))
        return; // "Set Attack Stance"
    if (!make_drop_down(m_tabAreaPanel, &m_attackStanceDropDown))
        return;
    m_soundFileDropDown->SetListLimit(0);
    fill_file_list(m_soundFileDropDown, StoragePoint(0x1f), ".mp3", true, -1, true, false, false);
    m_wavFileDropDown->SetListLimit(0);
    fill_file_list(m_wavFileDropDown, StoragePoint(0x1f), ".wav", true, -1, false, false, false);
    // TODO(decomp): the lines are copied up to the list's selected line (its
    // m_selectedLine), not its number of lines.
    for (int i = 0; i < m_wavFileDropDown->get_list_selection(); i++) {
        int value = m_wavFileDropDown->GetLineValue(i);
        m_soundFileDropDown->AddLine(m_wavFileDropDown->GetLineText(i, 0), value);
    }
    m_soundFileDropDown->SetChoice(0);
    m_triggerOnButton->set_radio_info(&m_triggerOnButton, 2);
    m_triggerOffButton->set_radio_info(&m_triggerOnButton, 2);
    m_loopingYesButton->set_radio_info(&m_loopingYesButton, 2);
    m_loopingNoButton->set_radio_info(&m_loopingYesButton, 2);
    m_objectiveYesButton->set_radio_info(&m_objectiveYesButton, 2);
    m_objectiveNoButton->set_radio_info(&m_objectiveYesButton, 2);
    Panel *triggerFields[4] = {m_triggerNameEdit, m_descriptionStringIdEdit, m_descriptionOrderEdit, m_triggerDescriptionEdit};
    m_effectMessageEdit->set_tab_order(m_effectMessageIdEdit, m_effectMessageIdEdit);
    m_effectMessageIdEdit->set_tab_order(m_effectMessageEdit, m_effectMessageEdit);
    set_tab_order(triggerFields, 4);
    m_panelNumberEdit->set_tab_order((Panel *)NULL, (Panel *)NULL);
    m_tabAreaPanel->move_to_top();
}

// ---- 0x675000 on ----

// 0x675440
int TRIBE_Screen_Sed::make_check_box(Panel *parent, ButtonPanel **out)
{
    *out = create_check_box(parent, 0, 0, 0, 0, 1, 0);
    (*out)->move_to_top();
    (*out)->set_visible(0);
    return 1;
}

// 0x675480
// The panel's own maker is called, not the virtual slot.
ButtonPanel *TRIBE_Screen_Sed::make_picture_button(Panel *parent, int unk)
{
    ButtonPanel *button = StyledPanel::create_picture_button(parent, unk, 0, 0, 0, 0, 1, 0);
    button->move_to_top();
    button->set_visible(0);
    return button;
}

// 0x6754c0
// The members in the executable's order of its stores (the pairs and
// triples interleaved are the source's unrolled loops over rows of panels,
// probably; their arrays are not known yet).
void TRIBE_Screen_Sed::clearPanelPointers()
{
    unk_0x340 = NULL;
    m_mainView = NULL;
    m_diamondMap = NULL;
    m_messagePanel = NULL;
    m_tabAreaPanel = NULL;
    unk_0x280 = NULL;
    m_mapTabButton = NULL;
    m_terrainTabButton = NULL;
    m_playersTabButton = NULL;
    m_unitsTabButton = NULL;
    m_diplomacyTabButton = NULL;
    m_globalVictoryTabButton = NULL;
    m_optionsTabButton = NULL;
    m_messagesTabButton = NULL;
    m_cinematicsTabButton = NULL;
    m_triggersTabButton = NULL;
    m_menuButton = NULL;
    m_helpButton = NULL;
    m_mapTitle = NULL;
    m_blankMapButton = NULL;
    m_blankMapLabel = NULL;
    m_randomMapButton = NULL;
    m_randomMapLabel = NULL;
    m_seedMapButton = NULL;
    m_seedMapLabel = NULL;
    m_defaultTerrainDropDown = NULL;
    m_defaultTerrainLabel = NULL;
    m_mapSizeDropDown = NULL;
    m_mapSizeLabel = NULL;
    m_randomMapLocationDropDown = NULL;
    m_randomMapLocationLabel = NULL;
    m_generatingMapText = NULL;
    m_seedLabel = NULL;
    m_seedEdit = NULL;
    m_usedSeedLabel = NULL;
    m_usedSeedText = NULL;
    m_generateMapButton = NULL;
    m_aiMapTypeLabel = NULL;
    m_aiMapTypeDropDown = NULL;
    m_brushSizeTitle = NULL;
    m_brushTypeTitle = NULL;
    m_terrainListTitle = NULL;
    m_tinyBrushButton = NULL;
    m_tinyBrushLabel = NULL;
    m_smallBrushButton = NULL;
    m_smallBrushLabel = NULL;
    m_mediumBrushButton = NULL;
    m_mediumBrushLabel = NULL;
    m_largeBrushButton = NULL;
    m_largeBrushLabel = NULL;
    m_hugeBrushButton = NULL;
    m_hugeBrushLabel = NULL;
    m_paintTerrainButton = NULL;
    m_paintTerrainLabel = NULL;
    m_elevationButton = NULL;
    m_elevationLabel = NULL;
    m_cliffsButton = NULL;
    m_cliffsLabel = NULL;
    m_mapCopyButton = NULL;
    m_mapCopyLabel = NULL;
    m_eraseButton = NULL;
    m_eraseLabel = NULL;
    m_terrainList = NULL;
    m_terrainScrollBar = NULL;
    m_copyAreaButton = NULL;
    m_copyModeTitle = NULL;
    m_rotateLeftButton = NULL;
    m_rotateRightButton = NULL;
    m_flipLeftRightButton = NULL;
    m_flipUpDownButton = NULL;
    m_changePlayerButton = NULL;
    m_changeToPlayerDropDown = NULL;
    m_changeToPlayerLabel = NULL;
    m_startingAgeDropDown = NULL;
    m_playerNameIdEdit = NULL;
    m_playerNameIdLabel = NULL;
    m_playerCountLabel = NULL;
    m_startingAgeLabel = NULL;
    m_playersTabPlayerDropDown = NULL;
    m_playerCountDropDown = NULL;
    m_foodLabel = NULL;
    m_foodEdit = NULL;
    m_woodLabel = NULL;
    m_woodEdit = NULL;
    m_stoneLabel = NULL;
    m_stoneEdit = NULL;
    m_goldLabel = NULL;
    m_goldEdit = NULL;
    m_popLimitLabel = NULL;
    m_popLimitEdit = NULL;
    m_tribeNameLabel = NULL;
    m_tribeNameEdit = NULL;
    m_playerTypeLabel = NULL;
    m_playerTypeDropDown = NULL;
    m_civilizationLabel = NULL;
    m_civilizationDropDown = NULL;
    m_personalityDropDown = NULL;
    m_personalityLabel = NULL;
    m_colorDropDown = NULL;
    m_colorLabel = NULL;
    m_basePriorityLabel = NULL;
    m_basePriorityEdit = NULL;
    m_unitsPlayerDropDown = NULL;
    m_placeButton = NULL;
    m_placeLabel = NULL;
    m_deleteUnitButton = NULL;
    m_deleteUnitLabel = NULL;
    m_moveButton = NULL;
    m_moveLabel = NULL;
    m_rotateButton = NULL;
    m_rotateLabel = NULL;
    m_selectButton = NULL;
    m_selectLabel = NULL;
    m_unitList = NULL;
    m_unitScrollBar = NULL;
    m_garrisonList = NULL;
    m_garrisonScrollBar = NULL;
    m_garrisonTitle = NULL;
    m_garrisonDeleteButton = NULL;
    m_garrisonDeleteLabel = NULL;
    unk_0x524 = NULL;
    unk_0x528 = NULL;
    unk_0x52c = NULL;
    unk_0x530 = NULL;
    unk_0x534 = NULL;
    unk_0x538 = NULL;
    unk_0x53c = NULL;
    unk_0x540 = NULL;
    unk_0x544 = NULL;
    m_unitsCategoryButton = NULL;
    m_buildingsCategoryButton = NULL;
    m_heroesCategoryButton = NULL;
    m_otherCategoryButton = NULL;
    unk_0x57c = 0;
    unk_0x2c8 = 0;
    for (int i = 0; i < 6; i++)
        m_buildingIconShapes[i] = NULL;
    m_selectedObjectPanel = NULL;
    m_conquestCheckBox = NULL;
    m_explorationCheckBox = NULL;
    m_relicsCheckBox = NULL;
    m_anyOneButton = NULL;
    m_anyOneLabel = NULL;
    m_allButton = NULL;
    m_allLabel = NULL;
    m_victoryQuantityLabel = NULL;
    m_whichConditionsLabel = NULL;
    m_victoryConditionTitle = NULL;
    m_conquestConditionLabel = NULL;
    m_explorationConditionLabel = NULL;
    unk_0x5b0 = NULL;
    m_relicsConditionLabel = NULL;
    m_explorationEdit = NULL;
    m_relicsEdit = NULL;
    m_standardVictoryLabel = NULL;
    m_standardVictoryButton = NULL;
    m_conquestVictoryLabel = NULL;
    m_conquestVictoryButton = NULL;
    m_scoreVictoryLabel = NULL;
    m_scoreVictoryButton = NULL;
    m_timeLimitVictoryLabel = NULL;
    m_timeLimitVictoryButton = NULL;
    m_customVictoryLabel = NULL;
    m_customVictoryButton = NULL;
    m_scoreLabel = NULL;
    m_scoreDropDown = NULL;
    m_timeLimitLabel = NULL;
    m_timeLimitDropDown = NULL;
    m_instructionsButton = NULL;
    m_instructionsLabel = NULL;
    m_hintsButton = NULL;
    m_hintsLabel = NULL;
    m_victoryMessageButton = NULL;
    m_victoryMessageLabel = NULL;
    m_lossMessageButton = NULL;
    m_lossMessageLabel = NULL;
    m_historyButton = NULL;
    m_historyLabel = NULL;
    m_scoutButton = NULL;
    m_scoutLabel = NULL;
    m_messageEdit = NULL;
    m_messageStringIdEdit = NULL;
    m_messageStringIdLabel = NULL;
    m_pregameCinematicLabel = NULL;
    m_pregameCinematicDropDown = NULL;
    m_victoryCinematicLabel = NULL;
    m_victoryCinematicDropDown = NULL;
    m_lossCinematicLabel = NULL;
    m_lossCinematicDropDown = NULL;
    m_instructionMapLabel = NULL;
    m_instructionMapDropDown = NULL;
    m_fullTechTreeLabel = NULL;
    m_fullTechTreeCheckBox = NULL;
    m_optionsPlayerDropDown = NULL;
    m_disabledKindTitle = NULL;
    m_testingDifficultyLabel = NULL;
    m_testingDifficultyDropDown = NULL;
    m_disableBuildingsButton = NULL;
    m_disableUnitsButton = NULL;
    m_disableTechsButton = NULL;
    m_disabledListLabel = NULL;
    m_fullListLabel = NULL;
    m_disabledList = NULL;
    m_disabledListScrollBar = NULL;
    m_fullList = NULL;
    m_fullListScrollBar = NULL;
    m_disableAllButton = NULL;
    m_enableAllButton = NULL;
    m_disableButton = NULL;
    m_enableButton = NULL;
    m_setViewButton = NULL;
    m_goToViewButton = NULL;
    m_diplomacyPlayerDropDown = NULL;
    m_player1NumberText = NULL;
    m_player1AllyButton = NULL;
    m_player1NeutralButton = NULL;
    m_player1EnemyButton = NULL;
    m_player1AlliedVictoryCheckBox = NULL;
    m_player2NumberText = NULL;
    m_player2AllyButton = NULL;
    m_player2NeutralButton = NULL;
    m_player2EnemyButton = NULL;
    m_player2AlliedVictoryCheckBox = NULL;
    m_player3NumberText = NULL;
    m_player3AllyButton = NULL;
    m_player3NeutralButton = NULL;
    m_player3EnemyButton = NULL;
    m_player3AlliedVictoryCheckBox = NULL;
    m_player4NumberText = NULL;
    m_player4AllyButton = NULL;
    m_player4NeutralButton = NULL;
    m_player4EnemyButton = NULL;
    m_player4AlliedVictoryCheckBox = NULL;
    m_player5NumberText = NULL;
    m_player5AllyButton = NULL;
    m_player5NeutralButton = NULL;
    m_player5EnemyButton = NULL;
    m_player5AlliedVictoryCheckBox = NULL;
    m_player6NumberText = NULL;
    m_player6AllyButton = NULL;
    m_player6NeutralButton = NULL;
    m_player6EnemyButton = NULL;
    m_player6AlliedVictoryCheckBox = NULL;
    m_player7NumberText = NULL;
    m_player7AllyButton = NULL;
    m_player7NeutralButton = NULL;
    m_player7EnemyButton = NULL;
    m_player7AlliedVictoryCheckBox = NULL;
    m_player8NumberText = NULL;
    m_player8AllyButton = NULL;
    m_player8NeutralButton = NULL;
    m_player8EnemyButton = NULL;
    m_player8AlliedVictoryCheckBox = NULL;
    m_allyLabel = NULL;
    m_neutralLabel = NULL;
    m_enemyLabel = NULL;
    m_alliedVictoryLabel = NULL;
    m_lockTeamsCheckBox = NULL;
    m_lockTeamsLabel = NULL;
    m_playersChooseTeamsCheckBox = NULL;
    m_playersChooseTeamsLabel = NULL;
    m_randomStartPointsCheckBox = NULL;
    m_randomStartPointsLabel = NULL;
    m_maxTeamsDropDown = NULL;
    m_maxTeamsLabel = NULL;
    m_triggerList = NULL;
    m_triggerScrollBar = NULL;
    m_triggersTitle = NULL;
    m_triggerInfoButton = NULL;
    m_newTriggerButton = NULL;
    m_deleteTriggerButton = NULL;
    m_triggerUpButton = NULL;
    m_triggerDownButton = NULL;
    m_conditionEffectList = NULL;
    m_conditionEffectScrollBar = NULL;
    m_conditionsEffectsTitle = NULL;
    m_conditionEffectUpButton = NULL;
    m_conditionEffectDownButton = NULL;
    m_newConditionButton = NULL;
    m_newEffectButton = NULL;
    m_deleteConditionEffectButton = NULL;
    m_sourcePlayerLabel = NULL;
    m_sourcePlayerDropDown = NULL;
    m_triggerDescriptionLabel = NULL;
    m_triggerDescriptionEdit = NULL;
    m_descriptionStringIdLabel = NULL;
    m_descriptionStringIdEdit = NULL;
    m_triggerNameLabel = NULL;
    m_triggerNameEdit = NULL;
    m_triggerStateLabel = NULL;
    m_triggerOnButton = NULL;
    m_triggerOffButton = NULL;
    m_triggerLoopingLabel = NULL;
    m_loopingYesButton = NULL;
    m_loopingNoButton = NULL;
    m_descriptionOrderEdit = NULL;
    m_descriptionOrderLabel = NULL;
    m_objectiveLabel = NULL;
    m_objectiveYesButton = NULL;
    m_objectiveNoButton = NULL;
    m_conditionTypeLabel = NULL;
    m_conditionTypeDropDown = NULL;
    m_effectTypeLabel = NULL;
    m_effectTypeDropDown = NULL;
    m_timerLabel = NULL;
    m_timerEdit = NULL;
    m_setAreaButton = NULL;
    m_goToAreaButton = NULL;
    m_setLocationButton = NULL;
    m_goToLocationButton = NULL;
    m_setObjectButton = NULL;
    m_goToObjectButton = NULL;
    m_setObjectsButton = NULL;
    m_goToObjectsButton = NULL;
    m_setNextObjectButton = NULL;
    m_goToNextObjectButton = NULL;
    m_objectListTypeLabel = NULL;
    m_objectListTypeDropDown = NULL;
    m_objectListLabel = NULL;
    m_objectListDropDown = NULL;
    m_attributeLabel = NULL;
    m_attributeDropDown = NULL;
    m_tributeLabel = NULL;
    m_tributeDropDown = NULL;
    m_quantityLabel = NULL;
    m_quantityEdit = NULL;
    m_panelNumberLabel = NULL;
    m_panelNumberEdit = NULL;
    m_technologyLabel = NULL;
    m_technologyDropDown = NULL;
    m_targetPlayerLabel = NULL;
    m_targetPlayerDropDown = NULL;
    m_triggerChoiceLabel = NULL;
    m_triggerChoiceDropDown = NULL;
    m_soundFileLabel = NULL;
    m_soundFileDropDown = NULL;
    m_wavFileDropDown = NULL;
    m_soundIdLabel = NULL;
    m_soundIdEdit = NULL;
    m_effectMessageLabel = NULL;
    m_effectMessageEdit = NULL;
    m_effectMessageIdLabel = NULL;
    m_effectMessageIdEdit = NULL;
    m_diplomacyStateLabel = NULL;
    m_diplomacyStateDropDown = NULL;
    m_aiTriggerLabel = NULL;
    m_aiTriggerDropDown = NULL;
    m_aiSignalLabel = NULL;
    m_aiSignalDropDown = NULL;
    m_objectGroupLabel = NULL;
    m_objectGroupDropDown = NULL;
    m_objectTypeLabel = NULL;
    m_objectTypeDropDown = NULL;
    m_difficultyLevelLabel = NULL;
    m_difficultyLevelDropDown = NULL;
    m_inverseConditionLabel = NULL;
    m_inverseConditionCheckBox = NULL;
    m_attackStanceLabel = NULL;
    m_attackStanceDropDown = NULL;
}

// 0x675f70
// The diplomacy tab shown for a player: its stance toward each of the
// eight (the allied, neutral or enemy button of each), the allied victory
// of the player alone, the teams locked, +0x4a41 and +0x4a42, and the
// number of +0x4a43 (2 to 4) chosen.
void TRIBE_Screen_Sed::fillDiplomacyTab(int player)
{
    if (player < 0)
        return;
    for (int i = 0; i < 8; i++) {
        int stance = getScenario()->getDiplomacy(player, i);
        if (stance == 0)
            (&m_player1AllyButton)[3 * i]->set_radio_button();
        else if (stance == 1)
            (&m_player1AllyButton)[3 * i + 1]->set_radio_button();
        else if (stance == 3)
            (&m_player1AllyButton)[3 * i + 2]->set_radio_button();
        (&m_player1AlliedVictoryCheckBox)[i]->set_state(0);
    }
    (&m_player1AlliedVictoryCheckBox)[player]->set_state(getScenario()->getAlliedVictory(player));
    m_lockTeamsCheckBox->set_state(getScenario()->m_teamsLocked != 0);
    m_playersChooseTeamsCheckBox->set_state(getScenario()->m_playersChooseTeams);
    m_randomStartPointsCheckBox->set_state(getScenario()->m_randomStartPoints);
    unsigned int count = (unsigned char)getScenario()->m_maxTeams;
    if (count < 2)
        count = 2;
    else if (count > 4)
        count = 4;
    m_maxTeamsDropDown->SetChoice(count - 2);
}

// 0x6760b0
// The victory tab shown: its kind's button (+0x318, the scenario's kind
// plus 1, 5 for any other), the score (900 for none) and the time (9000
// for none), all or any, the conquest, exploration and relics boxes with
// their amounts, then the scenario's victory conditions given to the
// world's players again.
void TRIBE_Screen_Sed::fillVictoryTab()
{
    switch (getScenario()->getVictoryType()) {
    case 0:
        m_victoryKind = 1;
        break;
    case 1:
        m_victoryKind = 2;
        break;
    case 2:
        m_victoryKind = 3;
        break;
    case 3:
        m_victoryKind = 4;
        break;
    default:
        m_victoryKind = 5;
        break;
    }
    int score = getScenario()->getVictoryScore();
    m_scoreDropDown->SetChoiceByValue(score != 0 ? score : 900);
    int time = getScenario()->getVictoryTime();
    m_timeLimitDropDown->SetChoiceByValue(time != 0 ? time : 9000);
    (getScenario()->getVictoryAll() != 0 ? m_allButton : m_anyOneButton)->set_radio_button();
    m_conquestCheckBox->set_state(getScenario()->getVictoryConquest() != 0);
    char number[20];
    const char *text;
    int exploration = getScenario()->getVictoryExploration();
    if (exploration != 0) {
        m_explorationCheckBox->set_state(1);
        _itoa_s(exploration, number, sizeof(number), 10);
        text = number;
    } else {
        m_explorationCheckBox->set_state(0);
        text = "0";
    }
    static_cast<EditPanel *>(m_explorationEdit)->setText(text);
    int relics = getScenario()->getVictoryRelics();
    if (relics != 0) {
        m_relicsCheckBox->set_state(1);
        _itoa_s(relics, number, sizeof(number), 10);
        text = number;
    } else {
        m_relicsCheckBox->set_state(0);
        text = "0";
    }
    static_cast<EditPanel *>(m_relicsEdit)->setText(text);
    getScenario()->applyVictoryConditions(getWorld(), 1);
}

// 0x676290
// The editor's panels placed: the tabs, the menu, the map, the minimap's
// buttons and the main view by their positioning (their places follow the
// screen's size), then every panel of each tab's area at its fixed place in
// that area. Nothing without the main view.
void TRIBE_Screen_Sed::placePanels()
{
    if (m_mainView == NULL)
        return;
    // The tabs, two rows of five, each beside the one before it, the second
    // row below the first. TODO(decomp): the tabs are an array in the
    // original (its loops index them); here they are reached from the first.
    ButtonPanel **tabs = &m_mapTabButton;
    for (int i = 0; i < 5; i++)
        tabs[i]->set_positioning(PanelPosition(0x50, 2, 2, 2, 2, 50, 109, 22, 22, i == 0 ? NULL : tabs[i - 1], NULL,
                                               NULL, NULL));
    for (int i = 5; i < 10; i++)
        tabs[i]->set_positioning(PanelPosition(0x50, 2, 2, 2, 2, 50, 109, 22, 22, i == 5 ? NULL : tabs[i - 1],
                                               tabs[i - 5], NULL, NULL));
    m_menuButton->set_positioning(PanelPosition(0x60, 2, 5, 3, 3, 58, 58, 20, 40, NULL, NULL, NULL, NULL));
    m_helpButton->set_positioning(PanelPosition(0xa0, 5, 5, 5, 5, 20, 20, 20, 20, NULL, NULL, NULL, NULL));
    m_diamondMap->set_positioning(PanelPosition(0xa0, 0, 2, 0, 2, 275, 275, 135, 135, NULL, NULL, NULL, NULL));
    m_tabAreaPanel->set_positioning(PanelPosition(0x90, 2, 2, 2, 2, 0, 0, 150, 150, NULL, NULL, m_diamondMap, NULL));
    m_heroesCategoryButton->set_positioning(PanelPosition(0x90, 1, 0, 0, 1, 113, 113, 23, 23, NULL, NULL, NULL, m_tabAreaPanel));
    m_otherCategoryButton->set_positioning(PanelPosition(0x90, 1, 0, 1, 2, 114, 114, 23, 23, m_heroesCategoryButton, NULL, NULL, m_tabAreaPanel));
    m_unitsCategoryButton->set_positioning(PanelPosition(0x90, 1, 1, 0, 1, 113, 113, 23, 23, NULL, NULL, NULL, m_heroesCategoryButton));
    m_buildingsCategoryButton->set_positioning(PanelPosition(0x90, 1, 1, 1, 2, 114, 114, 23, 23, m_unitsCategoryButton, NULL, NULL, m_otherCategoryButton));
    m_deleteConditionEffectButton->set_positioning(PanelPosition(0x90, 1, 0, 1, 3, 225, 225, 22, 22, NULL, NULL, NULL, m_tabAreaPanel));
    m_newConditionButton->set_positioning(PanelPosition(0x90, 1, 0, 0, 1, 112, 112, 22, 22, NULL, NULL, NULL, m_deleteConditionEffectButton));
    m_newEffectButton->set_positioning(PanelPosition(0x90, 1, 0, 0, 1, 112, 112, 22, 22, m_newConditionButton, NULL, NULL, m_deleteConditionEffectButton));
    // The main view lies right of the panel of the mode 4 or of the mode 10.
    Panel *besideView = NULL;
    if (m_currentTab == 4) {
        m_unitList->set_positioning(PanelPosition(0x50, 0, 6, 0, 0, 250, 250, 0, 0, NULL, m_menuButton, NULL, m_unitsCategoryButton));
        besideView = m_unitList;
    } else if (m_currentTab == 10) {
        int height = m_rect.height - 190;
        m_triggersTitle->set_positioning(PanelPosition(0x50, 0, 10, 2, 0, 225, 225, 22, 22, NULL, m_menuButton, NULL, NULL));
        besideView = m_triggersTitle;
        m_triggerList->set_positioning(
            PanelPosition(0x50, 0, 0, 0, 1, 200, 200, 100, (height - 66) / 3, NULL, m_triggersTitle, NULL, NULL));
        int half = m_triggerList->m_rect.height / 2;
        m_triggerUpButton->set_positioning(
            PanelPosition(0x50, 0, 0, 0, 1, 25, 25, half, half, m_triggerList, m_triggersTitle, NULL, m_triggerDownButton));
        m_triggerDownButton->set_positioning(
            PanelPosition(0x50, 0, 1, 0, 1, 25, 25, half, half, m_triggerList, m_triggerUpButton, NULL, m_newTriggerButton));
        m_deleteTriggerButton->set_positioning(PanelPosition(0x50, 0, 1, 0, 1, 75, 75, 22, 22, NULL, m_triggerList, NULL, NULL));
        m_newTriggerButton->set_positioning(PanelPosition(0x50, 0, 1, 0, 1, 75, 75, 22, 22, m_deleteTriggerButton, m_triggerList, NULL, NULL));
        m_triggerInfoButton->set_positioning(PanelPosition(0x50, 0, 1, 0, 1, 75, 75, 22, 22, m_newTriggerButton, m_triggerList, NULL, NULL));
        m_conditionsEffectsTitle->set_positioning(PanelPosition(0x50, 0, 5, 0, 0, 225, 225, 22, 22, NULL, m_triggerInfoButton, NULL, NULL));
        m_conditionEffectList->set_positioning(
            PanelPosition(0x50, 0, 0, 0, 1, 200, 200, 100, height, NULL, m_conditionsEffectsTitle, NULL, m_newConditionButton));
        half = m_conditionEffectList->m_rect.height / 2;
        m_conditionEffectUpButton->set_positioning(
            PanelPosition(0x50, 0, 0, 0, 1, 25, 25, half, half, m_conditionEffectList, m_conditionsEffectsTitle, NULL, m_conditionEffectDownButton));
        m_conditionEffectDownButton->set_positioning(
            PanelPosition(0x50, 0, 1, 0, 1, 25, 25, half, half, m_conditionEffectList, m_conditionEffectUpButton, NULL, m_newConditionButton));
    }
    m_mainView->set_positioning(PanelPosition(0x50, 1, 6, 0, 3, 0, 0, 0, 0, besideView, m_menuButton, NULL, m_tabAreaPanel));
    m_messagePanel->set_positioning(PanelPosition(0x90, 4, 4, 4, 4, 0, 0, 50, 50, NULL, NULL, NULL, NULL));
    m_mapTitle->set_fixed_position(ui::Rect(4, 4, 120, 22));
    m_blankMapButton->set_fixed_position(ui::Rect(4, 22, 22, 22));
    m_randomMapButton->set_fixed_position(ui::Rect(4, 44, 22, 22));
    m_seedMapButton->set_fixed_position(ui::Rect(4, 66, 22, 22));
    m_blankMapLabel->set_fixed_position(ui::Rect(26, 22, 150, 22));
    m_randomMapLabel->set_fixed_position(ui::Rect(26, 44, 150, 22));
    m_seedMapLabel->set_fixed_position(ui::Rect(26, 66, 150, 22));
    m_mapSizeLabel->set_fixed_position(ui::Rect(180, 4, 250, 22));
    m_mapSizeDropDown->set_fixed_position(ui::Rect(180, 22, 250, 24));
    m_randomMapLocationLabel->set_fixed_position(ui::Rect(180, 48, 250, 22));
    m_randomMapLocationDropDown->set_fixed_position(ui::Rect(180, 66, 250, 24));
    m_defaultTerrainLabel->set_fixed_position(ui::Rect(180, 48, 250, 22));
    m_defaultTerrainDropDown->set_fixed_position(ui::Rect(180, 66, 250, 24));
    m_seedLabel->set_fixed_position(ui::Rect(26, 90, 150, 22));
    m_seedEdit->set_fixed_position(ui::Rect(26, 112, 60, 22));
    m_usedSeedLabel->set_fixed_position(ui::Rect(26, 90, 150, 22));
    m_usedSeedText->set_fixed_position(ui::Rect(26, 112, 60, 22));
    m_generateMapButton->set_fixed_position(ui::Rect(190, 96, 220, 38));
    m_brushTypeTitle->set_fixed_position(ui::Rect(2, 1, 115, 20));
    m_paintTerrainButton->set_fixed_position(ui::Rect(2, 23, 25, 22));
    m_elevationButton->set_fixed_position(ui::Rect(2, 45, 25, 22));
    m_cliffsButton->set_fixed_position(ui::Rect(2, 67, 25, 22));
    m_mapCopyButton->set_fixed_position(ui::Rect(2, 89, 25, 22));
    m_eraseButton->set_fixed_position(ui::Rect(2, 111, 25, 22));
    m_paintTerrainLabel->set_fixed_position(ui::Rect(27, 23, 130, 22));
    m_elevationLabel->set_fixed_position(ui::Rect(27, 45, 130, 22));
    m_cliffsLabel->set_fixed_position(ui::Rect(27, 67, 130, 22));
    m_mapCopyLabel->set_fixed_position(ui::Rect(27, 89, 130, 22));
    m_eraseLabel->set_fixed_position(ui::Rect(27, 111, 130, 22));
    m_terrainList->set_fixed_position(ui::Rect(158, 20, 200, 90));
    m_terrainListTitle->set_fixed_position(ui::Rect(158, 1, 200, 18));
    m_brushSizeTitle->set_fixed_position(ui::Rect(360, 1, 110, 18));
    m_tinyBrushButton->set_fixed_position(ui::Rect(363, 20, 25, 20));
    m_smallBrushButton->set_fixed_position(ui::Rect(363, 40, 25, 20));
    m_mediumBrushButton->set_fixed_position(ui::Rect(363, 60, 25, 20));
    m_largeBrushButton->set_fixed_position(ui::Rect(363, 80, 25, 20));
    m_hugeBrushButton->set_fixed_position(ui::Rect(363, 100, 25, 20));
    m_tinyBrushLabel->set_fixed_position(ui::Rect(389, 20, 130, 20));
    m_smallBrushLabel->set_fixed_position(ui::Rect(389, 40, 130, 20));
    m_mediumBrushLabel->set_fixed_position(ui::Rect(389, 60, 130, 20));
    m_largeBrushLabel->set_fixed_position(ui::Rect(389, 80, 130, 20));
    m_hugeBrushLabel->set_fixed_position(ui::Rect(389, 100, 130, 20));
    m_copyModeTitle->set_fixed_position(ui::Rect(158, 1, 400, 18));
    m_copyModeTitle->set_alignment(0, 1, 0);
    m_copyAreaButton->set_fixed_position(ui::Rect(158, 20, 400, 20));
    m_rotateLeftButton->set_fixed_position(ui::Rect(158, 40, 200, 20));
    m_rotateRightButton->set_fixed_position(ui::Rect(358, 40, 200, 20));
    m_flipLeftRightButton->set_fixed_position(ui::Rect(158, 60, 200, 20));
    m_flipUpDownButton->set_fixed_position(ui::Rect(358, 60, 200, 20));
    m_changePlayerButton->set_fixed_position(ui::Rect(158, 80, 400, 20));
    m_changeToPlayerLabel->set_fixed_position(ui::Rect(370, 108, 200, 18));
    m_changeToPlayerDropDown->set_fixed_position(ui::Rect(370, 126, 150, 20));
    m_aiMapTypeLabel->set_fixed_position(ui::Rect(158, 108, 200, 18));
    m_aiMapTypeDropDown->set_fixed_position(ui::Rect(158, 126, 200, 20));
    m_playersTabPlayerDropDown->set_fixed_position(ui::Rect(4, 2, 150, 24));
    m_playerCountLabel->set_fixed_position(ui::Rect(4, 30, 150, 20));
    m_playerCountDropDown->set_fixed_position(ui::Rect(4, 52, 150, 24));
    m_startingAgeLabel->set_fixed_position(ui::Rect(4, 78, 170, 22));
    m_startingAgeDropDown->set_fixed_position(ui::Rect(4, 100, 170, 24));
    // Three columns of two rows of a label and its field, the last column
    // one row only.
    int first = 0;
    for (int x = 200; x < 425; x += 75) {
        for (int row = 0, y = 22; y < 110; row++, y += 44) {
            if (x < 350 || row < 1) {
                (&m_foodLabel)[first + row]->set_fixed_position(ui::Rect(x, y - 20, 70, 20));
                (&m_foodEdit)[first + row]->set_fixed_position(ui::Rect(x, y, 70, 20));
            }
        }
        first += 2;
    }
    m_tribeNameLabel->set_fixed_position(ui::Rect(460, 2, 100, 20));
    m_tribeNameEdit->set_fixed_position(ui::Rect(460, 22, 125, 20));
    m_playerNameIdLabel->set_fixed_position(ui::Rect(460, 48, 150, 20));
    m_playerNameIdEdit->set_fixed_position(ui::Rect(460, 68, 125, 20));
    for (int i = 0, y = 22; y < 110; i++, y += 44) {
        (&m_playerTypeLabel)[i]->set_fixed_position(ui::Rect(640, y - 20, 150, 20));
        (&m_playerTypeDropDown)[i]->set_fixed_position(ui::Rect(640, y, 150, 24));
    }
    m_personalityLabel->set_fixed_position(ui::Rect(460, 92, 200, 18));
    m_personalityDropDown->set_fixed_position(ui::Rect(460, 110, 330, 24));
    m_colorLabel->set_fixed_position(ui::Rect(200, 92, 150, 20));
    m_colorDropDown->set_fixed_position(ui::Rect(200, 110, 150, 24));
    m_basePriorityLabel->set_fixed_position(ui::Rect(350, 46, 110, 20));
    m_basePriorityEdit->set_fixed_position(ui::Rect(350, 66, 30, 20));
    m_selectedObjectPanel->set_positioning(PanelPosition(0x90, 3, 3, 3, 3, 150, 150, 105, 105, NULL, NULL, NULL, NULL));
    m_unitsPlayerDropDown->set_fixed_position(ui::Rect(4, 4, 150, 24));
    m_garrisonList->set_fixed_position(ui::Rect(160, 22, 230, 90));
    m_garrisonTitle->set_fixed_position(ui::Rect(160, 2, 230, 22));
    m_garrisonDeleteButton->set_fixed_position(ui::Rect(160, 117, 20, 20));
    m_garrisonDeleteLabel->set_fixed_position(ui::Rect(180, 117, 210, 22));
    unk_0x524->set_fixed_position(ui::Rect(320, 14, 30, 30));
    unk_0x528->set_fixed_position(ui::Rect(351, 14, 30, 30));
    unk_0x52c->set_fixed_position(ui::Rect(382, 14, 30, 30));
    unk_0x530->set_fixed_position(ui::Rect(320, 45, 30, 30));
    unk_0x534->set_fixed_position(ui::Rect(351, 45, 30, 30));
    unk_0x538->set_fixed_position(ui::Rect(382, 45, 30, 30));
    unk_0x53c->set_fixed_position(ui::Rect(320, 76, 30, 30));
    unk_0x540->set_fixed_position(ui::Rect(351, 76, 30, 30));
    unk_0x544->set_fixed_position(ui::Rect(382, 76, 30, 30));
    m_placeButton->set_fixed_position(ui::Rect(400, 4, 25, 25));
    m_deleteUnitButton->set_fixed_position(ui::Rect(400, 29, 25, 25));
    m_moveButton->set_fixed_position(ui::Rect(400, 54, 25, 25));
    m_rotateButton->set_fixed_position(ui::Rect(400, 79, 25, 25));
    m_selectButton->set_fixed_position(ui::Rect(400, 104, 25, 25));
    m_placeLabel->set_fixed_position(ui::Rect(425, 4, 150, 22));
    m_deleteUnitLabel->set_fixed_position(ui::Rect(425, 29, 150, 22));
    m_moveLabel->set_fixed_position(ui::Rect(425, 54, 150, 22));
    m_rotateLabel->set_fixed_position(ui::Rect(425, 79, 150, 22));
    m_selectLabel->set_fixed_position(ui::Rect(425, 104, 150, 22));
    m_victoryConditionTitle->set_fixed_position(ui::Rect(14, 0, 180, 18));
    m_standardVictoryButton->set_fixed_position(ui::Rect(14, 18, 20, 18));
    m_conquestVictoryButton->set_fixed_position(ui::Rect(14, 38, 20, 18));
    m_scoreVictoryButton->set_fixed_position(ui::Rect(14, 58, 20, 18));
    m_timeLimitVictoryButton->set_fixed_position(ui::Rect(14, 78, 20, 18));
    m_customVictoryButton->set_fixed_position(ui::Rect(14, 98, 20, 18));
    m_standardVictoryLabel->set_fixed_position(ui::Rect(34, 18, 150, 18));
    m_conquestVictoryLabel->set_fixed_position(ui::Rect(34, 38, 150, 18));
    m_scoreVictoryLabel->set_fixed_position(ui::Rect(34, 58, 150, 18));
    m_timeLimitVictoryLabel->set_fixed_position(ui::Rect(34, 78, 150, 18));
    m_customVictoryLabel->set_fixed_position(ui::Rect(34, 98, 150, 18));
    m_scoreLabel->set_fixed_position(ui::Rect(190, 18, 130, 18));
    m_scoreDropDown->set_fixed_position(ui::Rect(190, 40, 130, 22));
    m_timeLimitLabel->set_fixed_position(ui::Rect(190, 18, 220, 18));
    m_timeLimitDropDown->set_fixed_position(ui::Rect(190, 40, 220, 22));
    m_conquestCheckBox->set_fixed_position(ui::Rect(190, 18, 20, 18));
    m_explorationCheckBox->set_fixed_position(ui::Rect(190, 38, 20, 18));
    m_relicsCheckBox->set_fixed_position(ui::Rect(190, 58, 20, 18));
    m_conquestConditionLabel->set_fixed_position(ui::Rect(210, 18, 150, 18));
    m_explorationConditionLabel->set_fixed_position(ui::Rect(210, 38, 150, 18));
    m_relicsConditionLabel->set_fixed_position(ui::Rect(210, 58, 150, 18));
    m_victoryQuantityLabel->set_fixed_position(ui::Rect(370, 0, 120, 18));
    m_explorationEdit->set_fixed_position(ui::Rect(370, 38, 50, 18));
    m_relicsEdit->set_fixed_position(ui::Rect(370, 58, 50, 18));
    m_anyOneButton->set_fixed_position(ui::Rect(430, 18, 20, 18));
    m_allButton->set_fixed_position(ui::Rect(430, 38, 20, 18));
    m_anyOneLabel->set_fixed_position(ui::Rect(450, 18, 120, 18));
    m_allLabel->set_fixed_position(ui::Rect(450, 38, 120, 18));
    for (int i = 0, y = 8; y < 140; i++, y += 22) {
        (&m_instructionsButton)[i]->set_fixed_position(ui::Rect(4, y, 30, 22));
        (&m_instructionsLabel)[i]->set_fixed_position(ui::Rect(36, y, 200, 22));
    }
    m_messageEdit->set_positioning(PanelPosition(0x50, 240, 24, 40, 4, 0, 0, 0, 0, NULL, NULL, NULL, NULL));
    m_messageStringIdLabel->set_fixed_position(ui::Rect(330, 2, 150, 20));
    m_messageStringIdEdit->set_fixed_position(ui::Rect(240, 2, 90, 20));
    for (int i = 0, y = 22; y < 154; i++, y += 44) {
        (&m_pregameCinematicLabel)[i]->set_fixed_position(ui::Rect(4, y - 18, 220, 18));
        (&m_pregameCinematicDropDown)[i]->set_fixed_position(ui::Rect(4, y, 220, 24));
    }
    m_instructionMapLabel->set_fixed_position(ui::Rect(250, 4, 220, 18));
    m_instructionMapDropDown->set_fixed_position(ui::Rect(250, 22, 220, 24));
    m_optionsPlayerDropDown->set_fixed_position(ui::Rect(4, 2, 150, 24));
    m_fullTechTreeCheckBox->set_fixed_position(ui::Rect(4, 30, 20, 20));
    m_fullTechTreeLabel->set_fixed_position(ui::Rect(24, 30, 150, 20));
    m_testingDifficultyLabel->set_fixed_position(ui::Rect(4, 53, 150, 20));
    m_testingDifficultyDropDown->set_fixed_position(ui::Rect(4, 71, 150, 24));
    m_setViewButton->set_fixed_position(ui::Rect(4, 103, 150, 22));
    m_goToViewButton->set_fixed_position(ui::Rect(4, 125, 150, 22));
    m_disableBuildingsButton->set_fixed_position(ui::Rect(260, 2, 20, 20));
    m_disableKindLabels[0]->set_fixed_position(ui::Rect(280, 2, 150, 20));
    m_disableUnitsButton->set_fixed_position(ui::Rect(440, 2, 20, 20));
    m_disableKindLabels[1]->set_fixed_position(ui::Rect(460, 2, 150, 20));
    m_disableTechsButton->set_fixed_position(ui::Rect(610, 2, 20, 20));
    m_disableKindLabels[2]->set_fixed_position(ui::Rect(630, 2, 150, 20));
    m_disabledListLabel->set_fixed_position(ui::Rect(260, 30, 240, 20));
    m_fullListLabel->set_fixed_position(ui::Rect(550, 30, 240, 20));
    m_disabledList->set_fixed_position(ui::Rect(260, 50, 240, 98));
    m_fullList->set_fixed_position(ui::Rect(550, 50, 240, 98));
    m_disableButton->set_fixed_position(ui::Rect(510, 50, 30, 20));
    m_enableButton->set_fixed_position(ui::Rect(510, 75, 30, 20));
    m_disableAllButton->set_fixed_position(ui::Rect(510, 100, 30, 20));
    m_enableAllButton->set_fixed_position(ui::Rect(510, 125, 30, 20));
    m_diplomacyPlayerDropDown->set_fixed_position(ui::Rect(4, 4, 150, 24));
    m_lockTeamsCheckBox->set_fixed_position(ui::Rect(160, 6, 26, 18));
    m_lockTeamsLabel->set_fixed_position(ui::Rect(188, 6, 172, 18));
    m_playersChooseTeamsCheckBox->set_fixed_position(ui::Rect(300, 6, 26, 18));
    m_playersChooseTeamsLabel->set_fixed_position(ui::Rect(328, 6, 192, 18));
    m_randomStartPointsCheckBox->set_fixed_position(ui::Rect(480, 6, 26, 18));
    m_randomStartPointsLabel->set_fixed_position(ui::Rect(508, 6, 172, 18));
    // A column for each of the eight players.
    for (int i = 0, x = 300; x < 548; i++, x += 31) {
        (&m_player1NumberText)[i]->set_fixed_position(ui::Rect(x, 28, 30, 22));
        (&m_player1AllyButton)[3 * i]->set_fixed_position(ui::Rect(x, 52, 26, 18));
        (&m_player1AllyButton)[3 * i + 1]->set_fixed_position(ui::Rect(x, 72, 26, 18));
        (&m_player1AllyButton)[3 * i + 2]->set_fixed_position(ui::Rect(x, 92, 26, 18));
        (&m_player1AlliedVictoryCheckBox)[i]->set_fixed_position(ui::Rect(x, 108, 26, 18));
    }
    m_allyLabel->set_fixed_position(ui::Rect(2, 52, 175, 22));
    m_neutralLabel->set_fixed_position(ui::Rect(2, 72, 175, 22));
    m_enemyLabel->set_fixed_position(ui::Rect(2, 92, 175, 22));
    m_alliedVictoryLabel->set_fixed_position(ui::Rect(2, 112, 175, 22));
    m_maxTeamsLabel->set_fixed_position(ui::Rect(2, 132, 150, 20));
    m_maxTeamsDropDown->set_fixed_position(ui::Rect(300, 128, 150, 22));
    m_triggerNameLabel->set_fixed_position(ui::Rect(2, 4, 175, 22));
    m_triggerNameEdit->set_fixed_position(ui::Rect(2, 26, 175, 22));
    m_descriptionStringIdLabel->set_fixed_position(ui::Rect(2, 48, 175, 22));
    m_descriptionStringIdEdit->set_fixed_position(ui::Rect(2, 70, 175, 22));
    m_descriptionOrderLabel->set_fixed_position(ui::Rect(2, 92, 175, 22));
    m_descriptionOrderEdit->set_fixed_position(ui::Rect(2, 114, 175, 22));
    m_triggerDescriptionLabel->set_fixed_position(ui::Rect(180, 2, 200, 22));
    m_triggerDescriptionEdit->set_fixed_position(ui::Rect(180, 24, 200, 100));
    m_objectiveLabel->set_fixed_position(ui::Rect(390, 4, 180, 22));
    m_objectiveYesButton->set_fixed_position(ui::Rect(390, 26, 60, 22));
    m_objectiveNoButton->set_fixed_position(ui::Rect(450, 26, 60, 22));
    m_triggerStateLabel->set_fixed_position(ui::Rect(390, 48, 180, 22));
    m_triggerOnButton->set_fixed_position(ui::Rect(390, 70, 60, 22));
    m_triggerOffButton->set_fixed_position(ui::Rect(450, 70, 60, 22));
    m_triggerLoopingLabel->set_fixed_position(ui::Rect(390, 92, 180, 22));
    m_loopingYesButton->set_fixed_position(ui::Rect(390, 114, 60, 22));
    m_loopingNoButton->set_fixed_position(ui::Rect(450, 114, 60, 22));
    m_conditionTypeLabel->set_fixed_position(ui::Rect(4, 2, 200, 20));
    m_conditionTypeDropDown->set_fixed_position(ui::Rect(4, 22, 200, 24));
    m_effectTypeLabel->set_fixed_position(ui::Rect(4, 2, 200, 20));
    m_effectTypeDropDown->set_fixed_position(ui::Rect(4, 22, 200, 24));
    m_soundFileLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_soundFileDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_wavFileDropDown->set_fixed_position(ui::Rect(4, 80, 200, 20));
    m_objectListTypeLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_objectListTypeDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_attributeLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_attributeDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_technologyLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_technologyDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_aiTriggerLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_aiTriggerDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_aiSignalLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_aiSignalDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_triggerChoiceLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_triggerChoiceDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_tributeLabel->set_fixed_position(ui::Rect(4, 60, 200, 20));
    m_tributeDropDown->set_fixed_position(ui::Rect(4, 80, 200, 24));
    m_soundIdLabel->set_fixed_position(ui::Rect(4, 103, 150, 20));
    m_soundIdEdit->set_fixed_position(ui::Rect(4, 123, 90, 24));
    m_objectListLabel->set_fixed_position(ui::Rect(4, 103, 200, 20));
    m_objectListDropDown->set_fixed_position(ui::Rect(4, 123, 200, 24));
    m_sourcePlayerLabel->set_fixed_position(ui::Rect(230, 2, 150, 20));
    m_sourcePlayerDropDown->set_fixed_position(ui::Rect(230, 22, 150, 24));
    m_difficultyLevelLabel->set_fixed_position(ui::Rect(230, 2, 150, 20));
    m_difficultyLevelDropDown->set_fixed_position(ui::Rect(230, 22, 150, 24));
    m_effectMessageIdLabel->set_fixed_position(ui::Rect(230, 65, 100, 20));
    m_effectMessageIdEdit->set_fixed_position(ui::Rect(230, 85, 100, 20));
    m_effectMessageLabel->set_fixed_position(ui::Rect(336, 65, 150, 20));
    m_effectMessageEdit->set_fixed_position(ui::Rect(336, 85, 330, 60));
    m_objectGroupLabel->set_fixed_position(ui::Rect(230, 60, 150, 20));
    m_objectGroupDropDown->set_fixed_position(ui::Rect(230, 80, 150, 24));
    m_objectTypeLabel->set_fixed_position(ui::Rect(230, 103, 150, 20));
    m_objectTypeDropDown->set_fixed_position(ui::Rect(230, 123, 150, 24));
    m_timerLabel->set_fixed_position(ui::Rect(420, 2, 150, 20));
    m_timerEdit->set_fixed_position(ui::Rect(420, 22, 90, 20));
    m_setObjectButton->set_fixed_position(ui::Rect(420, 2, 130, 18));
    m_goToObjectButton->set_fixed_position(ui::Rect(420, 20, 130, 18));
    m_setObjectsButton->set_fixed_position(ui::Rect(420, 2, 130, 18));
    m_goToObjectsButton->set_fixed_position(ui::Rect(420, 20, 130, 18));
    m_diplomacyStateLabel->set_fixed_position(ui::Rect(410, 2, 150, 20));
    m_diplomacyStateDropDown->set_fixed_position(ui::Rect(410, 22, 150, 20));
    m_setNextObjectButton->set_fixed_position(ui::Rect(420, 40, 130, 18));
    m_goToNextObjectButton->set_fixed_position(ui::Rect(420, 58, 130, 18));
    m_setAreaButton->set_fixed_position(ui::Rect(420, 40, 130, 18));
    m_goToAreaButton->set_fixed_position(ui::Rect(420, 58, 130, 18));
    m_inverseConditionLabel->set_fixed_position(ui::Rect(445, 80, 200, 20));
    m_inverseConditionCheckBox->set_fixed_position(ui::Rect(420, 80, 26, 18));
    m_attackStanceLabel->set_fixed_position(ui::Rect(420, 103, 150, 20));
    m_attackStanceDropDown->set_fixed_position(ui::Rect(420, 123, 150, 24));
    m_setLocationButton->set_fixed_position(ui::Rect(420, 86, 130, 18));
    m_goToLocationButton->set_fixed_position(ui::Rect(420, 104, 130, 18));
    m_quantityLabel->set_fixed_position(ui::Rect(420, 103, 150, 20));
    m_quantityEdit->set_fixed_position(ui::Rect(420, 123, 90, 20));
    m_panelNumberLabel->set_fixed_position(ui::Rect(510, 2, 90, 20));
    m_panelNumberEdit->set_fixed_position(ui::Rect(510, 22, 40, 20));
    m_targetPlayerLabel->set_fixed_position(ui::Rect(570, 2, 150, 20));
    m_targetPlayerDropDown->set_fixed_position(ui::Rect(570, 22, 150, 24));
}

// 0x678890
// The diplomacy tab's choices kept for a player when it is left: its stance
// toward each of the eight (the button pressed), its allied victory (also
// its world player's +0xf8), the teams locked, +0x4a41 and +0x4a42.
void TRIBE_Screen_Sed::applyDiplomacyTab(int player)
{
    if ((unsigned int)player == g_nullScenarioPlayerIndex.m_value || (unsigned int)player >= 8)
        return;
    for (int i = 0; i < 8; i++) {
        if ((&m_player1AllyButton)[3 * i]->m_state == 1)
            getScenario()->setDiplomacy(player, i, 0);
        else if ((&m_player1AllyButton)[3 * i + 1]->m_state == 1)
            getScenario()->setDiplomacy(player, i, 1);
        else if ((&m_player1AllyButton)[3 * i + 2]->m_state == 1)
            getScenario()->setDiplomacy(player, i, 3);
    }
    int alliedVictory = (&m_player1AlliedVictoryCheckBox)[player]->m_state;
    getScenario()->setAlliedVictory(player, alliedVictory);
    getWorld()->m_players[player + 1]->setAlliedVictory((unsigned char)alliedVictory);
    getScenario()->m_teamsLocked = m_lockTeamsCheckBox->m_state != 0;
    getScenario()->m_playersChooseTeams = m_playersChooseTeamsCheckBox->m_state != 0;
    getScenario()->m_randomStartPoints = m_randomStartPointsCheckBox->m_state != 0;
}

// 0x6789b0
// The victory tab's choices kept when it is left: the kind of victory of
// the standard choice (+0x318: 1 to 6, 5 a custom one) and its score and
// time, then again of the custom tab's radio buttons; whether all its
// conditions must be met, conquest, the exploration (1 to 100 %) and the
// relics, each 0 when its check box is off.
void TRIBE_Screen_Sed::applyVictoryTab()
{
    int type;
    switch (m_victoryKind) {
    case 1:
        type = 0;
        break;
    case 2:
        type = 1;
        break;
    case 3:
        type = 2;
        break;
    case 4:
        type = 3;
        break;
    default:
        type = 4;
        break;
    case 6:
        type = 5;
        break;
    }
    getScenario()->setVictoryType(type);
    getScenario()->setVictoryScore(m_scoreDropDown->GetChoiceValue());
    getScenario()->setVictoryTime(m_timeLimitDropDown->GetChoiceValue());
    if (m_standardVictoryButton->m_state != 0)
        getScenario()->setVictoryType(0);
    else if (m_conquestVictoryButton->m_state != 0)
        getScenario()->setVictoryType(1);
    else if (m_scoreVictoryButton->m_state != 0)
        getScenario()->setVictoryType(2);
    else {
        short custom = m_timeLimitVictoryButton->m_state;
        getScenario()->setVictoryType(custom != 0 ? 3 : 4);
    }
    getScenario()->setVictoryScore(m_scoreDropDown->GetChoiceValue());
    getScenario()->setVictoryTime(m_timeLimitDropDown->GetChoiceValue());
    short all = m_allButton->m_state;
    getScenario()->setVictoryAll(all != 0);
    short conquest = m_conquestCheckBox->m_state;
    getScenario()->setVictoryConquest(conquest != 0);
    int exploration = atoi(static_cast<EditPanel *>(m_explorationEdit)->currentText());
    if (m_explorationCheckBox->m_state == 0)
        exploration = 0;
    else if (exploration < 1)
        exploration = 1;
    else if (exploration > 100)
        exploration = 100;
    getScenario()->setVictoryExploration(exploration);
    int relics = atoi(static_cast<EditPanel *>(m_relicsEdit)->currentText());
    short relicsOn = m_relicsCheckBox->m_state;
    getScenario()->setVictoryRelics(relicsOn != 0 ? relics : 0);
}

// 0x67b6b0
// A field made the first of its parent's chain of focus, and each parent the
// first of its own up to the screen (the triggers' fields, as they are
// shown). The executable takes the panel in ecx and pops nothing: a
// function of this file's own, __fastcall.
static void __fastcall FUN_0067b6b0(Panel *panel)
{
    for (Panel *parent = panel->m_parent; parent != NULL; parent = parent->m_parent) {
        parent->push_focus(panel);
        panel = parent;
    }
}

// 0x678bd0
// A string id field's number (not empty, not 0) looked up in the game's
// strings: its text put in the text field, or, when the id has none, the id
// field emptied (as the executable does: not the text field).
void showStringIdText(EditPanel *idField, EditPanel *textField)
{
    if (idField != NULL && textField != NULL) {
        const char *number = idField->getTextNow();
        if (strcmp(number, "") != 0) {
            int id = atoi(number);
            if (id != 0) {
                const char *text = g_game->getStringText(id);
                if (strcmp(text, "") == 0)
                    idField->setText("");
                else
                    textField->setText(text);
            }
        }
    }
}

// 0x67b6d0
// While the map's copy is pasted (the game's mode 0x16) with No Change
// Player off: the copy's buildings and units (classes 80 and 70 of the
// player's masters) given to a player, 1 to the number of players; 0.
int TRIBE_Screen_Sed::setMapCopyPlayer(int player)
{
    if (g_game->game_mode == 0x16 && m_changePlayerButton->m_state == 1) {
        int count = m_playerCountDropDown->GetChoice() + 1;
        if (player >= 1 && player <= count && getWorld()->m_map != NULL &&
            getWorld()->m_map->m_mapCopyData != NULL) {
            for (int i = 0; i < getWorld()->m_map->m_mapCopyData->m_objectCount; i++) {
                RGE_Master_Static_Object *master =
                    getWorld()->m_players[player]
                        ->m_masterObjects[getWorld()->m_map->m_mapCopyData->m_objects[i].m_master];
                if (master != NULL && (master->m_masterType == 80 || master->m_masterType == 70))
                    getWorld()->m_map->m_mapCopyData->m_objects[i].m_player = player;
            }
        }
    }
    return 0;
}

// 0x67b820
// The menu's Edit Scenario: a changed scenario asks whether to save it
// first ("OpenSaveDialog", answered in action), else the open screen of
// the scenarios, which deletes this screen when one is chosen.
void TRIBE_Screen_Sed::editScenario()
{
    if (isChanged())
        popupYesNoCancelDialog(0x2447, "OpenSaveDialog");
    else
        FUN_006ffdc0(reinterpret_cast<int>(this));
}

// 0x67b850, 0x44a090 (lambda)
// The yes of a New or Open dialog of the menu: a scenario of no name yet
// takes the default one, then it is saved (nothing runs after).
void TRIBE_Screen_Sed::saveBeforeNewOrOpen()
{
    String name = getWorld()->m_scenario.pointer->m_scenarioName;
    if (name.Length() == 0)
        getWorld()->m_scenario.pointer->m_scenarioName = getDefaultScenarioPath().getFileName();
    saveScenario([] {});
}

// 0x67b960
// The menu's Quit to Main Menu: the game's options given the testing
// difficulty; a changed scenario asks whether to save it first (text 9287,
// "QuitSaveDialog", answered in action), else the main menu comes back.
void TRIBE_Screen_Sed::quitToMainMenu()
{
    g_game->getGameOptions().pointer->mrefDifficulty = m_savedDifficulty;
    if (isChanged())
        popupYesNoCancelDialog(0x2447, "QuitSaveDialog");
    else
        g_screenStack->show<MainMenuScreen>();
}

// 0x67ba30, 0x67b640 (lambda)
// The menu's Save (and the save question's yes): the victory tab's
// fields applied, the scenario's victory conditions given to the world;
// a scenario without players, or without a human player, is refused with
// a message (the menu dialog deleted first). A scenario of no name yet
// goes to Save As; one with a name is written under it, in the scenarios'
// storage point, under the status text 1104 (Game::saveScenario's, spelled
// out here). After a save the scenario counts as unchanged, then `then`
// runs; the default name's file leaves the flag as the save sets it. A
// failure is shown with text 2403 above it.
// 0.892, the frame only, after two attempts: the calls, their arguments,
// the tests and the stores match in order (the success's early return
// gives its own clean-up, as the executable's); the executable places the
// locals in another order (the lambda at -0x8c, the String at -0x98) and
// builds the second format argument's slot before the text's null test.
void TRIBE_Screen_Sed::saveScenario(std::function<void()> then)
{
    std::function<void()> saved = [this, then]() {
        m_isChanged = false;
        then();
    };
    showTab(11);
    getScenario()->applyVictoryConditions(getWorld(), 1);
    if (getScenario()->getActivePlayerCount().m_value < 1) {
        g_panelSystem->deletePanel("Scenario Menu Dialog");
        popupOKDialog(localizedText(0x2742), NULL, std::function<void()>());
    } else if (getScenario()->getHumanPlayerCount() < 1) {
        g_panelSystem->deletePanel("Scenario Menu Dialog");
        popupOKDialog(localizedText(0x2743), NULL, std::function<void()>());
    } else {
        const char *name = getWorld()->m_scenario.pointer->m_scenarioName.cString();
        if (*name == '\0') {
            saveScenarioAs(saved);
        } else {
            StatusMessage status(localizedText(0x450), NULL);
            Result result = getWorld()->saveScenario(FilePath(StoragePoint::SCENARIO, String(name)));
            result.inspected = true;
            if (result.failure) {
                popupOKDialog(String("%s\n%s", localizedText(0x963), result.description().c_str()).cString(), NULL,
                              std::function<void()>());
            } else {
                if (strcmp(name, getDefaultScenarioPath().m_fileName.cString()) != 0)
                    m_isChanged = false;
                saved();
                return;
            }
        }
    }
}

// 0x67bee0, 0x67b630 (lambda), 0x67b360 (lambda)
// Save As: the victory conditions applied as Save's are, the same two
// refusals (without deleting the menu dialog), else the save screen of
// the scenarios' kind pushed and the menu dialog deleted. A name saved
// under becomes the scenario's when the save succeeds; a failure is shown.
// `then` is not run (the executable only destroys it).
void TRIBE_Screen_Sed::saveScenarioAs(std::function<void()> then)
{
    showTab(11);
    getScenario()->applyVictoryConditions(getWorld(), 1);
    if (getScenario()->getActivePlayerCount().m_value < 1) {
        popupOKDialog(localizedText(0x2742), NULL, std::function<void()>());
    } else if (getScenario()->getHumanPlayerCount() < 1) {
        popupOKDialog(localizedText(0x2743), NULL, std::function<void()>());
    } else {
        g_screenStack->push(new SaveFileScreen(ref_ptr<GameFileType>(g_scenarioFileType.pointer),
                                               ref_ptr<const GameFileInfo>(), [this](const String &name) {
                                                   Result result =
                                                       g_game->saveScenario(FilePath(StoragePoint::SCENARIO, name));
                                                   if (name.Length() > 0 && result)
                                                       getWorld()->m_scenario.pointer->m_scenarioName = name;
                                                   if (!result)
                                                       popupOKDialog(result.description().c_str(), NULL,
                                                                     std::function<void()>());
                                               }));
        g_panelSystem->deletePanel("Scenario Menu Dialog");
    }
}

// 0x67c150
// 0.83, the frame only, after two attempts: the calls, their arguments, the
// tests and the stores match in order. The executable keeps the locals in
// other slots (its frame is 4 bytes smaller) and numbers the exception
// states differently; it reads the options' m_dlcOptions a second time
// after letting the old object go (a converting assignment of its ref_ptr
// that this build's ref_ptr has not), and pushes the age 3 straight to the
// shared call where this build passes a register.
Result TRIBE_Screen_Sed::loadOrCreateScenario(const char *file, const ref_ptr<ScenarioCreateOptions> &options,
                                              bool unused1, unsigned int seed, int unused2)
{
    m_isChanged = false;
    ref_ptr<const DlcOptions> dlcOptions;
    ref_ptr<GameOptions> gameOptions;
    if (file == NULL || *file == '\0') {
        // A new map: single player options of the new scenario's content.
        dlcOptions = options.pointer->m_dlcOptions.pointer;
        gameOptions = new GameOptions(0, dlcOptions, NULL);
        gameOptions.pointer->setScenarioEditorDefaults();
    } else {
        // The scenario's file, in the scenarios' folder: its content and the
        // options of a game of it at the fourth difficulty.
        ref_ptr<RefCounted> scenario;
        RESULT_CHECK(g_scenarioFileType.pointer->readScenario(&scenario, FilePath(StoragePoint::SCENARIO, String(file))));
        ScenarioServer *server = static_cast<ScenarioServer *>(scenario.pointer);
        dlcOptions = server->getDlcOptions();
        gameOptions = server->createGameOptions(g_difficulties[3], false);
    }
    gameOptions.pointer->makeValid();
    std::shared_ptr<GameScope> scope = std::make_shared<GameScope>(CommHandler::get(), gameOptions);
    RESULT_CHECK(g_game->createWorld(true));
    NewGameScope newGame;
    RESULT_CHECK(getWorld()->loadOrCreateScenarioEditorScenario(gameOptions, seed, 0));
    bool fromFile = file == NULL ? false : *file != '\0';
    for (int i = 0; i < (int)getWorld()->m_players.size(); i++) {
        int age;
        if (fromFile == true) {
            // The scenario's place of the player (Gaia's is none).
            ScenarioPlayerIndexNoGaia place = i == 0 ? g_gaiaScenarioPlayerIndex : ScenarioPlayerIndexNoGaia(i - 1);
            int civilization = getScenario()->getPlayerCivilization(place);
            if (civilization < 0 || civilization > (int)getWorld()->m_masterPlayers.size())
                civilization = 1;
            setPlayerCivilization(i, civilization);
            age = getScenario()->getPlayerStartingAge(place.m_value);
        } else {
            setPlayerCivilization(i, getWorld()->m_players[i]->m_civilization.pointer->m_id);
            age = 3;
        }
        setPlayerStartingAge(i, age);
    }
    if (m_playerCountDropDown != NULL) {
        // The list of players shows the last one the scenario has.
        for (unsigned int i = 0; i < 8; i++) {
            if (!getScenario()->isPlayerActive(ScenarioPlayerIndexNoGaia(i))) {
                if (i - 1 <= 6)
                    m_playerCountDropDown->SetChoice(i - 1);
                break;
            }
        }
        refreshPlayerLists();
    }
    m_gameScope = scope;
    return Result();
}

// 0x67c850
FilePath TRIBE_Screen_Sed::getDefaultScenarioPath()
{
    return FilePath(StoragePoint::SCENARIO,
                    String("default%d%s",
                           g_playerProfileManager->m_profiles.pointer
                               ->m_profiles[g_playerProfileManager->m_profiles.pointer->m_current]
                               .pointer->mUniqueId,
                           g_scenarioFileType.pointer->getDefaultExtension()->m_extension.cString()));
}

// 0x67cb60
bool TRIBE_Screen_Sed::isChanged()
{
    return m_isChanged;
}

// 0x67cb70
// The game in its mode of the scenario editor (4) when the screen comes to
// the front.
void TRIBE_Screen_Sed::on_focus(unsigned char focused)
{
    ScreenPanel::on_focus(focused);
    if (focused)
        g_game->setProgramMode(4);
}

// 0x67cba0
// The options' tab's two lists filled for a kind (1 buildings, 2 units,
// 3 technologies) and a player: the full list (+0x69c) with the viewed
// player's tech tree's entries of that kind its civilization has, the
// disabled list (+0x694) with the player's disabled ones; each line the
// entry's name (its string, else its name in the data; a disabled building
// or unit the viewed player has no master of keeps an empty name) and id.
// 0 without a tech tree, else 1. TODO(decomp): the viewed player is asked
// for twice where its civilization or tech tree is read, the first answer
// unused; kept.
int TRIBE_Screen_Sed::fillDisabledLists(int list, int player)
{
    if (getViewedPlayer()->m_techTreeHelp == NULL)
        return 0;
    m_fullList->remove_all_lines();
    m_disabledList->remove_all_lines();
    char name[50];
    switch (list) {
    case 1:
        for (int i = 0; i < getViewedPlayer()->m_techTreeHelp->m_buildingCount; i++) {
            int id = getViewedPlayer()->m_techTreeHelp->m_buildings[i].id;
            if (id < 0)
                continue;
            getViewedPlayer();
            RGE_Master_Player *civilization =
                getWorld()->m_masterPlayers[getViewedPlayer()->m_civilization.pointer->m_id];
            if (civilization == NULL || civilization->m_masterObjects[id] == NULL)
                continue;
            get_string(civilization->m_masterObjects[id]->m_nameStringId, name, 50);
            if (name[0] == '\0')
                strcpy_s(name, civilization->m_masterObjects[id]->m_name.cString());
            m_fullList->add_line(name, id, std::vector<TextFontChange>());
        }
        for (int i = 0; i < getScenario()->m_disabledBuildingCounts[player]; i++) {
            int id = getScenario()->getDisabledBuilding(player, i);
            if (id < 0)
                continue;
            getViewedPlayer();
            RGE_Master_Player *civilization =
                getWorld()->m_masterPlayers[getViewedPlayer()->m_civilization.pointer->m_id];
            if (civilization == NULL || civilization->m_masterObjects[id] == NULL)
                continue;
            get_string(civilization->m_masterObjects[id]->m_nameStringId, name, 50);
            if (name[0] == '\0' && getViewedPlayer()->m_masterObjects[id] != NULL)
                strcpy_s(name, civilization->m_masterObjects[id]->m_name.cString());
            m_disabledList->add_line(name, id, std::vector<TextFontChange>());
        }
        break;
    case 2:
        for (int i = 0; i < getViewedPlayer()->m_techTreeHelp->m_unitCount; i++) {
            int id = getViewedPlayer()->m_techTreeHelp->m_units[i].id;
            if (id < 0)
                continue;
            getViewedPlayer();
            RGE_Master_Player *civilization =
                getWorld()->m_masterPlayers[getViewedPlayer()->m_civilization.pointer->m_id];
            if (civilization == NULL || civilization->m_masterObjects[id] == NULL)
                continue;
            get_string(civilization->m_masterObjects[id]->m_nameStringId, name, 50);
            if (name[0] == '\0')
                strcpy_s(name, civilization->m_masterObjects[id]->m_name.cString());
            m_fullList->add_line(name, id, std::vector<TextFontChange>());
        }
        for (int i = 0; i < getScenario()->m_disabledUnitCounts[player]; i++) {
            int id = getScenario()->getDisabledUnit(player, i);
            if (id < 0)
                continue;
            getViewedPlayer();
            RGE_Master_Player *civilization =
                getWorld()->m_masterPlayers[getViewedPlayer()->m_civilization.pointer->m_id];
            if (civilization == NULL || civilization->m_masterObjects[id] == NULL)
                continue;
            get_string(civilization->m_masterObjects[id]->m_nameStringId, name, 50);
            if (name[0] == '\0' && getViewedPlayer()->m_masterObjects[id] != NULL)
                strcpy_s(name, civilization->m_masterObjects[id]->m_name.cString());
            m_disabledList->add_line(name, id, std::vector<TextFontChange>());
        }
        break;
    case 3:
        for (int i = 0; i < getViewedPlayer()->m_techTreeHelp->m_researchCount; i++) {
            int id = getViewedPlayer()->m_techTreeHelp->m_researches[i].id;
            getViewedPlayer();
            get_string(getViewedPlayer()->m_techTree->getNameId((short)id), name, 50);
            if (name[0] == '\0') {
                getViewedPlayer();
                strcpy_s(name, getViewedPlayer()->m_techTree->getName((short)id));
            }
            m_fullList->add_line(name, id, std::vector<TextFontChange>());
        }
        for (int i = 0; i < getScenario()->m_disabledTechCounts[player]; i++) {
            int id = getScenario()->getDisabledTech(player, i);
            if (id < 0)
                continue;
            getViewedPlayer();
            get_string(getViewedPlayer()->m_techTree->getNameId((short)id), name, 50);
            if (name[0] == '\0') {
                getViewedPlayer();
                strcpy_s(name, getViewedPlayer()->m_techTree->getName((short)id));
            }
            m_disabledList->add_line(name, id, std::vector<TextFontChange>());
        }
        break;
    }
    return 1;
}

// 0x67d220
// A player's disabled list (1 buildings, 2 units, 3 techs) taken from the
// options' list of disabled ones (+0x694): emptied, then each line's value
// added; 1.
int TRIBE_Screen_Sed::applyDisabledList(int list, int player)
{
    if (list == 1) {
        getScenario()->clearDisabledBuildings(player);
        for (int i = 0; i < static_cast<int>(m_disabledList->m_lines.size()); i++)
            getScenario()->addDisabledBuilding(player, m_disabledList->get_line_value(i));
    } else if (list == 2) {
        getScenario()->clearDisabledUnits(player);
        for (int i = 0; i < static_cast<int>(m_disabledList->m_lines.size()); i++)
            getScenario()->addDisabledUnit(player, m_disabledList->get_line_value(i));
    } else if (list == 3) {
        getScenario()->clearDisabledTechs(player);
        for (int i = 0; i < static_cast<int>(m_disabledList->m_lines.size()); i++)
            getScenario()->addDisabledTech(player, m_disabledList->get_line_value(i));
    }
    return 1;
}

// 0x67d390
int TRIBE_Screen_Sed::setPlayerStartingAge(int player, int age)
{
    if (player < 0 || player > (int)getWorld()->m_players.size())
        return 0;
    WorldPlayer *worldPlayer = getWorld()->m_players[player].get();
    if (worldPlayer == NULL)
        return 0;
    ScenarioPlayerIndexNoGaia place = player == 0 ? g_gaiaScenarioPlayerIndex : ScenarioPlayerIndexNoGaia(player - 1);
    int civilization = getScenario()->getPlayerCivilization(place);
    if (civilization < 0 || civilization > (int)getWorld()->m_masterPlayers.size())
        civilization = 1;
    RGE_Master_Player *master = getWorld()->m_masterPlayers[civilization];
    if (master == NULL)
        return 0;
    // Nothing to do when the player is in the age already (its attribute 6).
    switch (age) {
    case 2:
        if ((int)worldPlayer->m_attributes[6] == 0)
            return 0;
        break;
    case 3:
        if ((int)worldPlayer->m_attributes[6] == 1)
            return 0;
        break;
    case 4:
        if ((int)worldPlayer->m_attributes[6] == 2)
            return 0;
        break;
    case 5:
        if ((int)worldPlayer->m_attributes[6] == 3)
            return 0;
        break;
    case 6:
        if ((int)worldPlayer->m_attributes[6] == 4)
            return 0;
        break;
    }
    // The player's masters back to its civilization's, keeping those its own
    // hiding in the editor and base id (and the player's hiding for Gaia, of
    // the classes Gaia keeps).
    int count = master->m_masterObjectCount;
    for (int i = 0; i < count; i++) {
        RGE_Master_Static_Object *source = master->m_masterObjects[i];
        if (source == NULL)
            continue;
        if (worldPlayer->m_masterObjects[i] == NULL) {
            worldPlayer->m_masterObjects[i] = source->copy();
        } else {
            unsigned char hidden = worldPlayer->m_masterObjects[i]->m_hiddenInEditor;
            unsigned char sourceHidden = source->m_hiddenInEditor;
            short sourceBaseId = source->m_baseId;
            worldPlayer->m_masterObjects[i]->upgradeTo(source);
            source->m_hiddenInEditor = sourceHidden;
            source->m_baseId = sourceBaseId;
            if (BaseWorld::isClassKeptForGaia(source->m_objectClass) && worldPlayer->m_index == 0)
                worldPlayer->m_masterObjects[i]->m_hiddenInEditor = hidden;
        }
    }
    // Its technologies none, then the age's.
    worldPlayer->m_techTree->clearStates();
    switch (age) {
    case 2:
        worldPlayer->researchAgesUpTo(0x3a);
        break;
    case 3:
        worldPlayer->researchAgesUpTo(0x19);
        break;
    case 4:
        worldPlayer->researchAgesUpTo(0x17);
        break;
    case 5:
        worldPlayer->researchAgesUpTo(0x18);
        break;
    case 6:
        worldPlayer->researchAgesUpTo(0x27);
        break;
    }
    // Its objects follow their masters' new ones.
    for (int i = 0; i < worldPlayer->m_objects->m_count; i++) {
        RGE_Static_Object *object = worldPlayer->m_objects->m_list[i];
        unsigned char frame = object->m_frame;
        int id = object->m_master->m_id;
        object->m_master = worldPlayer->m_masterObjects[id];
        object->new_sprite(worldPlayer->m_masterObjects[id]->m_standingSprite);
        object->setFrame(frame);
    }
    return 1;
}

// 0x67d5e0
int TRIBE_Screen_Sed::setPlayerCivilization(int player, int civilization)
{
    if (civilization < 0 || civilization > (int)getWorld()->m_masterPlayers.size() || player < 0 ||
        player > (int)getWorld()->m_players.size())
        return 0;
    RGE_Master_Player *master = getWorld()->m_masterPlayers[civilization];
    if (master == NULL)
        return 0;
    WorldPlayer *worldPlayer = getWorld()->m_players[player].get();
    if (worldPlayer == NULL || worldPlayer->m_civilization.pointer->m_id == civilization)
        return 0;
    if (player != 0)
        worldPlayer->setCivilization(g_civilizations.Find(civilization));
    // The player's masters take on the civilization's; a master the player
    // lacks is a copy. The civilization's own keep their hiding in the
    // editor and base id, and the player's of the classes Gaia keeps keep
    // their hiding for Gaia.
    worldPlayer->m_culture = master->m_culture;
    int count = master->m_masterObjectCount;
    for (int i = 0; i < count; i++) {
        RGE_Master_Static_Object *source = master->m_masterObjects[i];
        if (source == NULL)
            continue;
        if (worldPlayer->m_masterObjects[i] == NULL) {
            worldPlayer->m_masterObjects[i] = source->copy();
        } else {
            unsigned char hidden = worldPlayer->m_masterObjects[i]->m_hiddenInEditor;
            unsigned char sourceHidden = source->m_hiddenInEditor;
            short sourceBaseId = source->m_baseId;
            worldPlayer->m_masterObjects[i]->upgradeTo(source);
            source->m_hiddenInEditor = sourceHidden;
            worldPlayer->m_masterObjects[i]->m_hiddenInEditor = sourceHidden;
            source->m_baseId = sourceBaseId;
            if (BaseWorld::isClassKeptForGaia(source->m_objectClass) && worldPlayer->m_index == 0)
                worldPlayer->m_masterObjects[i]->m_hiddenInEditor = hidden;
        }
    }
    // Its objects follow their masters' new ones.
    for (int i = 0; i < worldPlayer->m_objects->m_count; i++) {
        RGE_Static_Object *object = worldPlayer->m_objects->m_list[i];
        unsigned char frame = object->m_frame;
        int id = object->m_master->m_id;
        object->m_master = worldPlayer->m_masterObjects[id];
        object->new_sprite(worldPlayer->m_masterObjects[id]->m_standingSprite);
        object->setFrame(frame);
    }
    return 1;
}

// 0x67d7e0
// The scenario to test (the menu's Test): the victory tab's fields applied
// and the victory conditions given to the world, the same two refusals as
// Save's (an empty path); else the scenario written to the default name's
// file under the status text 1104, that file's path returned, or a failure
// shown with text 2403 above it (an empty path). TODO(decomp): the content's
// file extensions are copied and not used; kept.
FilePath TRIBE_Screen_Sed::saveTestScenario()
{
    showTab(11);
    getScenario()->applyVictoryConditions(getWorld(), 1);
    if (getScenario()->getActivePlayerCount().m_value < 1) {
        popupOKDialog(localizedText(0x2742), NULL, std::function<void()>());
        return FilePath();
    }
    if (getScenario()->getHumanPlayerCount() < 1) {
        popupOKDialog(localizedText(0x2743), NULL, std::function<void()>());
        return FilePath();
    }
    StatusMessage status(localizedText(0x450), NULL);
    DataSetFileExtensions extensions = getWorld()->m_dlcOptions.pointer->m_dataSet.pointer->m_extensions;
    FilePath path = getDefaultScenarioPath();
    Result result = getWorld()->saveScenario(path);
    if (!result) {
        std::string message = result.description();
        message.insert(0, "\n\n", 2);
        const char *text = localizedText(0x963);
        message.insert(0, text, strlen(text));
        popupOKDialog(message.c_str(), NULL, std::function<void()>());
        return FilePath();
    }
    return path;
}

// 0x67dc10
// A drop-down list of the content's units in a category, sorted (0x67ea60):
// the text 0x2775 first (of the value -1), then each unit whose master's
// name is in the string tables, with its package's icon, of the unit's
// number; the first line chosen.
// 0.917: the calls, tests and stores are the executable's in order; as in
// 0x67dea0, the executable keeps the content options' temporary with a flag
// and lays the frame out otherwise.
void TRIBE_Screen_Sed::fillObjectList(DropDownPanel *list, int category)
{
    list->ClearChoice();
    list->AddIconLine(NULL, localizedText(0x2775), -1);
    std::vector<ref_ptr<DlcPackageUnit>> units =
        ref_ptr<const DlcOptions>(getWorld()->getGameOptions()->mrefDlcOptions).pointer->getUnits();
    sortUnitsByName(&units);
    for (std::vector<ref_ptr<DlcPackageUnit>>::iterator it = units.begin(); it != units.end(); ++it) {
        if (!isUnitInCategory(category, it->pointer))
            continue;
        int id = it->pointer->m_unit->m_id;
        LocalizedString name(getViewedPlayer()->m_masterObjects[id]->m_nameStringId);
        if (name.m_id != -2) {
            _itoa_s(name.m_id, s_number, 100, 10);
            if (g_localization->GetStringInternal(s_number, NULL)) {
                ref_ptr<ui::Drawable> icon = it->pointer->m_package->GetIcon(0, 0);
                list->AddIconLine(icon.pointer, localizedText(name), it->pointer->m_unit->m_id);
            }
        }
    }
    list->SetChoice(0);
}

// 0x67dea0
// The units of the content in a category, sorted (0x67ea60), each whose
// master's name is in the string tables a line of its package's icon and
// that name, of the unit's number; the line of the number selected before
// selected again (the first when gone) and its unit made the one to place.
// 0.880: the calls, tests and stores are the executable's in order; the
// executable copies the icon once more for set_background's argument and
// lays the frame out otherwise. contentOf gives the content
// options' temporary its flag.
void TRIBE_Screen_Sed::fillUnitList(ListPanel *list, int category)
{
    int selected = -1;
    if (list->m_lines.size() != 0)
        selected = list->get_selected_line().pointer->m_value;
    list->remove_all_lines();
    std::vector<ref_ptr<DlcPackageUnit>> units =
        contentOf(getWorld()->getGameOptions()).pointer->getUnits();
    sortUnitsByName(&units);
    for (std::vector<ref_ptr<DlcPackageUnit>>::iterator it = units.begin(); it != units.end(); ++it) {
        if (!isUnitInCategory(category, it->pointer))
            continue;
        int id = it->pointer->m_unit->m_id;
        LocalizedString name(getViewedPlayer()->m_masterObjects[id]->m_nameStringId);
        if (name.m_id != -2) {
            _itoa_s(name.m_id, s_number, 100, 10);
            if (g_localization->GetStringInternal(s_number, NULL)) {
                TextPanel::Line *line = list->create_line().pointer;
                line->m_columns[0].pointer->set_background(it->pointer->m_package->GetIcon(0, 0));
                line->m_columns[1].pointer->set_text(String(localizedText(name)));
                line->m_value = it->pointer->m_unit->m_id;
            }
        }
    }
    int line = 0;
    if (selected != -1) {
        line = list->get_line_index_by_value(selected);
        if (line == -1)
            line = 0;
    }
    list->set_selection(line);
    selectUnitToPlace(line);
}

// 0x67e210
// The list of what the selected object carries: each one's name (its
// master's, from the string table, else the master's own) and its number.
void TRIBE_Screen_Sed::fillGarrisonList()
{
    m_garrisonList->remove_all_lines();
    if (m_selectedObject == NULL || m_selectedObject->m_carried == NULL)
        return;
    int count = m_selectedObject->m_carried->m_count;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *carried = m_selectedObject->m_carried->m_objects[i];
        char name[0x80];
        name[0] = '\0';
        g_game->get_string(carried->m_master->m_nameStringId, name, 0x80);
        if (name[0] == '\0')
            strcpy_s(name, carried->m_master->m_name.cString());
        m_garrisonList->add_line(name, carried->m_id, std::vector<TextFontChange>());
    }
}

// 0x67e340
// The players' tab's panels shown or hidden; shown with the first player
// chosen (Gaia), the panels Gaia has not are hidden again.
void TRIBE_Screen_Sed::setPlayerFieldsVisible(int shown)
{
    m_playerCountLabel->set_visible(shown);
    m_playersTabPlayerDropDown->set_visible(shown);
    m_playerCountDropDown->set_visible(shown);
    m_startingAgeDropDown->set_visible(shown);
    m_startingAgeLabel->set_visible(shown);
    m_personalityDropDown->set_visible(shown);
    m_personalityLabel->set_visible(shown);
    m_colorLabel->set_visible(shown);
    m_playerNameIdLabel->set_visible(shown);
    m_playerNameIdEdit->set_visible(shown);
    for (int i = 0; i < 4; i++) {
        (&m_foodLabel)[i]->set_visible(shown);
        (&m_foodEdit)[i]->set_visible(shown);
    }
    m_tribeNameEdit->set_visible(shown);
    m_tribeNameLabel->set_visible(shown);
    for (int i = 0; i < 2; i++) {
        (&m_playerTypeLabel)[i]->set_visible(shown);
        (&m_playerTypeDropDown)[i]->set_visible(shown);
    }
    m_basePriorityLabel->set_visible(shown);
    m_basePriorityEdit->set_visible(shown);
    if (shown && (short)m_playersTabPlayerDropDown->GetChoice() == 0) {
        m_personalityDropDown->set_visible(0);
        m_personalityLabel->set_visible(0);
        m_playerNameIdLabel->set_visible(0);
        m_playerNameIdEdit->set_visible(0);
        m_tribeNameEdit->set_visible(0);
        m_tribeNameLabel->set_visible(0);
        m_playerTypeLabel->set_visible(0);
        m_playerTypeDropDown->set_visible(0);
        m_basePriorityLabel->set_visible(0);
        m_basePriorityEdit->set_visible(0);
    }
}

// 0x67e4f0
// The list beside the terrain tools (+0x430) made for a tool, with the
// terrains' help: the terrains of the game's content (each with its
// package's icon, sorted as the content sorts them), the seven heights,
// nothing for the cliffs, the players to change to (+0x454: one line a
// player of the number chosen), or the two kinds of copied map with their
// help.
// Compares at 0.86: the calls and their arguments follow the executable's
// in order; the frame's slots and the exception states of the temporaries
// differ (the executable builds the content's counted pointer and the
// format's arguments in slots of their own).
void TRIBE_Screen_Sed::fillTerrainToolList(int tool)
{
    m_terrainList->remove_all_lines();
    m_terrainList->set_help_info(PanelHelp(String(localizedText(0x7745)), -1));
    switch (tool) {
    case 1: {
        std::vector<ref_ptr<DlcPackageTerrain>> terrains =
            ref_ptr<const DlcOptions>(getWorld()->getGameOptions()->mrefDlcOptions).pointer->getTerrains();
        for (ref_ptr<DlcPackageTerrain> &terrain : terrains) {
            TextPanel::Line *line = m_terrainList->create_line().pointer;
            static_cast<ui::FormLine *>(line)->set_column_background(
                0, terrain.pointer->m_package->GetIcon(0, 0).pointer);
            const LocalizedString &name = terrain.pointer->m_terrain->m_name;
            const char *text;
            if (!name.m_isLocalized)
                text = name.m_keyOrText.cString();
            else if (name.m_id != -2)
                text = StyledPanel::GetString(name.m_id);
            else if (name.m_keyOrText.Length() == 0)
                text = "";
            else {
                const char *found = g_localization->GetString(name.m_keyOrText.cString());
                text = found != NULL ? found : "";
            }
            String column(text);
            line->m_columns[1].pointer->text = column;
            line->m_value = terrain.pointer->m_terrain->m_id;
        }
        m_terrainList->set_selection(0);
        break;
    }
    case 2: {
        char title[0x32];
        copyStringText(title, 0x2987, 0x32);
        for (int height = 1; height < 7 + 1; height++) {
            char text[0x40];
            formatText(text, "%s %d", title, height);
            m_terrainList->add_line(text, 0, std::vector<TextFontChange>());
        }
        m_terrainList->set_selection(0);
        break;
    }
    case 4:
        m_changeToPlayerDropDown->ClearChoice();
        for (int i = 0; i < m_playerCountDropDown->GetChoice() + 1; i++)
            m_changeToPlayerDropDown->AddLine(0x2865 + i, -1);
        m_changeToPlayerDropDown->SetChoice(0);
        break;
    case 5:
        m_terrainList->add_line(0x29d1, 0x46);
        m_terrainList->add_line(0x29d2, 0x50);
        m_terrainList->set_selection(0);
        m_terrainList->set_help_info(PanelHelp(localizedText(0x7749), -1));
        break;
    }
}

// 0x67ea20
// The garrison's button ("wk") offered when the viewed player has an object
// selected.
void TRIBE_Screen_Sed::FUN_0067ea20()
{
    if (getViewedPlayer()->m_selectedObject != NULL) {
        unk_0x524->set_text(0, "wk");
        unk_0x524->set_notify_info(0, 1, 0);
    }
}

// 0x67ea60, 0x67b0f0 (lambda)
// The units in the order of their masters' names (the viewed player's; ""
// for a unit past its masters or whose name is not in the tables), by
// strcmp. The sort is std::sort's instance (0x67ad60 and its helpers at
// 0x678e90, 0x679410 and 0x67ab70, from the template).
// TODO(decomp): the executable's predicate takes the two elements' pointers
// by value; written here with references to the counted pointers (the
// predicate's 0.896: that extra load at each use, and the frame).
void TRIBE_Screen_Sed::sortUnitsByName(std::vector<ref_ptr<DlcPackageUnit>> *units)
{
    std::sort(units->begin(), units->end(),
              [this](const ref_ptr<DlcPackageUnit> &a, const ref_ptr<DlcPackageUnit> &b) {
                  const char *nameA = "";
                  const char *nameB = "";
                  if (a.pointer->m_unit->m_id < getViewedPlayer()->m_masterObjectCount) {
                      RGE_Master_Static_Object *master = getViewedPlayer()->m_masterObjects[a.pointer->m_unit->m_id];
                      LocalizedString name;
                      if (master != NULL)
                          name = LocalizedString(master->m_nameStringId);
                      if (isRegistered(name))
                          nameA = name.GetText();
                  }
                  if (b.pointer->m_unit->m_id < getViewedPlayer()->m_masterObjectCount) {
                      RGE_Master_Static_Object *master = getViewedPlayer()->m_masterObjects[b.pointer->m_unit->m_id];
                      LocalizedString name;
                      if (master != NULL)
                          name = LocalizedString(master->m_nameStringId);
                      if (isRegistered(name))
                          nameB = name.GetText();
                  }
                  return strcmp(nameA, nameB) < 0;
              });
}

// 0x67ea90
// A condition's panels shown, each filled from its setting: the lists of
// conditions shown, the object buttons titled Set Object and Go to Object,
// then for each setting its kind uses its caption and field (a quantity or
// a timer as text, the others chosen in their lists; the objects marked on
// the map, the area kept and, when whole, shown on the view). 0.993: the
// executable calls the CRT's _itoa template out of line (0x67af60).
void TRIBE_Screen_Sed::showConditionFields(TriggerCondition *condition)
{
    int areaX1 = 0;
    int areaY1 = 0;
    int areaX2 = 0;
    int areaY2 = 0;
    m_conditionTypeLabel->set_visible(1);
    m_conditionTypeDropDown->set_visible(1);
    m_setObjectButton->set_text(0, 0x29e6);
    m_goToObjectButton->set_text(0, 0x29e7);
    if (condition == NULL)
        return;
    int type = condition->getType();
    for (int setting = 0; setting < 0x12; setting++) {
        int value;
        char text[0x80];
        if (!condition->getSetting(setting, &value))
            continue;
        switch (setting) {
        case TriggerCondition::kQuantity:
            if (type == 0x13) {
                m_difficultyLevelLabel->set_visible(1);
                m_difficultyLevelDropDown->set_visible(1);
                if (value >= 0)
                    m_difficultyLevelDropDown->SetChoiceByValue(value);
                break;
            }
            m_quantityLabel->set_visible(1);
            m_quantityEdit->set_visible(1);
            FUN_0067b6b0(m_quantityEdit);
            static_cast<EditPanel *>(m_quantityEdit)->setText("");
            _itoa_s(value, text, sizeof(text), 10);
            static_cast<EditPanel *>(m_quantityEdit)->setText(text);
            break;
        case TriggerCondition::kAttribute:
            m_attributeLabel->set_visible(1);
            m_attributeDropDown->set_visible(1);
            m_attributeDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kUnitObject: {
            m_setObjectButton->set_visible(1);
            m_goToObjectButton->set_visible(1);
            m_pickedObjectId = value;
            RGE_Static_Object *object = getWorld()->getObject(value);
            m_pickedObject = reinterpret_cast<int>(object);
            if (object != NULL)
                getViewedPlayer()->addToSelection(object, 0);
            break;
        }
        case TriggerCondition::kNextObject: {
            m_setNextObjectButton->set_visible(1);
            m_goToNextObjectButton->set_visible(1);
            m_pickedNextObjectId = value;
            RGE_Static_Object *object = getWorld()->getObject(value);
            m_pickedNextObject = reinterpret_cast<int>(object);
            if (object != NULL)
                getViewedPlayer()->addToSelection(object, 0);
            break;
        }
        case TriggerCondition::kObjectList: {
            int category = getObjectListCategory(value);
            m_objectListTypeLabel->set_visible(1);
            m_objectListTypeDropDown->set_visible(1);
            m_objectListCategory = category;
            m_objectListTypeDropDown->SetChoiceByValue(category);
            fillObjectList(m_objectListDropDown, m_objectListCategory);
            m_objectListLabel->set_visible(1);
            m_objectListDropDown->set_visible(1);
            m_objectListDropDown->SetChoiceByValue(value);
            break;
        }
        case TriggerCondition::kPlayer:
            fillSourcePlayerList(1);
            m_sourcePlayerLabel->set_visible(1);
            m_sourcePlayerDropDown->set_visible(1);
            if (value >= 0)
                m_sourcePlayerDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kTechnology:
            m_technologyLabel->set_visible(1);
            m_technologyDropDown->set_visible(1);
            m_technologyDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kTimer:
            m_timerLabel->set_visible(1);
            m_timerEdit->set_visible(1);
            FUN_0067b6b0(m_timerEdit);
            static_cast<EditPanel *>(m_timerEdit)->setText("");
            if (value >= 0) {
                _itoa_s(value, text, sizeof(text), 10);
                static_cast<EditPanel *>(m_timerEdit)->setText(text);
            }
            break;
        case TriggerCondition::kTrigger:
            fillTriggerChoiceList(-1);
            m_triggerChoiceLabel->set_visible(1);
            m_triggerChoiceDropDown->set_visible(1);
            m_triggerChoiceDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kAreaX1:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            m_pickedAreaAndLocation[0] = value;
            if (value >= 0)
                areaX1 = 1;
            break;
        case TriggerCondition::kAreaY1:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            m_pickedAreaAndLocation[1] = value;
            if (value >= 0)
                areaY1 = 1;
            break;
        case TriggerCondition::kAreaX2:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            m_pickedAreaAndLocation[2] = value;
            if (value >= 0)
                areaX2 = 1;
            break;
        case TriggerCondition::kAreaY2:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            m_pickedAreaAndLocation[3] = value;
            if (value >= 0)
                areaY2 = 1;
            break;
        case TriggerCondition::kObjectGroup:
            m_objectGroupDropDown->set_visible(1);
            m_objectGroupLabel->set_visible(1);
            m_objectGroupDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kObjectType:
            m_objectTypeDropDown->set_visible(1);
            m_objectTypeLabel->set_visible(1);
            m_objectTypeDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kAiSignal:
            m_aiSignalLabel->set_visible(1);
            m_aiSignalDropDown->set_visible(1);
            m_aiSignalDropDown->SetChoiceByValue(value);
            break;
        case TriggerCondition::kInverted:
            m_inverseConditionLabel->set_visible(1);
            m_inverseConditionCheckBox->set_visible(1);
            if (value >= 1)
                m_inverseConditionCheckBox->set_state(1);
            else
                m_inverseConditionCheckBox->set_state(0);
            break;
        }
    }
    if (areaX1 == 1 && areaY1 == 1 && areaX2 == 1 && areaY2 == 1)
        m_mainView->set_selected_area(m_pickedAreaAndLocation[0], m_pickedAreaAndLocation[1], m_pickedAreaAndLocation[2], m_pickedAreaAndLocation[3]);
}

// 0x67f110
// An effect's panels shown, each filled from its setting, as 0x67ea90: the
// lists of effects shown, the objects' buttons titled Set Objects and Go to
// Objects (Set Object and Go to Object for the kinds 6 and 7, of one
// object), the objects marked on the map and kept in +0x2bc, the source
// player's list placed by the kind, the text and the sound (with their
// string and resource ids, the ids in the developer's mode only), and the
// location and the area shown on the view when whole. The sound's name is
// copied into a String the executable builds with its out-of-line copy of
// the constructor (0x43dac0). 0.924: the calls, their arguments and the
// tests are the executable's in order; the compiler lays the cases' blocks
// out in another order, and the executable calls the CRT's _itoa template
// for 128 characters out of line (0x67af60) where this build calls
// _itoa_s.
void TRIBE_Screen_Sed::showEffectFields(TriggerEffect *effect)
{
    int areaX1 = 0;
    int areaY1 = 0;
    int areaX2 = 0;
    int areaY2 = 0;
    int locationX = 0;
    int locationY = 0;
    int *objects = NULL;
    m_effectTypeLabel->set_visible(1);
    m_effectTypeDropDown->set_visible(1);
    m_setObjectsButton->set_text(0, 0x2a06);
    m_goToObjectsButton->set_text(0, 0x2a07);
    if (effect == NULL)
        return;
    int type = effect->getType();
    for (int setting = 0; setting < 0x18; setting++) {
        int value;
        char text[0x80];
        if (effect->getSetting(setting, &value) == 0)
            continue;
        switch (setting) {
        case TriggerEffect::kAiGoal:
            m_aiTriggerLabel->set_visible(1);
            m_aiTriggerDropDown->set_visible(1);
            if (value >= 0)
                m_aiTriggerDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kQuantity:
            m_quantityLabel->set_visible(1);
            m_quantityEdit->set_visible(1);
            FUN_0067b6b0(m_quantityEdit);
            static_cast<EditPanel *>(m_quantityEdit)->setText("");
            _itoa_s(value, text, sizeof(text), 10);
            static_cast<EditPanel *>(m_quantityEdit)->setText(text);
            break;
        case TriggerEffect::kResource:
            if (value < 0)
                value = 0;
            if (type == 5) {
                m_tributeLabel->set_visible(1);
                m_tributeDropDown->set_visible(1);
                m_tributeDropDown->SetChoiceByValue(value);
            } else {
                m_attributeLabel->set_visible(1);
                m_attributeDropDown->set_visible(1);
                m_attributeDropDown->SetChoiceByValue(value);
            }
            break;
        case TriggerEffect::kDiplomacy:
            m_diplomacyStateLabel->set_visible(1);
            m_diplomacyStateDropDown->set_visible(1);
            if (value < 0)
                value = 0;
            m_diplomacyStateDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kObjectCount: {
            m_pickedObjectIds.clear();
            int count = 0;
            effect->getObjects(&objects, &count);
            if (type == 6 || type == 7) {
                m_setObjectButton->set_text(0, 0x29f9);
                m_goToObjectButton->set_text(0, 0x29fa);
                m_setObjectButton->set_visible(1);
                m_goToObjectButton->set_visible(1);
                if (count > 0) {
                    int id = *objects;
                    m_pickedObjectId = id;
                    m_pickedObjectIds.push_back(id);
                } else {
                    m_pickedObjectId = -1;
                    m_pickedObjectIds.clear();
                }
                RGE_Static_Object *object = getWorld()->getObject(m_pickedObjectId);
                m_pickedObject = reinterpret_cast<int>(object);
                if (object != NULL)
                    getViewedPlayer()->addToSelection(object, 0);
            } else {
                m_setObjectsButton->set_visible(1);
                m_goToObjectsButton->set_visible(1);
                m_pickedObjectIds.clear();
                for (int i = 0; i < count; i++) {
                    int id;
                    RGE_Static_Object *object;
                    if (i == 0) {
                        m_pickedObjectId = *objects;
                        object = getWorld()->getObject(*objects);
                        m_pickedObject = reinterpret_cast<int>(object);
                        id = m_pickedObjectId;
                        if (object != NULL)
                            getViewedPlayer()->addToSelection(object, 0);
                    } else {
                        id = *objects;
                        object = getWorld()->getObject(*objects);
                    }
                    m_pickedObjectIds.push_back(id);
                    if (object != NULL)
                        getViewedPlayer()->addToSelection(object, 0);
                    objects++;
                }
            }
            break;
        }
        case TriggerEffect::kLocationObject: {
            m_setObjectsButton->set_visible(1);
            m_goToObjectsButton->set_visible(1);
            m_pickedNextObjectId = value;
            RGE_Static_Object *object = getWorld()->getObject(value);
            m_pickedNextObject = reinterpret_cast<int>(object);
            if (object != NULL)
                getViewedPlayer()->addToSelection(object, 0);
            break;
        }
        case TriggerEffect::kUnitObject:
            if (type == 0x12) {
                m_objectListTypeLabel->set_visible(0);
                m_objectListTypeDropDown->set_visible(0);
                m_objectListCategory = 0;
                fillObjectList(m_objectListDropDown, 0);
            } else {
                int category = getObjectListCategory(value);
                m_objectListTypeLabel->set_visible(1);
                m_objectListTypeDropDown->set_visible(1);
                m_objectListTypeDropDown->SetChoiceByValue(category);
                m_objectListCategory = category;
                fillObjectList(m_objectListDropDown, category);
            }
            m_objectListLabel->set_visible(1);
            m_objectListDropDown->set_visible(1);
            m_objectListDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kSourcePlayer: {
            fillSourcePlayerList(type == 1 || type == 0x10 || type == 2 ? 0 : 1);
            int x = type == 3 ? 0x181 : 0xe6;
            m_sourcePlayerLabel->set_fixed_position(ui::Rect(x, 2, 0x96, 0x14));
            m_sourcePlayerDropDown->set_fixed_position(ui::Rect(x, 0x16, 0x96, 0x14));
            m_sourcePlayerLabel->set_visible(1);
            m_sourcePlayerDropDown->set_visible(1);
            if (value < 0) {
                RGE_Static_Object *object = getWorld()->getObject(m_pickedObjectId);
                m_pickedObject = reinterpret_cast<int>(object);
                if (object != NULL)
                    value = object->m_owner->m_index;
                else
                    value = 1;
            }
            m_sourcePlayerDropDown->SetChoiceByValue(value);
            break;
        }
        case TriggerEffect::kTargetPlayer:
            fillTargetPlayerList(type == 1 ? 0 : 1);
            m_targetPlayerLabel->set_visible(1);
            m_targetPlayerDropDown->set_visible(1);
            if (value < 0)
                value = 1;
            m_targetPlayerDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kTechnology:
            m_technologyLabel->set_visible(1);
            m_technologyDropDown->set_visible(1);
            if (value >= 0)
                m_technologyDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kTextId: {
            static_cast<EditPanel *>(m_effectMessageEdit)->setMaxLength(type == 3 ? 0x40 : 0x100);
            static_cast<EditPanel *>(m_effectMessageEdit)->setText("");
            static_cast<EditPanel *>(m_effectMessageIdEdit)->setText("");
            m_effectMessageLabel->set_visible(1);
            m_effectMessageEdit->set_visible(1);
            FUN_0067b6b0(m_effectMessageEdit);
            m_effectMessageIdLabel->set_visible(1);
            m_effectMessageIdEdit->set_visible(1);
            FUN_0067b6b0(m_effectMessageIdEdit);
            char *message;
            int textId;
            if (effect->getText(&message, &textId) == true) {
                if (textId >= 0) {
                    _itoa_s(textId, text, sizeof(text), 10);
                    static_cast<EditPanel *>(m_effectMessageIdEdit)->setText(text);
                }
                if (message != NULL)
                    static_cast<EditPanel *>(m_effectMessageEdit)->setText(message);
            }
            break;
        }
        case TriggerEffect::kSound: {
            m_soundFileLabel->set_visible(1);
            m_soundFileDropDown->set_visible(1);
            if (g_game->isDeveloperMode() == 1) {
                m_soundIdLabel->set_visible(1);
                m_soundIdEdit->set_visible(1);
                FUN_0067b6b0(m_soundIdEdit);
                static_cast<EditPanel *>(m_soundIdEdit)->setText("");
            }
            char *soundName;
            int sound;
            if (effect->getSound(&soundName, &sound) == true) {
                String name(soundName);
                if (sound >= 0) {
                    if (g_game->isDeveloperMode() == 1) {
                        _itoa_s(sound, text, sizeof(text), 10);
                        static_cast<EditPanel *>(m_soundIdEdit)->setText(text);
                    }
                    m_soundFileDropDown->SetChoice(0);
                }
                if (name.Length() > 0)
                    m_soundFileDropDown->SetChoiceByText(soundName, 0);
            }
            break;
        }
        case TriggerEffect::kDisplayTime:
            m_timerLabel->set_visible(1);
            m_timerEdit->set_visible(1);
            FUN_0067b6b0(m_timerEdit);
            static_cast<EditPanel *>(m_timerEdit)->setText("");
            if (type == 0x14 && value < 0) {
                _itoa_s(10, text, sizeof(text), 10);
                static_cast<EditPanel *>(m_timerEdit)->setText(text);
            }
            if (value >= 0) {
                _itoa_s(value, text, sizeof(text), 10);
                static_cast<EditPanel *>(m_timerEdit)->setText(text);
            }
            break;
        case TriggerEffect::kTrigger:
            fillTriggerChoiceList(value);
            m_triggerChoiceLabel->set_visible(1);
            m_triggerChoiceDropDown->set_visible(1);
            break;
        case TriggerEffect::kLocationX:
            m_setLocationButton->set_visible(1);
            m_goToLocationButton->set_visible(1);
            effect->getLocation(&m_pickedAreaAndLocation[4], &m_pickedAreaAndLocation[5]);
            if (m_pickedAreaAndLocation[4] >= 0)
                locationX = 1;
            break;
        case TriggerEffect::kLocationY:
            m_setLocationButton->set_visible(1);
            m_goToLocationButton->set_visible(1);
            effect->getLocation(&m_pickedAreaAndLocation[4], &m_pickedAreaAndLocation[5]);
            if (m_pickedAreaAndLocation[5] >= 0)
                locationY = 1;
            break;
        case TriggerEffect::kAreaX1:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            effect->getArea(&m_pickedAreaAndLocation[0], &m_pickedAreaAndLocation[1], &m_pickedAreaAndLocation[2], &m_pickedAreaAndLocation[3]);
            if (m_pickedAreaAndLocation[0] >= 0)
                areaX1 = 1;
            break;
        case TriggerEffect::kAreaY1:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            effect->getArea(&m_pickedAreaAndLocation[0], &m_pickedAreaAndLocation[1], &m_pickedAreaAndLocation[2], &m_pickedAreaAndLocation[3]);
            if (m_pickedAreaAndLocation[1] >= 0)
                areaY1 = 1;
            break;
        case TriggerEffect::kAreaX2:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            effect->getArea(&m_pickedAreaAndLocation[0], &m_pickedAreaAndLocation[1], &m_pickedAreaAndLocation[2], &m_pickedAreaAndLocation[3]);
            if (m_pickedAreaAndLocation[2] >= 0)
                areaX2 = 1;
            break;
        case TriggerEffect::kAreaY2:
            m_setAreaButton->set_visible(1);
            m_goToAreaButton->set_visible(1);
            effect->getArea(&m_pickedAreaAndLocation[0], &m_pickedAreaAndLocation[1], &m_pickedAreaAndLocation[2], &m_pickedAreaAndLocation[3]);
            if (m_pickedAreaAndLocation[3] >= 0)
                areaY2 = 1;
            break;
        case TriggerEffect::kObjectGroup:
            m_objectGroupLabel->set_visible(1);
            m_objectGroupDropDown->set_visible(1);
            m_objectGroupDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kObjectType:
            m_objectTypeLabel->set_visible(1);
            m_objectTypeDropDown->set_visible(1);
            m_objectTypeDropDown->SetChoiceByValue(value);
            break;
        case TriggerEffect::kLine:
            m_panelNumberLabel->set_visible(1);
            m_panelNumberEdit->set_visible(1);
            FUN_0067b6b0(m_panelNumberEdit);
            if (value >= 0) {
                _itoa_s(value, text, sizeof(text), 10);
                static_cast<EditPanel *>(m_panelNumberEdit)->setText(text);
            } else {
                static_cast<EditPanel *>(m_panelNumberEdit)->setText("0");
            }
            break;
        case TriggerEffect::kStance:
            if (value < 0)
                value = 0;
            m_attackStanceDropDown->SetChoiceByValue(value);
            m_attackStanceLabel->set_visible(1);
            m_attackStanceDropDown->set_visible(1);
            break;
        }
    }
    if (locationX == 1 && locationY == 1)
        m_mainView->set_selected_area(m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5], m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5]);
    if (areaX1 == 1 && areaY1 == 1 && areaX2 == 1 && areaY2 == 1)
        m_mainView->set_selected_area(m_pickedAreaAndLocation[0], m_pickedAreaAndLocation[1], m_pickedAreaAndLocation[2], m_pickedAreaAndLocation[3]);
}

// 0x67ff40
// The chosen condition or effect (the second list's line, conditions
// first) moved one place down in its order, the list shown again with it
// chosen; 1 at the end already or without triggers, 0 when it cannot.
int TRIBE_Screen_Sed::moveConditionEffectDown()
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    if (getWorld()->m_triggerSystem->getEntryCount() < 1)
        return 1;
    int trigger = m_triggerList->get_line_value(m_triggerList->m_selectedLine);
    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
    if (entry == NULL)
        return 0;
    int line = m_conditionEffectList->m_selectedLine;
    if (line < 0)
        return 0;
    int conditions = entry->getConditionCount();
    int effects = entry->getEffectCount();
    if (effects + conditions < 1)
        return 0;
    int moved;
    if (line > conditions - 1) {
        int effect = line - conditions;
        if (effect == effects - 1)
            return 1;
        moved = entry->moveEffect(effect, effect + 1);
    } else {
        if (line == conditions - 1)
            return 1;
        moved = entry->moveCondition(line, line + 1);
    }
    if (moved == 0)
        return 0;
    refreshConditionEffectList(trigger, line + 1, -1);
    m_conditionEffectList->set_selection(line + 1);
    m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
    return 1;
}

// 0x680050
// The same one place up.
int TRIBE_Screen_Sed::moveConditionEffectUp()
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    if (getWorld()->m_triggerSystem->getEntryCount() <= 0)
        return 1;
    int trigger = m_triggerList->get_line_value(m_triggerList->m_selectedLine);
    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
    if (entry == NULL)
        return 0;
    int line = m_conditionEffectList->m_selectedLine;
    if (line < 0)
        return 0;
    int conditions = entry->getConditionCount();
    int effects = entry->getEffectCount();
    if (effects + conditions <= 0)
        return 0;
    int moved;
    if (line <= conditions - 1) {
        if (line == 0)
            return 1;
        moved = entry->moveCondition(line, line - 1);
    } else {
        int effect = line - conditions;
        if (effect == 0)
            return 1;
        moved = entry->moveEffect(effect, effect - 1);
    }
    if (moved == 0)
        return 0;
    refreshConditionEffectList(trigger, line - 1, -1);
    m_conditionEffectList->set_selection(line - 1);
    m_chosenConditionEffectLine = m_conditionEffectList->m_selectedLine;
    return 1;
}

// 0x680160
// A trigger's condition or effect (the second list's line) deleted, the
// list shown again with the one before it chosen; 0 without triggers, the
// trigger or the line, else 1.
int TRIBE_Screen_Sed::deleteConditionEffect(int trigger, int line)
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    if (getWorld()->m_triggerSystem->getEntryCount() > 0) {
        Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
        if (entry == NULL || line < 0)
            return 0;
        int conditions = entry->getConditionCount();
        entry->getEffectCount();
        int value = m_conditionEffectList->get_line_value(line);
        if (value < 0)
            return 0;
        if (line > conditions - 1) {
            if (entry->removeEffect(value) != true)
                return 1;
            if (line > conditions)
                conditions = line - 1;
            refreshConditionEffectList(trigger, 1, m_conditionEffectList->get_line_value(conditions));
        } else {
            if (entry->removeCondition(value) != true)
                return 1;
            refreshConditionEffectList(trigger, 2, m_conditionEffectList->get_line_value(line > 0 ? line - 1 : 0));
        }
    }
    return 1;
}

// 0x680250
// The category of the objects' list (as 0x665ef0 sorts the units) of a
// unit by its master's number, among Gaia's masters not hidden in the
// editor: 1 the living units and the buildings 0x2a and 0x14b (also for a
// number not found), 2 the other buildings, 3 the buildings of 0x665ef0's
// category 3, the living units 0x11d and 0x2b0 and what is neither, 4 the
// heroes and the four buildings of category 4; 0 without Gaia or its
// masters. 0.929 (two attempts): the tests are the executable's; it reads
// the master's type and hero mode again for the second tests where this
// build keeps them, and keeps the masters' array in a slot.
int TRIBE_Screen_Sed::getObjectListCategory(int unit)
{
    int category = 1;
    WorldPlayer *gaia = g_game->getPlayer(0);
    if (gaia == NULL || gaia->m_masterObjectCount < 1)
        return 0;
    for (int i = 0; i < gaia->m_masterObjectCount; i++) {
        RGE_Master_Static_Object *master = gaia->m_masterObjects[i];
        if (master == NULL || master->m_hiddenInEditor == 1 || master->m_id != unit)
            continue;
        short id = master->m_id;
        if (master->m_masterType == 70 && static_cast<TRIBE_Master_Combat_Object *>(master)->m_heroMode == 0)
            category = 1;
        else if (master->m_masterType == 80) {
            if (master->m_id == 0x14b || id == 0x2a)
                category = 1;
            else if (id == 0x2aa || id == 0x2da || id == 0x2ab || id == 0x2d9)
                category = 4;
            else if (id == 0x1bd || id == 0x28f || id == 0x2b8 || id == 0x2b2 || id == 0x2ac || id == 0x2ad ||
                     id == 0x270 || id == 0x272 || id == 0x271)
                category = 3;
            else
                category = 2;
        } else if (master->m_masterType == 70 && static_cast<TRIBE_Master_Combat_Object *>(master)->m_heroMode == 1)
            category = 4;
        else if (master->m_masterType == 70 && id != 0x11d && id != 0x2b0)
            category = 1;
        else
            category = 3;
        break;
    }
    return category;
}

// 0x6803f0
// The conditions' and effects' list (+0x7d0) made again for a trigger: its
// conditions in their order ("Condition n", or "C#n: " and the kind's text
// 0x2904 on), then its effects ("E#n: ", texts 0x2936 on), each in the
// valid or the invalid choice's style; text 10101 alone for none. Then a
// line chosen when a value is given (a condition's, kind 2, or an
// effect's, kind 1; else the last condition's line), the lines shown
// before kept when it is among them, else scrolled to it, and the chosen
// line's condition or effect shown (0x680dd0, 0x680e40); the trigger's
// panels hidden (0x6822b0) without one. 0 without the world's triggers or
// the trigger, else 1. 0.857 (formatText passes the
// format's arguments by value in an inline helper): the calls, their
// arguments, the tests and the stores are the executable's in order; the
// styles' slots and the exception states still differ.
int TRIBE_Screen_Sed::refreshConditionEffectList(int trigger, int kind, int value)
{
    int first = m_conditionEffectList->m_firstLine;
    int last = first != -1 ? first - 1 + m_conditionEffectList->m_shownLines : -1;
    int line = 0;
    m_conditionEffectList->remove_all_lines();
    Trigger *entry;
    if (getWorld()->m_triggerSystem == NULL || (entry = getWorld()->m_triggerSystem->getEntry(trigger)) == NULL) {
        m_conditionEffectList->add_line(0x2775, -1);
        m_conditionEffectList->set_selection(0);
        hideTriggerFields();
        return 0;
    }
    int conditions = entry->getConditionCount();
    int effects = entry->getEffectCount();
    if (effects + conditions <= 0) {
        m_conditionEffectList->add_line(0x2775, -1);
        m_conditionEffectList->set_selection(0);
        hideTriggerFields();
        return 1;
    }
    char text[0x80];
    char number[16];
    // TODO(decomp): up to 0x1000 characters into a buffer of 0x100, as the
    // executable does.
    char name[0x100];
    int *order = entry->getConditionOrder();
    if (order != NULL) {
        for (int i = 0; i < conditions; i++) {
            int index = order[i];
            TriggerCondition *condition = entry->getCondition(index);
            if (condition == NULL)
                continue;
            get_string(0x29f4, text, 0x80);
            _itoa_s(index, number, 16, 10);
            if (condition->getType() == 0) {
                formatText(name, "%s %s", text, number);
            } else {
                get_string(condition->getType() + 0x2904, text, 0x80);
                formatText(name, "%c#%s: %s", 'C', number, text);
            }
            m_conditionEffectList->add_line(name, index, std::vector<TextFontChange>());
            ui::TextStyle plain;
            const ui::TextStyle &style =
                condition->resolve(getWorld(), NULL, NULL, NULL) == true ? m_validTextStyle : m_invalidTextStyle;
            m_conditionEffectList->set_line_styles(line, std::array<ui::TextStyle, 3>{{style, style, plain}});
            line++;
        }
    }
    order = entry->getEffectOrder();
    if (order != NULL) {
        for (int i = 0; i < effects; i++) {
            int index = order[i];
            TriggerEffect *effect = entry->getEffect(index);
            if (effect == NULL)
                continue;
            get_string(0x29f5, text, 0x80);
            _itoa_s(index, number, 16, 10);
            if (effect->getType() == 0) {
                formatText(name, "%s %s", text, number);
            } else {
                get_string(effect->getType() + 0x2936, text, 0x80);
                formatText(name, "%c#%s: %s", 'E', number, text);
            }
            m_conditionEffectList->add_line(name, index, std::vector<TextFontChange>());
            ui::TextStyle plain;
            const ui::TextStyle &style =
                effect->resolve(getWorld(), NULL, NULL, NULL, NULL, NULL) == true ? m_validTextStyle : m_invalidTextStyle;
            m_conditionEffectList->set_line_styles(line, std::array<ui::TextStyle, 3>{{style, style, plain}});
            line++;
        }
    }
    int shown = m_conditionEffectList->get_shown_lines();
    int lines = static_cast<int>(m_conditionEffectList->m_lines.size());
    int lastLine = lines - 1;
    if (value < 0) {
        hideTriggerFields();
        return 1;
    }
    int chosen;
    if (kind == 2 && conditions > 0) {
        chosen = m_conditionEffectList->get_line_index_by_value(value);
        if (chosen >= conditions)
            chosen = 0;
    } else if (kind == 1 && effects > 0) {
        chosen = conditions;
        for (int i = conditions; i < static_cast<int>(m_conditionEffectList->m_lines.size()); i++) {
            if (m_conditionEffectList->get_line_value(i) == value) {
                chosen = i;
                break;
            }
        }
    } else {
        chosen = conditions != 0 ? conditions - 1 : 0;
    }
    if (lines > shown) {
        if (chosen >= first && chosen <= last) {
            m_conditionEffectList->set_selection(chosen);
            m_conditionEffectList->set_first_line(first);
            m_conditionEffectList->set_last_line(last <= lastLine ? last : lastLine);
        } else {
            m_conditionEffectList->set_first_line(0);
            m_conditionEffectList->set_last_line(shown);
            m_conditionEffectList->set_selection(chosen);
            if (chosen > shown - 1) {
                m_conditionEffectList->set_first_line(chosen - shown + 1);
                m_conditionEffectList->set_last_line(chosen);
            }
        }
    } else {
        m_conditionEffectList->set_selection(chosen);
    }
    int selected = m_conditionEffectList->m_selectedLine;
    int selectedValue = m_conditionEffectList->get_line_value(selected);
    if (selected < 0) {
        hideTriggerFields();
        return 1;
    }
    if (selected < conditions && conditions != 0) {
        TriggerCondition *condition = entry->getCondition(selectedValue);
        if (condition != NULL)
            showTriggerCondition(condition->getType(), selectedValue, trigger);
    } else {
        TriggerEffect *effect = entry->getEffect(selectedValue);
        if (effect != NULL)
            showTriggerEffect(effect->getType(), selectedValue, trigger);
    }
    return 1;
}

// 0x680cd0
// The triggers' list of conditions (+0x840) made again: the texts 0x2904
// on, values 0 to 20, the first chosen.
void TRIBE_Screen_Sed::fillConditionTypeList()
{
    m_conditionTypeDropDown->ClearChoice();
    for (int i = 0; i < 0x15; i++)
        m_conditionTypeDropDown->AddLine(i + 0x2904, i);
    m_conditionTypeDropDown->SetChoice(0);
}

// 0x680d10
// The list of effects (+0x848) the same way: the texts 0x2936 on, values 0
// to 36.
void TRIBE_Screen_Sed::fillEffectTypeList()
{
    m_effectTypeDropDown->ClearChoice();
    for (int i = 0; i < 0x25; i++)
        m_effectTypeDropDown->AddLine(i + 0x2936, i);
    m_effectTypeDropDown->SetChoice(0);
}

// 0x680d50
// The list of the source player (+0x7f4) made again: text 10102 (of the
// value 0) first when asked, then a line a player of the number chosen
// (the texts 0x2865 on, of the values 1 on); the line of +0x330 chosen.
void TRIBE_Screen_Sed::fillSourcePlayerList(int withNone)
{
    m_sourcePlayerDropDown->ClearChoice();
    if (withNone == 1)
        m_sourcePlayerDropDown->AddLine(0x2776, 0);
    int count = m_playerCountDropDown->GetChoice() + 1;
    for (int i = 0; i < count; i++)
        m_sourcePlayerDropDown->AddLine(0x2865 + i, i + 1);
    m_sourcePlayerDropDown->SetChoice(m_currentPlayer);
}

// 0x680dd0
// A condition of a trigger (by their places) shown in the triggers' tab:
// the tab's other panels hidden (0x6822b0), the condition's shown
// (0x67ea90) and its kind chosen in the list of conditions. 0 without the
// world's triggers or the trigger, else 1 (also without the condition).
int TRIBE_Screen_Sed::showTriggerCondition(int type, int index, int trigger)
{
    hideTriggerFields();
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
    if (entry == NULL)
        return 0;
    TriggerCondition *condition = entry->getCondition(index);
    if (condition != NULL) {
        showConditionFields(condition);
        m_conditionTypeDropDown->SetChoiceByValue(type);
    }
    return 1;
}

// 0x680e40
// The same of an effect (0x67f110, the list of effects). The executable
// then reads the trigger's count of conditions twice and drops it.
int TRIBE_Screen_Sed::showTriggerEffect(int type, int index, int trigger)
{
    hideTriggerFields();
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
    if (entry == NULL)
        return 0;
    TriggerEffect *effect = entry->getEffect(index);
    if (effect != NULL) {
        showEffectFields(effect);
        m_effectTypeDropDown->SetChoiceByValue(type);
        entry->getConditionCount();
        entry->getConditionCount();
    }
    return 1;
}

// 0x680ec0
// The list of the target player (+0x8a8) made again, as 0x680d50.
void TRIBE_Screen_Sed::fillTargetPlayerList(int withNone)
{
    m_targetPlayerDropDown->ClearChoice();
    if (withNone == 1)
        m_targetPlayerDropDown->AddLine(0x2776, 0);
    int count = m_playerCountDropDown->GetChoice() + 1;
    for (int i = 0; i < count; i++)
        m_targetPlayerDropDown->AddLine(0x2865 + i, i + 1);
    m_targetPlayerDropDown->SetChoice(m_currentPlayer);
}

// 0x680f40
// The list of the triggers (+0x8c0) made again: each trigger's name, of its
// place in the list (text 10101 of -1 for none), and a line chosen (the
// first for a negative one); nothing more without the world's triggers.
void TRIBE_Screen_Sed::fillTriggerChoiceList(int line)
{
    m_triggerChoiceDropDown->ClearChoice();
    if (getWorld()->m_triggerSystem == NULL)
        return;
    int count = getWorld()->m_triggerSystem->getEntryCount();
    if (count < 1) {
        m_triggerChoiceDropDown->AddLine(0x2775, -1);
    } else {
        for (int i = 0; i < count; i++) {
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(i);
            if (entry != NULL) {
                const char *name;
                entry->getName(&name);
                m_triggerChoiceDropDown->AddLine(name, i);
            }
        }
    }
    m_triggerChoiceDropDown->SetChoice(line >= 0 ? line : 0);
}

// 0x681340
// A new trigger added, named with text 10735 and its number (its place,
// from 0); its number, -1 without the world's triggers.
int TRIBE_Screen_Sed::addTrigger()
{
    if (getWorld()->m_triggerSystem == NULL)
        return -1;
    Trigger *trigger = getWorld()->m_triggerSystem->addEntry();
    int index = getWorld()->m_triggerSystem->getEntryCount() - 1;
    char text[0x80];
    get_string(0x29ef, text, 0x80);
    char number[16];
    _itoa_s(index, number, 16, 10);
    // TODO(decomp): up to 0x1000 characters into a buffer of 0x100, as the
    // executable does.
    char name[0x100];
    formatText(name, "%s %s", text, number);
    trigger->setName(name);
    return index;
}

// 0x681450
// The fields shown taken into a trigger's condition or effect (the second
// list's line, conditions first), the area being framed taken first; 0
// without the trigger, the line or any condition or effect, else 1.
int TRIBE_Screen_Sed::applyConditionEffectFields(int trigger, int line)
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    Trigger *entry = getWorld()->m_triggerSystem->getEntry(trigger);
    if (entry == NULL || line < 0)
        return 0;
    if (m_pickMode == 3) {
        int x1;
        int y1;
        int x2;
        int y2;
        m_mainView->get_selected_area(&x1, &y1, &x2, &y2, 1);
        m_pickedAreaAndLocation[0] = x1;
        m_pickedAreaAndLocation[1] = y1;
        m_pickedAreaAndLocation[2] = x2;
        m_pickedAreaAndLocation[3] = y2;
        m_pickMode = 0;
    }
    int conditions = entry->getConditionCount();
    int effects = entry->getEffectCount();
    int value = m_conditionEffectList->get_line_value(line);
    if (value < 0 || effects + conditions < 1)
        return 0;
    if (line < conditions)
        return applyConditionFields(entry->getCondition(value));
    return applyEffectFields(entry->getEffect(value));
}

// 0x681590
// Each setting the condition's kind uses taken from its field: the lists'
// chosen values, the numbers typed, the picks (the object, the next
// object, the area) and the Inverse box. The quantity of kind 19 is the
// difficulty's list; setting 17 is the player's list, as the player.
int TRIBE_Screen_Sed::applyConditionFields(TriggerCondition *condition)
{
    if (condition == NULL)
        return 0;
    int type = condition->getType();
    for (int setting = 0; setting < 18; setting++) {
        int current;
        if (!condition->getSetting(setting, &current))
            continue;
        switch (setting) {
        case TriggerCondition::kQuantity:
            if (type == 0x13) {
                condition->setSetting(TriggerCondition::kQuantity, m_difficultyLevelDropDown->GetLineValue(m_difficultyLevelDropDown->GetChoice()));
            } else {
                char text[0x80];
                text[0] = '\0';
                strcpy_s(text, static_cast<EditPanel *>(m_quantityEdit)->getTextNow());
                condition->setSetting(TriggerCondition::kQuantity, atoi(text));
            }
            break;
        case TriggerCondition::kAttribute:
            condition->setSetting(TriggerCondition::kAttribute, m_attributeDropDown->GetLineValue(m_attributeDropDown->GetChoice()));
            break;
        case TriggerCondition::kUnitObject:
            condition->setSetting(TriggerCondition::kUnitObject, m_pickedObjectId);
            break;
        case TriggerCondition::kNextObject:
            condition->setSetting(TriggerCondition::kNextObject, m_pickedNextObjectId);
            break;
        case TriggerCondition::kObjectList:
            condition->setSetting(TriggerCondition::kObjectList, m_objectListDropDown->GetLineValue(m_objectListDropDown->GetChoice()));
            break;
        case TriggerCondition::kPlayer:
        case 17:
            condition->setSetting(TriggerCondition::kPlayer, m_sourcePlayerDropDown->GetLineValue(m_sourcePlayerDropDown->GetChoice()));
            break;
        case TriggerCondition::kTechnology:
            condition->setSetting(TriggerCondition::kTechnology, m_technologyDropDown->GetLineValue(m_technologyDropDown->GetChoice()));
            break;
        case TriggerCondition::kTimer: {
            char text[0x80];
            text[0] = '\0';
            strcpy_s(text, static_cast<EditPanel *>(m_timerEdit)->getTextNow());
            condition->setSetting(TriggerCondition::kTimer, atoi(static_cast<EditPanel *>(m_timerEdit)->getTextNow()));
            break;
        }
        case TriggerCondition::kTrigger:
            condition->setSetting(TriggerCondition::kTrigger, m_triggerChoiceDropDown->GetLineValue(m_triggerChoiceDropDown->GetChoice()));
            break;
        case TriggerCondition::kAreaX1:
            condition->setSetting(TriggerCondition::kAreaX1, m_pickedAreaAndLocation[0]);
            break;
        case TriggerCondition::kAreaY1:
            condition->setSetting(TriggerCondition::kAreaY1, m_pickedAreaAndLocation[1]);
            break;
        case TriggerCondition::kAreaX2:
            condition->setSetting(TriggerCondition::kAreaX2, m_pickedAreaAndLocation[2]);
            break;
        case TriggerCondition::kAreaY2:
            condition->setSetting(TriggerCondition::kAreaY2, m_pickedAreaAndLocation[3]);
            break;
        case TriggerCondition::kObjectGroup:
            condition->setSetting(TriggerCondition::kObjectGroup, m_objectGroupDropDown->GetLineValue(m_objectGroupDropDown->GetChoice()));
            break;
        case TriggerCondition::kObjectType:
            condition->setSetting(TriggerCondition::kObjectType, m_objectTypeDropDown->GetLineValue(m_objectTypeDropDown->GetChoice()));
            break;
        case TriggerCondition::kAiSignal:
            condition->setSetting(TriggerCondition::kAiSignal, m_aiSignalDropDown->GetLineValue(m_aiSignalDropDown->GetChoice()));
            break;
        case TriggerCondition::kInverted:
            condition->setSetting(TriggerCondition::kInverted, m_inverseConditionCheckBox->m_state);
            break;
        }
    }
    return 1;
}

// 0x681850
// The same of an effect: its objects are the picked ones (+0x2bc, each
// id not below 0), its text and sound with their string ids (-1 for none
// or not above 0), the sound's name the sound list's chosen line (empty
// for none), the resource the tribute's list for kind 5.
int TRIBE_Screen_Sed::applyEffectFields(TriggerEffect *effect)
{
    if (effect == NULL)
        return 0;
    int type = effect->getType();
    for (int setting = 0; setting < 24; setting++) {
        int current;
        if (effect->getSetting(setting, &current) == 0)
            continue;
        switch (setting) {
        case TriggerEffect::kAiGoal:
            effect->setSetting(TriggerEffect::kAiGoal, m_aiTriggerDropDown->GetLineValue(m_aiTriggerDropDown->GetChoice()));
            break;
        case TriggerEffect::kQuantity: {
            char text[0x80];
            text[0] = '\0';
            strcpy_s(text, static_cast<EditPanel *>(m_quantityEdit)->getTextNow());
            effect->setSetting(TriggerEffect::kQuantity, atoi(static_cast<EditPanel *>(m_quantityEdit)->getTextNow()));
            break;
        }
        case TriggerEffect::kResource: {
            DropDownPanel *list = type == 5 ? m_tributeDropDown : m_attributeDropDown;
            effect->setSetting(TriggerEffect::kResource, list->GetLineValue(list->GetChoice()));
            break;
        }
        case TriggerEffect::kDiplomacy:
            effect->setSetting(TriggerEffect::kDiplomacy, m_diplomacyStateDropDown->GetLineValue(m_diplomacyStateDropDown->GetChoice()));
            break;
        case TriggerEffect::kObjectCount:
            effect->clearObjects();
            for (int i = 0; i < (int)m_pickedObjectIds.size(); i++) {
                if (m_pickedObjectIds[i] >= 0)
                    effect->addObject(m_pickedObjectIds[i]);
            }
            break;
        case TriggerEffect::kLocationObject:
            effect->setSetting(TriggerEffect::kLocationObject, m_pickedNextObjectId);
            break;
        case TriggerEffect::kUnitObject:
            effect->setSetting(TriggerEffect::kUnitObject, m_objectListDropDown->GetLineValue(m_objectListDropDown->GetChoice()));
            break;
        case TriggerEffect::kSourcePlayer:
            effect->setSetting(TriggerEffect::kSourcePlayer, m_sourcePlayerDropDown->GetLineValue(m_sourcePlayerDropDown->GetChoice()));
            break;
        case TriggerEffect::kTargetPlayer:
            effect->setSetting(TriggerEffect::kTargetPlayer, m_targetPlayerDropDown->GetLineValue(m_targetPlayerDropDown->GetChoice()));
            break;
        case TriggerEffect::kTechnology:
            effect->setSetting(TriggerEffect::kTechnology, m_technologyDropDown->GetLineValue(m_technologyDropDown->GetChoice()));
            break;
        case TriggerEffect::kTextId: {
            char number[0x80];
            number[0] = '\0';
            strcpy_s(number, static_cast<EditPanel *>(m_effectMessageIdEdit)->getTextNow());
            int id;
            if (strcmp(number, "") == 0 || (id = atoi(number)) <= 0)
                id = -1;
            char text[0x200];
            text[0] = '\0';
            strcpy_s(text, static_cast<EditPanel *>(m_effectMessageEdit)->getTextNow());
            effect->setText(text, id);
            break;
        }
        case TriggerEffect::kSound: {
            char number[0x80];
            number[0] = '\0';
            strcpy_s(number, static_cast<EditPanel *>(m_soundIdEdit)->getTextNow());
            int id;
            if (strcmp(number, "") == 0 || (id = atoi(number)) <= 0)
                id = -1;
            char name[0x80];
            name[0] = '\0';
            if (m_soundFileDropDown->GetChoice() >= 1)
                strcpy_s(name, m_soundFileDropDown->GetListSelectionText(0));
            effect->setSound(name, id);
            break;
        }
        case TriggerEffect::kDisplayTime: {
            char text[0x80];
            text[0] = '\0';
            effect->setSetting(TriggerEffect::kDisplayTime, atoi(static_cast<EditPanel *>(m_timerEdit)->getTextNow()));
            break;
        }
        case TriggerEffect::kTrigger:
            effect->setSetting(TriggerEffect::kTrigger, m_triggerChoiceDropDown->GetLineValue(m_triggerChoiceDropDown->GetChoice()));
            break;
        case TriggerEffect::kLocationX:
        case TriggerEffect::kLocationY:
            effect->setLocation(m_pickedAreaAndLocation[4], m_pickedAreaAndLocation[5]);
            break;
        case TriggerEffect::kAreaX1:
        case TriggerEffect::kAreaY1:
        case TriggerEffect::kAreaX2:
        case TriggerEffect::kAreaY2:
            effect->setArea(m_pickedAreaAndLocation[0], m_pickedAreaAndLocation[1], m_pickedAreaAndLocation[2], m_pickedAreaAndLocation[3]);
            break;
        case TriggerEffect::kObjectGroup:
            effect->setSetting(TriggerEffect::kObjectGroup, m_objectGroupDropDown->GetLineValue(m_objectGroupDropDown->GetChoice()));
            break;
        case TriggerEffect::kObjectType:
            effect->setSetting(TriggerEffect::kObjectType, m_objectTypeDropDown->GetLineValue(m_objectTypeDropDown->GetChoice()));
            break;
        case TriggerEffect::kLine: {
            char text[0x80];
            text[0] = '\0';
            strcpy_s(text, static_cast<EditPanel *>(m_panelNumberEdit)->getTextNow());
            effect->setSetting(TriggerEffect::kLine, atoi(text));
            break;
        }
        case TriggerEffect::kStance:
            effect->setSetting(TriggerEffect::kStance, m_attackStanceDropDown->GetLineValue(m_attackStanceDropDown->GetChoice()));
            break;
        }
    }
    return 1;
}

// 0x681dd0
// The triggers' tab's fields applied to a trigger (its index): its
// description and the description's string id, its name, its order, and
// its three boxes (on, looping, an objective); 0 without the world's
// triggers or the trigger, else 1.
int TRIBE_Screen_Sed::applyTriggerFields(int index)
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    Trigger *trigger = getWorld()->m_triggerSystem->getEntry(index);
    if (trigger == NULL)
        return 0;
    trigger->setDescription(static_cast<EditPanel *>(m_triggerDescriptionEdit)->getTextNow(),
                            atoi(static_cast<EditPanel *>(m_descriptionStringIdEdit)->getTextNow()));
    trigger->setName(static_cast<EditPanel *>(m_triggerNameEdit)->getTextNow());
    trigger->setOrder(atoi(static_cast<EditPanel *>(m_descriptionOrderEdit)->getTextNow()));
    trigger->setState(m_triggerOnButton->m_state != 0);
    trigger->setRepeats(m_loopingYesButton->m_state != 0);
    trigger->setObjective(m_objectiveYesButton->m_state != 0);
    return 1;
}

// 0x681010
// The triggers' list (+0x7b0) made again: each trigger in the list's order
// by its name and number, in the valid or the invalid choice's style; text
// 10101 alone for none. Then the line of a trigger (by its number) chosen,
// the lines shown before kept when it is among them, else scrolled to it;
// the first line without one; and the chosen line's trigger shown. 0
// without the world's triggers or their numbers, else 1. 0.90 (three
// attempts): the calls, their arguments and the tests are the executable's
// in order; it builds the chosen styles' array in place where this build
// copies a temporary (a larger frame).
int TRIBE_Screen_Sed::refreshTriggerList(int trigger)
{
    int first = m_triggerList->m_firstLine;
    int last = first != -1 ? first - 1 + m_triggerList->m_shownLines : -1;
    m_triggerList->remove_all_lines();
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    int count = getWorld()->m_triggerSystem->getEntryCount();
    if (count < 1) {
        m_triggerList->add_line(0x2775, -1);
    } else {
        int *numbers = getWorld()->m_triggerSystem->getEntryNumbers();
        if (numbers == NULL)
            return 0;
        for (int i = 0; i < count; i++) {
            int number = numbers[i];
            Trigger *entry = getWorld()->m_triggerSystem->getEntry(number);
            if (entry == NULL)
                continue;
            const char *name;
            entry->getName(&name);
            m_triggerList->add_line(name, number, std::vector<TextFontChange>());
            ui::TextStyle plain;
            m_triggerList->set_line_styles(
                i, entry->isValid() == true
                       ? std::array<ui::TextStyle, 3>{{m_validTextStyle, m_validTextStyle, plain}}
                       : std::array<ui::TextStyle, 3>{{m_invalidTextStyle, m_invalidTextStyle, plain}});
        }
    }
    int shown = m_triggerList->get_shown_lines();
    int lines = static_cast<int>(m_triggerList->m_lines.size());
    int lastLine = lines - 1;
    int line = m_triggerList->get_line_index_by_value(trigger);
    if (line >= 0) {
        if (lines > shown) {
            if (line >= first && line <= last) {
                m_triggerList->set_selection(line);
                m_triggerList->set_first_line(first);
                m_triggerList->set_last_line(last <= lastLine ? last : lastLine);
            } else {
                m_triggerList->set_first_line(0);
                m_triggerList->set_last_line(line);
                m_triggerList->set_selection(line);
                if (line > shown - 1) {
                    m_triggerList->set_first_line(line - shown + 1);
                    m_triggerList->set_last_line(line);
                }
            }
        } else {
            m_triggerList->set_selection(line);
        }
    } else {
        m_triggerList->set_selection(0);
    }
    showTrigger(m_triggerList->get_line_value(m_triggerList->m_selectedLine));
    return 1;
}

// 0x681ed0
// A trigger (its index) shown in the triggers' tab: the conditions' and
// effects' panels hidden (0x6822b0), the trigger's panels shown, the name
// field focused; its name, description and the description's string id
// (empty for none), its order (" " then the number, for one), and the
// radio buttons of an objective, of on and of looping set. 0 without the
// world's triggers or the trigger, else 1. The executable converts the
// order with the CRT's _itoa template for 32 characters out of line
// (0x665040); this build calls _itoa_s (0.993).
int TRIBE_Screen_Sed::showTrigger(int index)
{
    const char *name = NULL;
    const char *description = NULL;
    int descriptionId = -1;
    char number[32];
    number[0] = '\0';
    hideTriggerFields();
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    Trigger *trigger = getWorld()->m_triggerSystem->getEntry(index);
    if (trigger == NULL)
        return 0;
    m_triggerDescriptionLabel->set_visible(1);
    m_triggerDescriptionEdit->set_visible(1);
    m_descriptionStringIdLabel->set_visible(1);
    m_descriptionStringIdEdit->set_visible(1);
    m_triggerNameLabel->set_visible(1);
    m_triggerNameEdit->set_visible(1);
    m_triggerStateLabel->set_visible(1);
    m_triggerOnButton->set_visible(1);
    m_triggerOffButton->set_visible(1);
    m_triggerLoopingLabel->set_visible(1);
    m_loopingYesButton->set_visible(1);
    m_loopingNoButton->set_visible(1);
    m_descriptionOrderLabel->set_visible(1);
    m_descriptionOrderEdit->set_visible(1);
    m_objectiveLabel->set_visible(1);
    m_objectiveYesButton->set_visible(1);
    m_objectiveNoButton->set_visible(1);
    m_tabAreaPanel->set_focus_child(m_triggerNameEdit);
    trigger->getName(&name);
    trigger->getDescription(&description, &descriptionId);
    static_cast<EditPanel *>(m_triggerNameEdit)->setText(name);
    static_cast<EditPanel *>(m_triggerDescriptionEdit)->setText(description);
    static_cast<EditPanel *>(m_descriptionStringIdEdit)->setText("");
    if (descriptionId >= 0) {
        _itoa_s(descriptionId, number, sizeof(number), 10);
        static_cast<EditPanel *>(m_descriptionStringIdEdit)->setText(number);
    }
    static_cast<EditPanel *>(m_descriptionOrderEdit)->setText(" ");
    number[0] = '\0';
    int order = trigger->getOrder();
    if (order >= 0) {
        _itoa_s(order, number, sizeof(number), 10);
        static_cast<EditPanel *>(m_descriptionOrderEdit)->setText(number);
    }
    (trigger->isObjective() == true ? m_objectiveYesButton : m_objectiveNoButton)->set_radio_button();
    (trigger->getState() == 1 ? m_triggerOnButton : m_triggerOffButton)->set_radio_button();
    if (trigger->getRepeats() == true)
        m_loopingYesButton->set_radio_button();
    else
        m_loopingNoButton->set_radio_button();
    return 1;
}

// 0x682170
// The chosen trigger moved one line down the list (its number in the
// world's order), shown again chosen; 0 when it cannot, else 1.
int TRIBE_Screen_Sed::moveTriggerDown()
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    int count = getWorld()->m_triggerSystem->getEntryCount();
    if (count > 0) {
        int line = m_triggerList->m_selectedLine;
        if (line < 0)
            return 0;
        if (line != count - 1) {
            int trigger = m_triggerList->get_line_value(line);
            if (getWorld()->m_triggerSystem->moveEntry(line, line + 1) == 0)
                return 0;
            applyTriggerFields(trigger);
            refreshTriggerList(trigger);
            showTrigger(trigger);
            m_chosenTriggerLine = m_triggerList->m_selectedLine;
        }
    }
    return 1;
}

// 0x682210
// The same one line up.
int TRIBE_Screen_Sed::moveTriggerUp()
{
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    int count = getWorld()->m_triggerSystem->getEntryCount();
    if (count > 0) {
        int line = m_triggerList->m_selectedLine;
        if (line < 0)
            return 0;
        if (line != 0) {
            int trigger = m_triggerList->get_line_value(line);
            if (getWorld()->m_triggerSystem->moveEntry(line, line - 1) == 0)
                return 0;
            applyTriggerFields(trigger);
            refreshTriggerList(trigger);
            showTrigger(trigger);
            m_chosenTriggerLine = m_triggerList->m_selectedLine;
        }
    }
    return 1;
}

// 0x6822b0
// The triggers' tab's panels of the effects and conditions hidden (those at
// 0x83c to 0x848 twice, as the executable does).
void TRIBE_Screen_Sed::hideTriggerFields()
{
    m_conditionTypeLabel->set_visible(0);
    m_conditionTypeDropDown->set_visible(0);
    m_effectTypeLabel->set_visible(0);
    m_effectTypeDropDown->set_visible(0);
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
    m_descriptionOrderLabel->set_visible(0);
    m_descriptionOrderEdit->set_visible(0);
    m_objectiveLabel->set_visible(0);
    m_objectiveYesButton->set_visible(0);
    m_objectiveNoButton->set_visible(0);
    m_timerLabel->set_visible(0);
    m_timerEdit->set_visible(0);
    m_setAreaButton->set_visible(0);
    m_goToAreaButton->set_visible(0);
    m_setLocationButton->set_visible(0);
    m_goToLocationButton->set_visible(0);
    m_setObjectButton->set_visible(0);
    m_goToObjectButton->set_visible(0);
    m_setObjectsButton->set_visible(0);
    m_goToObjectsButton->set_visible(0);
    m_setNextObjectButton->set_visible(0);
    m_goToNextObjectButton->set_visible(0);
    m_objectListTypeLabel->set_visible(0);
    m_objectListTypeDropDown->set_visible(0);
    m_objectListLabel->set_visible(0);
    m_objectListDropDown->set_visible(0);
    m_attributeLabel->set_visible(0);
    m_attributeDropDown->set_visible(0);
    m_tributeLabel->set_visible(0);
    m_tributeDropDown->set_visible(0);
    m_quantityLabel->set_visible(0);
    m_quantityEdit->set_visible(0);
    m_panelNumberLabel->set_visible(0);
    m_panelNumberEdit->set_visible(0);
    m_technologyLabel->set_visible(0);
    m_technologyDropDown->set_visible(0);
    m_targetPlayerLabel->set_visible(0);
    m_targetPlayerDropDown->set_visible(0);
    m_sourcePlayerLabel->set_visible(0);
    m_sourcePlayerDropDown->set_visible(0);
    m_triggerChoiceLabel->set_visible(0);
    m_triggerChoiceDropDown->set_visible(0);
    m_soundFileLabel->set_visible(0);
    m_soundFileDropDown->set_visible(0);
    m_wavFileDropDown->set_visible(0);
    m_soundIdLabel->set_visible(0);
    m_soundIdEdit->set_visible(0);
    m_effectMessageLabel->set_visible(0);
    m_effectMessageEdit->set_visible(0);
    m_effectMessageIdLabel->set_visible(0);
    m_effectMessageIdEdit->set_visible(0);
    m_diplomacyStateLabel->set_visible(0);
    m_diplomacyStateDropDown->set_visible(0);
    m_aiTriggerLabel->set_visible(0);
    m_aiTriggerDropDown->set_visible(0);
    m_aiSignalLabel->set_visible(0);
    m_aiSignalDropDown->set_visible(0);
    m_conditionTypeLabel->set_visible(0);
    m_conditionTypeDropDown->set_visible(0);
    m_effectTypeLabel->set_visible(0);
    m_effectTypeDropDown->set_visible(0);
    m_objectGroupLabel->set_visible(0);
    m_objectGroupDropDown->set_visible(0);
    m_objectTypeLabel->set_visible(0);
    m_objectTypeDropDown->set_visible(0);
    m_difficultyLevelLabel->set_visible(0);
    m_difficultyLevelDropDown->set_visible(0);
    m_inverseConditionLabel->set_visible(0);
    m_inverseConditionCheckBox->set_visible(0);
    m_attackStanceLabel->set_visible(0);
    m_attackStanceDropDown->set_visible(0);
}

// fopen, kept in a function of main.cpp (0x7d4160).
FILE *openLogFile(const char *path, const char *mode);

// 0x6826e0
// The developer's dump of the triggers (Control+Y): each one's number and
// name to "trigger_info.txt"; 1 when the file was written. The conditions
// and effects are fetched one by one and nothing more is done with them.
// Same 0.975 (formatText passes its arguments by value):
// the executable reads the first character of the scenario's name before
// the file is opened and tests it after, both ways leading to the same test
// of the file; this build drops the empty test (an if/else of two
// identical opens did too). The calls, formats and loops match.
// TODO(decomp): what the original did with that character is gone.
int TRIBE_Screen_Sed::writeTriggerNames()
{
    const char *name = NULL;
    if (g_game->isDeveloperMode() != 1 || getWorld()->m_triggerSystem == NULL)
        return 0;
    const char *scenarioName = getScenario()->m_scenarioName.cString();
    FILE *file = openLogFile("trigger_info.txt", "w");
    if (scenarioName[0] != '\0') {
    }
    if (file == NULL)
        return 0;
    for (int i = 0; i < getWorld()->m_triggerSystem->getEntryCount(); i++) {
        Trigger *trigger = getWorld()->m_triggerSystem->getEntry(i);
        if (trigger == NULL)
            continue;
        char line[0x100];
        line[0] = '\0';
        name = NULL;
        trigger->getName(&name);
        if (name != NULL) {
            formatText(line, "\n\ntrigger #%d  trigger name :%s\n", i, name);
        } else {
            FormatToBuffer(line, 0x1000, " unknown trigger \n", 0, NULL);
        }
        fprintf(file, line);
        for (int j = 0; j < trigger->getConditionCount(); j++)
            trigger->getCondition(j);
        for (int j = 0; j < trigger->getEffectCount(); j++)
            trigger->getEffect(j);
    }
    fclose(file);
    return 1;
}

// 0x6828e0
// The developer's longer dump (Control+Z), to the scenario's name with the
// extension "txt" (else "trigger_text.txt"), the name first: each trigger's
// number and name, its description and string id ("**" for an objective),
// and of each of its effects that sends a chat message (3) or shows
// instructions (20) its kind, whether its settings can be used, the culture
// of a chat's player, and its text's and sound's ids and texts. 1 when the
// file was written.
int TRIBE_Screen_Sed::writeTriggerDetails()
{
    const char *name = NULL;
    if (getWorld()->m_triggerSystem == NULL)
        return 0;
    const char *scenarioName = getScenario()->m_scenarioName.cString();
    char line[0x100];
    line[0] = '\0';
    FormatToBuffer(line, 0x1000, "trigger_text.txt", 0, NULL);
    if (*scenarioName != '\0') {
        const char *dot = strrchr(scenarioName, '.');
        if (dot != NULL) {
            line[0] = '\0';
            strncat(line, scenarioName, dot - scenarioName + 1);
            strncat(line, "txt", 3);
        }
    }
    FILE *file = openLogFile(line, "w");
    if (file == NULL)
        return 0;
    fprintf(file, line);
    fprintf(file, "\n");
    for (int i = 0; i < getWorld()->m_triggerSystem->getEntryCount(); i++) {
        Trigger *trigger = getWorld()->m_triggerSystem->getEntry(i);
        if (trigger == NULL)
            continue;
        line[0] = '\0';
        name = NULL;
        trigger->getName(&name);
        if (name != NULL && strcmp(name, "") != 0)
            formatMessage(line, "\n\ntrigger #%d  trigger name :%s\n", i, name);
        else
            FormatToBuffer(line, 0x1000, " unknown trigger \n", 0, NULL);
        fprintf(file, line);
        const char *description = NULL;
        int descriptionId = -1;
        trigger->getDescription(&description, &descriptionId);
        if (description != NULL) {
            if (strcmp(description, "") != 0) {
                if (trigger->isObjective() == true)
                    formatMessage(line, "\n      **Description String Id:%d\n      %s\n",
                                  static_cast<long>(descriptionId), description);
                else
                    formatMessage(line, "\n      Description String Id:%d\n      %s\n",
                                  static_cast<long>(descriptionId), description);
            } else {
                FormatToBuffer(line, 0x1000, "      No Description \n", 0, NULL);
            }
        } else {
            FormatToBuffer(line, 0x1000, "      No description \n", 0, NULL);
        }
        fprintf(file, line);
        for (int j = 0; j < trigger->getConditionCount(); j++)
            trigger->getCondition(j);
        for (int j = 0; j < trigger->getEffectCount(); j++) {
            TriggerEffect *effect = trigger->getEffect(j);
            if (effect == NULL || (effect->getType() != 3 && effect->getType() != 20))
                continue;
            line[0] = '\0';
            char kind[0x100];
            kind[0] = '\0';
            FormatToBuffer(kind, 0x1000, effect->getType() == 3 ? "is chat type" : "is instructional type", 0, NULL);
            if (effect->resolve(getWorld(), NULL, NULL, NULL, NULL, NULL) == true) {
                formatText(line, "\n  effect #%d %s and is valid \n", j, kind);
            } else {
                formatText(line, "\n  effect #%d %s is not valid \n", j, kind);
            }
            fprintf(file, line);
            int value;
            if (effect->getType() == 3 && effect->getSetting(TriggerEffect::kSourcePlayer, &value) == 1) {
                line[0] = '\0';
                if (value == 0)
                    get_string(0x2776, line, 0x100);
                else if (value > 0)
                    get_string(value + 0x2864, line, 0x100);
                kind[0] = '\0';
                if (value >= 0)
                    get_string(getWorld()->m_players[value]->m_civilization.pointer->m_id + 0x27f6, kind, 0x100);
                char culture[0x100];
                culture[0] = '\0';
                formatMessage(culture, "    %s culture %s \n", line, kind);
                fprintf(file, culture);
            }
            char *message = NULL;
            if (effect->getText(&message, &value) == true) {
                line[0] = '\0';
                if (value >= 0)
                    formatMessage(line, "    *string table id :%d \n", static_cast<long>(value));
                else
                    FormatToBuffer(line, 0x1000, "    *string table id : not used \n", 0, NULL);
                fprintf(file, line);
                if (message != NULL && strcmp(message, "") != 0)
                    formatMessage(line, "    *message : %s \n", message);
                else
                    FormatToBuffer(line, 0x1000, "    *message : is not there", 0, NULL);
                fprintf(file, line);
            }
            char *sound = NULL;
            if (effect->getSound(&sound, &value) == true) {
                line[0] = '\0';
                if (value >= 0)
                    formatMessage(line, "    *sound resource id :%d \n", static_cast<long>(value));
                else
                    FormatToBuffer(line, 0x1000, "    *sound resource id : not used \n", 0, NULL);
                fprintf(file, line);
                if (sound != NULL && strcmp(sound, "") != 0)
                    formatMessage(line, "    *sound file : %s \n", sound);
                else
                    FormatToBuffer(line, 0x1000, "    *sound file : is not there\n", 0, NULL);
                fprintf(file, line);
            }
        }
    }
    fclose(file);
    return 1;
}

// 0x683130
// The units' tab's object panels hidden: the nine buttons at +0x524 (what
// they are is not settled) and the garrison's list.
void TRIBE_Screen_Sed::hideSelectedObjectPanels()
{
    for (int i = 0; i < 9; i++)
        (&unk_0x524)[i]->set_visible(0);
    m_garrisonTitle->set_visible(0);
    m_garrisonList->set_visible(0);
    m_garrisonDeleteButton->set_visible(0);
    m_garrisonDeleteLabel->set_visible(0);
}

// 0x683190
// The select tool's panels: the nine buttons hidden, the garrison's list,
// its title and its buttons shown.
void TRIBE_Screen_Sed::showGarrisonPanels()
{
    for (int i = 0; i < 9; i++)
        (&unk_0x524)[i]->set_visible(0);
    m_garrisonTitle->set_visible(1);
    m_garrisonList->set_visible(1);
    m_garrisonDeleteButton->set_visible(1);
    m_garrisonDeleteLabel->set_visible(1);
}

// 0x6831f0
// Compares at 0.85: the calls and stores are the executable's in order;
// the executable expands the localized text's helper (this build calls the
// file's static copy, which 0x67dea0's score prefers) and makes the icon's
// counted pointer from the returned one by a move.
void ScenarioEditorMapDropDownInfo::addLine(DropDownPanel *list)
{
    TextPanel::Line *line = list->CreateLine();
    String text;
    ref_ptr<ui::Drawable> icon;
    if (m_map.pointer != NULL) {
        icon = m_map.pointer->m_package->GetIcon(0, 0);
        line->m_columns[0].pointer->m_background = icon;
        text = localizedText(m_map.pointer->m_name);
    } else {
        text = m_file.pointer->m_path.m_fileName;
    }
    line->m_columns[1].pointer->text = text;
    ref_ptr<RefCounted> self(this);
    line->m_data = self;
}

// 0x683440
// 0.92: the calls and stores are the executable's in order; this build
// expands the release of the result's failure where the executable calls
// Result's destructor whole (0x42bab0).
void ScenarioEditorMapDropDownInfo::getMapFiles(const DlcOptions *options, FilePath *scriptFile,
                                                FilePath *scenarioFile)
{
    if (m_file.pointer != NULL) {
        *scriptFile = m_file.pointer->m_path;
        ref_ptr<GameFileInfo> scenario;
        if (g_scenarioFileType.pointer->findScenarioOfMap(&scenario, *scriptFile, options->m_packages))
            *scenarioFile = scenario.pointer->m_path;
    } else {
        *scriptFile = m_map.pointer->getScriptFile(options->m_dataSet.pointer);
        *scenarioFile = m_map.pointer->getScenarioFile(options->m_dataSet.pointer);
    }
}

// 0x6835e0
// The maps of a content, in a list of the editor (the groups of maps and
// those of a category other than 0 left out), then, when asked, the custom
// maps' files.
void FUN_006835e0(ref_ptr<const DlcOptions> options, DropDownPanel *list, bool customMaps)
{
    std::vector<ref_ptr<MapInfo>> maps = options.pointer->getMaps();
    for (ref_ptr<MapInfo> &map : maps) {
        if (g_randomMapGroupManager->isGroup(map.pointer->m_id))
            continue;
        ref_ptr<ScenarioEditorMapDropDownInfo> info(new ScenarioEditorMapDropDownInfo(map));
        if (map.pointer->m_settings.m_category == 0)
            info.pointer->addLine(list);
    }
    std::vector<ref_ptr<GameFileInfo>> files = g_randomMapFileType.pointer->findFiles(3);
    if (customMaps) {
        for (ref_ptr<GameFileInfo> &file : files) {
            ref_ptr<ScenarioEditorMapDropDownInfo> info(new ScenarioEditorMapDropDownInfo(file));
            info.pointer->addLine(list);
        }
    }
}
