// The page's launcher (docs/web-assets.md): with a launch asked for by the
// page (window.__launch, or the URL's ?launch=skirmish&...), the game goes
// from the main menu straight into a single-player random-map game, as the
// Single Player > Standard Game button and the setup screen's own handlers
// would set it up, and the setup screen's Start Game (launchGame).
//
// Called from PeekMessageW (window.cpp) each turn of the game's loop; does
// nothing when no launch is asked for, so the normal path is unchanged.
// Game code is not changed: the demo's limits (civilizations, map, data
// set) are the page's choice.

#include <windows.h>

#include <emscripten.h>

#include <stdio.h>

#include <algorithm>

#include "engine/core/refcounted.h"
#include "engine/ui/screenstack.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/difficulty.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/filetypes/gamefiletype.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/settings/victorytype.h"
#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/ui/mainmenuscreen.h"
#include "engine/ui/buttonpanel.h"

// The launch's settings from the page: -1 for none asked for. Keys:
// 0 asked (1 for a skirmish, 0 while the page's menu is still open: the
// game boots meanwhile and the launch waits on the main menu), 1 players
// (2..8), 2 map type (27 Yucatan), 3 difficulty (an index of
// g_difficulties, Hardest first), 4 data set, 5 resources (0 standard,
// 1 low, 2 medium, 3 high), 6 population limit (25..500), 7 game speed
// (0 slow, 1 normal, 2 fast), 8+i player i's civilization by its old
// number (15 Aztecs, 16 Mayans), 16 victory (9 standard, 1 conquest,
// 7 time limit, 8 score, 11 last man standing), 17 the victory's amount
// (time limit 3000..15000, score 4000..14000), 24+i player i's team (1 no
// team, 2..5 teams 1 to 4).
EM_JS(int, WebLaunchSetting, (int key), {
    var l = Module.__launch;
    if (l === undefined) {
        if (window.__launch === 'wait')
            return key === 0 ? 0 : -1;
        l = window.__launch || null;
        if (!l) {
            var q = new URLSearchParams(location.search);
            if (q.get('launch') === 'skirmish') {
                var num = function(name, none) { var v = q.get(name); return v === null || v === '' ? none : +v; };
                var list = function(name, none) { var v = q.get(name); return v ? v.split(',').map(Number) : none; };
                l = {players: num('players', 2), map: num('map', 27),
                     difficulty: num('difficulty', 4), dataSet: num('dataset', 0),
                     civs: list('civs', [15, 16]), teams: list('teams', []),
                     resources: num('resources', -1), population: num('population', -1),
                     speed: num('speed', -1), victory: num('victory', -1), amount: num('amount', -1)};
            }
        }
        Module.__launch = l;
    }
    if (!l) return -1;
    var get = function(v) { return v === undefined || v === null || isNaN(v) ? -1 : v | 0; };
    switch (key) {
    case 0: return 1;
    case 1: return get(l.players);
    case 2: return get(l.map);
    case 3: return get(l.difficulty);
    case 4: return get(l.dataSet);
    case 5: return get(l.resources);
    case 6: return get(l.population);
    case 7: return get(l.speed);
    case 16: return get(l.victory);
    case 17: return get(l.amount);
    }
    var c = key >= 24 ? (l.teams || []) : (l.civs || []);
    var i = key >= 24 ? key - 24 : key - 8;
    if (key >= 24)
        return i < c.length ? get(c[i]) : -1;
    return i < c.length ? c[i] | 0 : (c.length ? c[c.length - 1] | 0 : -1);
});

namespace {
int s_stage = 0;            // 0 not looked at, 1 waiting for the menu, 2 screen pushed, 3 started, 9 none
GameSetupScreen *s_screen = NULL;
int s_turns = 0;
}

// The demo's limits on the game's own menus (demolimits.cpp).
void WebDemoPoll();

// The files a game will read, told to the page (prefetch.cpp).
void WebPrefetchPoll();

