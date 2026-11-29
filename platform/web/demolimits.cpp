// The browser demo's limits (docs/web-assets.md), for the game's own menus:
// the demo has the Conquerors trial's data and art, which hold the
// Original Game data set, the Aztecs and the Mayans, and the Yucatan map.
// The page turns them on (Module.demoMode, platform/web/demo/source.js);
// otherwise nothing here does anything. Game code is not changed: the
// limits are made on the game's own lists from outside, once, and on the
// profile and the setup screen each turn.
//
// - At start-up (once the game's version manager has its data sets): every
//   civilization but the Aztecs and the Mayans is made not playable, and
//   every map but Yucatan taken out of the Original Game's packages, so the
//   setup screen and a random choice offer only those.
// - Each turn: the profile's single-player data set is the Original Game
//   (the setup screen starts on it; the Expansions' data is not in the
//   trial), and on the setup screen the data set list is locked, and set
//   back should it ever change; its location is Yucatan, its map style
//   list locked to Standard, its ages Castle at most (the trial's data
//   draws nothing later), Wonder Race and Defend the Wonder set back to
//   Random Map.
// - Before each paint, on a page that says it has no campaigns
//   (Module.noCampaigns: a site packed without their files, site.json's
//   "noCampaigns"; the demo too): the single player list's "Campaign Menu"
//   button is hidden, and the buttons under it moved up into its place.
// - Before each paint, while the page is still fetching a game's files
//   (Module.gameFilesPending, platform/web/demo/preload.js): the setup
//   screen's Start Game button is disabled. A game started before they
//   have come reads each one by its own request, the page stopped until
//   the last. The screen's refresh enables the button again each update,
//   so it works as before once the files are there.
// - Before each paint (WebDemoBeforePaint, from window.cpp's UpdateWindow):
//   the two locks again. The setup screen's own refresh runs in the game's
//   update and unlocks both lists each time (a single player's game is the
//   player's to change), after this turn's lock: a frame painted in a turn
//   that updated showed them unlocked, and the two lists blinked.
// - Each turn: whether the main menu is the screen on top, for the page
//   (Module.onMainMenu(bool)), which then takes a click on its "Your own
//   game" sign (the Workshop button's slot, platform/web/demo/menuart.js) to
//   pick the player's folder instead.
//
// Called from WebLauncherPoll (launcher.cpp), each turn of the game's loop.

#include <windows.h>

#include <emscripten.h>

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/formfield.h"
#include "game/basegame.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/ui/mainmenuscreen.h"

EM_JS(int, WebDemoMode, (void), {
    return Module.demoMode ? 1 : 0;
});

EM_JS(int, WebGameFilesPending, (void), {
    return Module.gameFilesPending ? 1 : 0;
});

EM_JS(int, WebNoCampaigns, (void), {
    return Module.noCampaigns || Module.demoMode ? 1 : 0;
});

EM_JS(void, WebDemoMainMenu, (int top), {
    if (typeof Module.onMainMenu === 'function')
        Module.onMainMenu(top != 0);
});

namespace {
// The trial's civilizations (their numbers) and map (its type).
const int s_demoCivilizations[] = {15, 16};    // the Aztecs, the Mayans
const int s_demoMap = 27;                       // Yucatan
const int s_lastAge = 4;                        // the Castle Age (2 Dark, 3 Feudal, 5 Imperial, 6 Post-Imperial)

int s_mode = -1;            // -1 not asked yet, 0 not the demo, 1 the demo
bool s_trimmed = false;
// The maps the trim takes out, kept alive: a package's vector holds them,
// and the game keeps other pointers to them (the map table), which must not
// dangle.
std::vector<ref_ptr<MapInfo>> s_takenMaps;
int s_menuTop = -1;

bool isDemoCivilization(int id)
{
    for (int c : s_demoCivilizations)
        if (c == id)
            return true;
    return false;
}

// Every civilization but the demo's made not playable, and every map but
// its taken out of the Original Game's packages. The civilizations stay in
// the packages' lists: the game counts them there and takes the count for
// the highest civilization number (World::makeTechTreeLayout, the
// technology tree's layout), so a shorter list loses the Aztecs' tree. Not
// playable, a civilization is not offered by the setup screen, nor drawn
// for Random (GameDataSet::GetCivilizationsOf, Civilization::getPlayable);
// the technology tree still shows every civilization's tree.
void trim(GameDataSet *dataSet)
{
    int civilizations = 0, maps = 0;
    for (DlcPackage *package = dataSet->m_packages.GetFirst(); package != NULL;
         package = dataSet->m_packages.GetNext(package)) {
        for (DlcPackageCivilization *entry = package->m_civilizations.GetFirst(); entry != NULL;
             entry = package->m_civilizations.GetNext(entry)) {
            Civilization *civilization = entry->m_civilization;
            if (civilization->m_playable && !isDemoCivilization(civilization->m_id)) {
                civilization->m_playable = false;
                civilizations++;
            }
        }
        std::vector<ref_ptr<MapInfo>> kept;
        for (const ref_ptr<MapInfo> &map : package->m_maps) {
            if (map.pointer->m_id == s_demoMap)
                kept.push_back(map);
            else
                s_takenMaps.push_back(map);
        }
        maps += static_cast<int>(package->m_maps.size() - kept.size());
        package->m_maps = kept;
    }
    printf("demo: %d civilizations made not playable and %d maps taken out of the Original Game\n", civilizations, maps);
}

// The data set's list and the map style's locked: the Original Game only,
// and Standard only (Real World has no map left, and the game's check of
// the location reads past its table).
void lockLists(GameSetupScreen *setup)
{
    if (setup->m_dataSetField.pointer != NULL)
        setup->m_dataSetField.pointer->set_disabled(true);
    if (setup->m_mapStyleDropDown.get() != NULL)
        static_cast<DropDownPanel *>(setup->m_mapStyleDropDown.get())->SetDisabled(true);
}
}