void WebLauncherPoll()
{
    WebDemoPoll();
    WebPrefetchPoll();
    if (s_stage == 9 || s_stage == 3)
        return;
    if (s_stage == 0) {
        int asked = WebLaunchSetting(0);
        if (asked == 0)
            return;                 // the page's menu is still open
        s_stage = asked == 1 ? 1 : 9;
        if (s_stage == 1)
            printf("launcher: skirmish asked for\n");
        return;
    }
    if (g_screenStack == NULL)
        return;
    ScreenPanel *top = g_screenStack->getTop();
    if (s_stage == 1) {
        if (top == NULL || dynamic_cast<MainMenuScreen *>(top) == NULL)
            return;
        // Single Player > Standard Game (MainMenuScreen::showSinglePlayer's
        // first button), with the profile's data set the one asked for.
        int setId = WebLaunchSetting(4);
        GameDataSet *dataSet = g_gameVersionManager->m_dataSets[setId == 1 ? 1 : 0].pointer;
        PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
        PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
        profile->mrefSinglePlayerGameDataSet = dataSet;
        ref_ptr<GameOptions> options = profile->getSinglePlayerGameOptions();
        options.pointer->setStandardGameRules();
        {
            ref_ptr<GameFileInfo> noSavedGame;
            g_commHandler->applyGameOptions(options, noSavedGame, false);
        }
        s_screen = new GameSetupScreen(g_commHandler);
        g_screenStack->push(s_screen);
        // The Data Set list's choice (0x658340), which makes the screen again.
        s_screen->setDataSet(dataSet, NULL);
        s_stage = 2;
        s_turns = 0;
        printf("launcher: setup screen, data set %d\n", dataSet->m_id);
        return;
    }
    // s_stage 2: a few turns for the screen to settle, then the settings
    // through the screen's handlers and Start Game.
    if (top != s_screen) {
        printf("launcher: the setup screen is gone; launch dropped\n");
        s_stage = 9;
        return;
    }
    if (++s_turns < 10)
        return;
    int players = WebLaunchSetting(1);
    if (players < 2 || players > 8)
        players = 2;
    s_screen->setPlayerCount(players);
    GameOptions *options = s_screen->getGameOptions().pointer;
    for (int i = 0; i < players; i++) {
        int civ = WebLaunchSetting(8 + i);
        if (civ < 0)
            continue;
        GameOptionsPlayer &player = options->mPlayerInfo[i];
        CivilizationChoice chosen(player.mCivilizationChoice);
        chosen.setFromOldId(civ);
        player.setCivilization(chosen);
    }
    int map = WebLaunchSetting(2);
    if (map > 0)
        options->setUserChosenMapType(map);
    int difficulty = WebLaunchSetting(3);
    if (difficulty >= 0 && (unsigned)difficulty < g_difficulties.size())
        s_screen->setDifficulty(difficulty);
    // The resources, the population limit and the game speed: the values of
    // their drop-down lists' lines (gamesetuptab.cpp), each through the
    // list's handler; a value no line has is left out.
    int resources = WebLaunchSetting(5);
    if (resources >= 0 && resources <= 3)
        s_screen->setResourceLevel(resources);
    int population = WebLaunchSetting(6);
    if (population >= 25 && (population <= 200 ? population % 25 == 0
                             : population == 250 || population == 300 || population == 400 || population == 500))
        s_screen->setPopulationLimit(population);
    int speed = WebLaunchSetting(7);
    if (speed >= 0 && speed <= 2)
        s_screen->setGameSpeed(speed);
    // The victory: one of the game mode's kinds (a random map's are 9, 1, 7,
    // 8, 11), then its amount, one of the kind's own choices.
    int victory = WebLaunchSetting(16);
    if (victory >= 0 && (unsigned)victory < g_victoryTypes.size()) {
        const std::vector<int> &kinds = g_gameModes[options->mGameMode].pointer->m_victoryTypes;
        if (std::find(kinds.begin(), kinds.end(), victory) != kinds.end()) {
            s_screen->setVictoryType(victory);
            const VictoryAmountType *amounts = g_victoryTypes[victory].pointer->m_amounts.pointer;
            if (amounts != NULL && !amounts->m_choices.empty()) {
                int amount = WebLaunchSetting(17);
                int chosen = amounts->m_choices.front().m_value;
                for (size_t c = 0; c < amounts->m_choices.size(); c++)
                    if (amounts->m_choices[c].m_value == amount)
                        chosen = amount;
                s_screen->setVictoryAmount(chosen);
            }
        }
    }
    // The teams: the player's colour-and-team button turned to the team's
    // face (team - 1: "-", 1 to 4) and its click handler (0x6590a0), which
    // reads the face.
    for (int i = 0; i < players; i++) {
        int team = WebLaunchSetting(24 + i);
        if (team < 1 || team > 5)
            continue;
        ButtonPanel *button = static_cast<ButtonPanel *>(s_screen->m_slots[i].m_teamButton.get());
        if (button == NULL)
            continue;
        button->set_state(static_cast<short>(team - 1));
        s_screen->setPlayerTeam(ScenarioPlayerIndexNoGaia(i), team - 1);
    }
    s_screen->onSettingsChanged();
    // The pointer where a player's would be: on the screen, not at its
    // corner. A pointer that never came over the canvas is at (0, 0)
    // (window.cpp's s_cursor), which is the window's top left edge, and the
    // game view's edge scrolling (RGE_Main_View::scrollAtEdge) would move
    // the view from the town centre placeStart put it on up and left into
    // the black of the unexplored map. Through the normal path the pointer
    // is left on Start Game; here it goes to the window's centre, and the
    // page's next mouse move puts it where the mouse is.
    HWND window = GetForegroundWindow();
    RECT area;
    if (window != NULL && GetClientRect(window, &area)) {
        POINT centre = {(area.left + area.right) / 2, (area.top + area.bottom) / 2};
        ClientToScreen(window, &centre);
        SetCursorPos(centre.x, centre.y);
    }
    printf("launcher: start: %d players, map %d, difficulty %d, resources %d, population %d, speed %.2f, "
           "victory %d amount %d\n",
           players, map, difficulty, options->mResourceLevel, options->mPopulationLimit, options->mGameSpeed,
           options->mVictory.m_type, options->mVictory.m_amount);
    for (int i = 0; i < players; i++)
        printf("launcher: player %d: civilization %d, team %d\n", i + 1,
               options->mPlayerInfo[i].mCivilizationChoice.getCivilizationId(),
               options->mPlayerInfo[i].mUserChosenTeam);
    s_stage = 3;
    s_screen->launchGame();
}