// The main menu's open list without its "Campaign Menu" button (the text
// 11251, the single player list's second): hidden, and each button under
// it moved up by the 50 pixels the list gives a button. Done once for a
// list: a hidden button is left alone.
static void hideCampaigns(MainMenuScreen *menu)
{
    const char *label = g_localization != NULL ? g_localization->GetString("11251") : NULL;
    if (label == NULL || label[0] == '\0')
        return;
    for (Handle<Panel> &entry : menu->m_subMenuButtons) {
        ButtonPanel *button = static_cast<ButtonPanel *>(entry.get());
        if (button == NULL || button->m_visible == 0 || strcmp(button->m_states[0].text1.cString(), label) != 0)
            continue;
        ui::Rect gone = button->get_rect();
        button->set_visible(0);
        for (Handle<Panel> &other : menu->m_subMenuButtons) {
            Panel *under = other.get();
            if (under == NULL || under == button)
                continue;
            ui::Rect rect = under->get_rect();
            if (rect.y > gone.y) {
                rect.y -= 50;
                under->set_rect(rect);
            }
        }
        return;
    }
}

void WebDemoBeforePaint()
{
    if (g_screenStack == NULL)
        return;
    static int noCampaigns = -1;
    if (noCampaigns < 0)
        noCampaigns = WebNoCampaigns();
    ScreenPanel *top = g_screenStack->getTop();
    if (noCampaigns) {
        MainMenuScreen *menu = dynamic_cast<MainMenuScreen *>(top);
        if (menu != NULL)
            hideCampaigns(menu);
    }
    GameSetupScreen *setup = dynamic_cast<GameSetupScreen *>(top);
    if (setup != NULL && setup->m_startGameButton.get() != NULL && WebGameFilesPending())
        setup->m_startGameButton.get()->set_enabled(0);
    if (s_mode != 1 || !s_trimmed)
        return;
    if (setup != NULL)
        lockLists(setup);
}

void WebDemoPoll()
{
    if (s_mode == 0)
        return;
    if (s_mode < 0)
        s_mode = WebDemoMode();
    if (s_mode == 0 || g_gameVersionManager == NULL)
        return;
    GameDataSet *original = g_gameVersionManager->m_dataSets[0].pointer;
    if (original == NULL)
        return;
    if (!s_trimmed) {
        trim(original);
        s_trimmed = true;
    }
    if (g_playerProfileManager != NULL && g_playerProfileManager->m_profiles.pointer != NULL) {
        PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
        if (profiles->m_current >= 0 && static_cast<size_t>(profiles->m_current) < profiles->m_profiles.size()) {
            PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
            if (profile != NULL && profile->mrefSinglePlayerGameDataSet.pointer != original)
                profile->mrefSinglePlayerGameDataSet = original;
        }
    }
    if (g_screenStack == NULL)
        return;
    ScreenPanel *top = g_screenStack->getTop();
    GameSetupScreen *setup = dynamic_cast<GameSetupScreen *>(top);
    if (setup != NULL) {
        GameOptions *options = setup->getGameOptions().pointer;
        if (options != NULL && options->mrefDlcOptions.pointer != NULL &&
            options->mrefDlcOptions.pointer->m_dataSet.pointer != original) {
            printf("demo: the setup screen's data set set back to the Original Game\n");
            setup->setDataSet(original, NULL);
        }
        lockLists(setup);
        // The location: Yucatan, the only map left (the game's default,
        // Arabia, is not in the trial), through the screen's refresh.
        if (options != NULL && options->getUserChosenMapType() != s_demoMap) {
            options->setUserChosenMapType(s_demoMap);
            setup->onSettingsChanged();
        }
        // The ages: the trial's data has pictures up to the Castle Age only
        // (an Imperial town centre is drawn as nothing), so a game starts
        // at most in the Castle Age and ends there ("Standard" is the
        // Imperial Age). Wonder Race (7) ends in the Imperial Age and
        // Defend the Wonder (8) starts after it: both go back to Random
        // Map, through the game type's handler.
        if (options != NULL && (options->mGameMode == 7 || options->mGameMode == 8)) {
            printf("demo: game type %d needs the Imperial Age; Random Map\n", options->mGameMode);
            static_cast<DropDownPanel *>(setup->m_gameTypeDropDown.get())->SetChoiceByValue(0);
            setup->setGameType();
        }
        if (options != NULL && options->mStartingAge > s_lastAge)
            setup->setStartingAge(s_lastAge);
        if (options != NULL && (options->mEndingAge == 0 || options->mEndingAge > s_lastAge))
            setup->setEndingAge(s_lastAge);
    }
    int menuTop = top != NULL && dynamic_cast<MainMenuScreen *>(top) != NULL ? 1 : 0;
    if (menuTop != s_menuTop) {
        s_menuTop = menuTop;
        WebDemoMainMenu(menuTop);
    }
}
