// gamesetupscreen_refresh.cpp: the screen's refresh (0x65a640) and the hub
// that applies a setting and ends in it (0x657af0), the two functions of
// game/ui/gamesetupscreen/gamesetupscreen.cpp that re-read the game's and the
// comm handler's state and rewrite the screen's controls.
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp (the path the
// file's check passes, 0x64f0e0). The two functions lie between the other
// units' of the screen: 0x657af0 sits among the small
// handlers of the core, in front of 0x657ce0, and 0x65a640 after them, in
// front of 0x65aa... the setting handlers. Neither creates a control:
// 0x657af0 applies the host's or the client's state to the player list, tells
// the provider and asks the game for a refresh; 0x65a640 rewrites what the
// controls show.
//
// Reconstructed here:
//   0x657af0   the refresh/apply hub, which 28 handlers call
//   0x65a640   the refresh (16,572 bytes): re-reads the game and comm state
//              and rewrites every control's text, choice and enabled state,
//              and the eight players' lines. It creates no control.
//
// tools/compare.py: 0x657af0 0.890 (153 instructions against the
// executable's 155, every call matched), 0x65a640 (below). 0x65a640 is
// read against the executable from its start to
// the players' names and does as it does: the options and the
// controls are fetched again at each use (getGameOptions 0x655d70, and the
// handle's cast 0x426d40, as the executable calls them); only the first of
// maps 65 and 66 is listed and only the maps after the random map groups are
// sorted; the rollover texts are the lists' own (+0xcc of the list); the
// victory's lines carry no null test; the check boxes are enabled and shown
// through their form fields' virtuals, the positions' box as the scenario
// places its teams and the teams' box not when the scenario fixes them; the
// "ready" box shows its last face; the players' name lists are compared by
// their lines' data (slot 5, equals), not by pointer, and take the colour of
// the player's state in a lobby; the file bar's text is complete/all and
// the bar shows for a person's slot. Both functions do what the executable
// does where they are written; what 0x65a640 still lacks is code the
// executable keeps in its own (bigger) frame and this translation leaves to
// the classes or has not reconstructed, and the frame offsets that follow
// from that:
//   0x47b5a0/0x47c400  a line of a list, and the first line a predicate
//                      chooses: the executable expands their bodies into the
//                      function, and here they are calls (dropdownpanel.cpp
//                      has the first; the second is a placeholder);
//   0x654d10           the name drop-down list's fill, another unit's;
//   0x60d0a0/0x607820/0x607840   the civilization a player's choice stands
//                      for: written, through GameOptions::getLocalPlayerIndex
//                      and CivilizationChoice's two numbers, and 0x47b9f0
//                      (dropdownpanel.cpp) finds the line of its value;
//   0x60e9f0           the choices of the teams and colours: written, as
//                      GameOptions::getPlayerChoices (game/settings/
//                      gameoptions.cpp); 0x644730 its list's range assign,
//                      the compiler's, which the copy of a list expands;
//   0x5960a0           a CommPlayer's name and text style: another unit's,
//                      and CommPlayerInfo (0x5960a0), in its own unit;
//   0x59dfc0           the progress of a player's files: written, in
//                      game/comm/commpregameclientstate.cpp;
//   0x655d80, 0x5a1e20, 0x61d890, 0x61d7c0, 0x5d1600, 0x61dad0, 0x662580,
//   0x5970a0:           other units' or not reconstructed; declared, not
//                      defined.
//
// Not reconstructed yet (declared below and called; the browser build needs a
// stop for each):
//   GameSetupScreen's own methods of other units: 0x656e20 (the files being
//   transferred), 0x65a560 (the mode's special options), 0x655f60 (the
//   selected location), 0x655cf0 (the local player's file states), 0x655f20
//   (the number of players), 0x65e700 (the lobby's lines) and 0x654d10 (a
//   name drop-down list's fill), and the free
//   functions 0x655d80 (a player's name), 0x5a1e20 (the host state ready),
//   0x61d890 (a map of a number), 0x61d7c0 (a map of a script file), 0x5d1600
//   (a data set's maps), 0x61dad0 (whether a mode can play a map), 0x646850
//   (the maps' partition), 0x662580 (a custom map's name), 0x5970a0 (a
//   LocalizedString's text) and 0x6165b0 (the speed of a factor).
//
// The teams' and colours' controls (0x65d998 to 0x65e104, most of the gap
// above) are written: the choices' four lists, the face of each player's
// number in that player's colour, the chosen face, the colour's and the
// team's buttons and their texts.

#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/ui/gamesetupscreen/gamesetupmaps.h"

#include <stddef.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <new>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/core/strformat.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/formfield.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/progressbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayerinfo.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/victorytype.h"
#include "game/settings/mapinfo.h"
#include "game/ui/gamesetupscreen/maplocationdropdowndata.h"
#include "game/ui/gamesetupscreen/playernamedropdowndata.h"
#include "keptoutofline.h"

// Whether a value is one of a list of values. Inline: the tests of the
// players' states expand it; the list is a temporary array the loop runs
// through, which leaves the functions without a stack cookie. (The same
// helper as game/comm/commhandler/commhandler.cpp's.)
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// The Game tab's check boxes are form fields (engine/ui/formfield.h), kept
// in the screen's counted pointers.
#define FIELD(handle) (reinterpret_cast<ui::FormFieldButton *>((handle).pointer))

// The maps of the location's list, the groups of random maps first and the
// others by name: gamesetupmaps.h (the instances are gamesetuptab.cpp's).

// The speed of a game speed's factor (0x6165b0).
int findGameSpeed(float speed);



// The teams' and colours' choices are the game options' (0x60e9f0,
// PlayerChoices in game/settings/gameoptions.h): the faces, and for each kind
// of player the faces it may take. Its destructor is the header's implicit
// one (the executable has the compiler's out-of-line copy at 0x564fa0, which
// the refresh calls there).

// A CommPlayer's name and the style of its text, which another unit is
// writing (0x5960a0, a class of game/comm/commhandler/: its own name is not
// recovered). 0x24 bytes: a String and a TextStyle. TODO(decomp): re-point
// this at the real declaration when that lands.


// The options of the custom map list (0x88c/0x890: the screen's own vector).


// The localized text of a number of the string tables, or "" (-2, or no such
// text). Inline: the executable expands it at every use.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The localized text of a LocalizedString: its own text, its number's or its
// key's, "" for none. Inline.
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *localized = g_localization->GetString(text.m_keyOrText.cString());
    return localized != NULL ? localized : "";
}

// The text of a LocalizedString as the screen's panels show it: its own
// text, its number's (StyledPanel::GetString, 0x48d2e0, called), its key's,
// "" for none. Inline: the victory's lists expand it.
static inline const char *panelText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *localized = g_localization->GetString(text.m_keyOrText.cString());
    return localized != NULL ? localized : "";
}

// A help assigned as the executable assigns it: made, then copied in
// (String's copy assignment, 0x432970), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// The localized text of a key of the string tables, or "". Inline.
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// 0x657af0
//
// The game has a custom scenario or campaign (the mode is 3) and this player
// may change it: the file's CRC is taken again, and the options' file and the
// players' lists follow it. Then, a single player game is validated and
// refreshed; a multiplayer one tells the provider and the screen's status.
void GameSetupScreen::onSettingsChanged()
{
    GameOptions *options = getGameOptions().pointer;
    if (options->mGameMode == 3 && isSinglePlayerOrHost()) {
        ref_ptr<RefCounted> scenario(options->mrefScenarioServer);
        unsigned int crc = 0;
        (void)options->mCustomScenarioOrCampaignFile.m_filePath.getCrc32(&crc);
        UniqueFile currentFile(options->mCustomScenarioOrCampaignFile.m_filePath, crc);
        bool changed = false;
        if (options->mCustomScenarioOrCampaignFile.m_crc != currentFile.m_crc
            || options->mCustomScenarioOrCampaignFile.m_filePath.m_storagePoint
                   != currentFile.m_filePath.m_storagePoint
            || !(currentFile.m_filePath.m_fileName == options->mCustomScenarioOrCampaignFile.m_filePath.m_fileName)) {
            options->mCustomScenarioOrCampaignFile = currentFile;
            changed = true;
        }
        if ((scenario.pointer == NULL || changed)
            && !loadScenarioFile(currentFile))
            options->setGameMode(0);
    }
    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        getGameOptions().pointer->makeValid();
        refreshControls();
    } else {
        if (isMultiplayerHost())
            m_comm->sendHostStateIfChanged();
        if (getGameOptions().pointer->mMultiPlayerKind == 1)
            sendClientState();
    }
}

// Whether a scenario's teams are fixed: locked, or two players or fewer.
static __forceinline bool teamsLockedOrFew(TribeScenario *scenario)
{
    return scenario->m_teamsLocked != 0 || scenario->getActivePlayerCount().m_value <= 2;
}

// GameOptions::getDlcOptions (0x5036f0) as the executable expands it in
// 0x65a640: its returned copy is a temporary tracked by a flag bit.
static __forceinline ref_ptr<const DlcOptions> dlcOptionsOf(const GameOptions *options)
{
    return options->mrefDlcOptions;
}

// A kind of victory as the executable reads it in 0x65a640's list: a copy
// returned by an inline getter, tracked by a flag bit.
static __forceinline ref_ptr<VictoryType> victoryTypeOf(int type)
{
    return g_victoryTypes[type];
}

// The game's mode as the executable reads it in 0x65a640: a copy returned
// by an inline getter, tracked by a flag bit.
static __forceinline ref_ptr<const GameMode> gameModeOf(const GameOptions *options)
{
    return g_gameModes[options->mGameMode];
}

// 0x65a640, 0x653d50 (lambda), 0x653df0 (lambda)
// 0.776. The 9 helps are copied in as
// the executable copies them (copyAssign; 25 String copy assignments on
// both sides, 3,895 instructions to its 3,890) and the restored
// game's name is read at each of the 5 places the executable reads it
// (once would move only the frame's slots and order, not what is
// called or read). Screens' bar 0.90: below it, layout only as far as read.
// The selected location is declared and then
// copy-assigned from getScenario() (the executable copies the returned
// pointer and releases the temporary), the title's font chosen by an if
// (the executable pushes 11 or 1 from two branches; still selected here),
// and the computer players' rating prefix (the statistics' slot 22)
// called.
// The partition 0x646850 is called with its
// predicate and iterator tag as the executable pushes them (that function
// exact); the end pointer is still computed from the size here
// where the executable passes the vector's end (portable code has no
// unwrapped end), and the frame moves (layout only).
// The other maps are sorted through the executable's own sort
// instance 0x646f10 (gamesetuptab.cpp) by the names the list shows, which
// gives the executable's order. The
// end taken as &maps.back() + 1 (the executable's _Mylast) moved nothing
// and the end stays computed from the size.
// By first divergence of the exception states:
// the scenario held in a local made from the returned temporary's pointer
// (states 2 to 4); the data set options' and the game mode's and the
// victories' copies come from inline getters, each tracked by a flag bit
// (dlcOptionsOf, gameModeOf, victoryTypeOf; the mode's copy let go at once,
// its bare pointer kept); the custom map's file copied straight into the
// lambda's capture; a victory's name assigned from one String. States now
// match to 0x5c. Left: the executable's states 0 and 1, with no action, in
// the chosen mod's block (two tries: two ref_ptr locals, two temporaries;
// neither gives them), so this build's are numbered two lower; the real
// person's choice's states 0x5c/0x5d (its constructor's arguments); the
// block order (order 0.55).
void GameSetupScreen::refreshControls()
{
    // The countdown's start, which the start button's state reads.
    int countdown = m_countdownStartTime;

    // The mod the player chose in the Game tab: when a new one has been
    // picked, the dialog that downloaded it is closed and the mod is made
    // the game's; the data sets are rebuilt behind it.
    if (m_isDownloadingMod) {
        ModPackage *mod = g_modManager->getModByWorkshopId(m_modWorkshopId, 0);
        if (mod != NULL) {
            g_panelSystem->deletePanel("WorkshopTransferDialog");
            m_clientState.m_datFileCrc = mod->getDataChecksum();
            g_modManager->setModInUse(mod);
            m_isDownloadingMod = false;
            g_gameVersionManager->RefreshModDataSets();
        }
    }

    // Whether this player may change the game at all: not while a file is
    // being transferred, while the game counts down, while a saved game is
    // being restored or once this player is ready. A player of somebody
    // else's lobby may not either.
    bool transferring = isTransferringFiles();
    bool busy = transferring || countdown != 0 || m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0 || m_clientState.m_isReady;
    bool editable = busy;
    bool locked;
    if (busy)
        locked = true;
    else
        locked = isMultiplayerClient();

    // The game's options and the screen's selected location (a counted
    // pointer, watched below), then the mode's special options.
    // (Declared, then assigned: the executable copies the returned pointer
    // into it and releases the temporary.)
    GameOptions *options = getGameOptions().pointer;
    int gameMode = options->mGameMode;
    ref_ptr<RefCounted> location(getScenario().pointer);
    updateRowVisibility();

    // The lobby's title: the game's title, in the larger font once the title
    // is long. The reset button and the tech tree's icon follow the state;
    // the game type's field follows whether the game may change.
    static_cast<TextPanel *>(m_gameTitleText.get())->set_text(options->mGameTitle);
    ui::Font *titleFont;
    if (strlen(options->mGameTitle.cString()) > 0x19)
        titleFont = g_fontManager->GetFont(11);
    else
        titleFont = g_fontManager->GetFont(1);
    static_cast<TextPanel *>(m_gameTitleText.get())->set_font(titleFont);
    m_resetButton.get()->set_enabled(!locked);
    m_techTreeButton.get()->set_enabled(!m_clientState.m_isReady && !m_isStarting);
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        m_dataSetField.pointer->set_disabled(locked);

    // The map's description: while this player receives the game's files it
    // shows how far each one got; otherwise, in the mode that plays a custom
    // scenario, the scenario's file, and nothing in the other modes.
    if (transferring && !m_comm->IsHost()) {
        static_cast<Panel *>(m_scenarioFileText.get())->set_visible(1);
        std::vector<FileTransferStatus> statuses = getFileStatuses();
        String text;
        for (std::vector<FileTransferStatus>::const_iterator status = statuses.begin(); status != statuses.end();
             ++status) {
            String percent("%d%%", status->m_progressOrNegative1IfError);
            text += " " + status->m_uniqueFile.m_filePath.m_fileName + ":" + percent;
        }
        static_cast<TextPanel *>(m_scenarioFileText.get())
            ->set_text(text.cString(), std::vector<TextFontChange>());
    } else if (gameMode == 3) {
        static_cast<Panel *>(m_scenarioFileText.get())->set_visible(1);
        static_cast<TextPanel *>(m_scenarioFileText.get())
            ->set_text(options->mCustomScenarioOrCampaignFile.m_filePath.m_fileName.cString(),
                       std::vector<TextFontChange>());
    } else {
        static_cast<Panel *>(m_scenarioFileText.get())->set_visible(0);
    }

    // The button beside the location opens the custom scenario's file: only
    // a game of that mode that may be changed has it.
    m_selectScenarioButton.get()->set_visible(!locked && gameMode == 3 && getScenario().pointer != NULL);
    m_selectScenarioButton.get()->set_enabled(!locked);

    // The game type: the mode's line, chosen, and the list disabled as the
    // state says.
    bool gameTypeChanged = static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->GetChoiceValue() != options->mGameMode;
    if (gameTypeChanged)
        static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->SetChoiceByValue(options->mGameMode);
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->SetDisabled(locked);

    // The map style and the location's list. The list is the data set's
    // maps, the groups of random maps first, and only those the mode can
    // play; a custom map has its own list (below). Both are made again when
    // the style or the game type changed.
    int style = options->getMapStyle();
    bool styleChanged = style != static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->GetChoiceValue();
    if (styleChanged || gameTypeChanged) {
        static_cast<DropDownPanel *>(m_locationDropDown.get())->ClearChoice();
        if (style != -1) {
            static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->SetChoiceByValue(style);
            if (style != 2) {
                const MapInfo *chosen = getMapInfo(options->getMapType());
                if (chosen == NULL)
                    chosen = getMapInfo(13);
                MapSettings settings = chosen->m_settings;
                static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->SetChoiceByValue(settings.m_category);

                std::vector<ref_ptr<MapInfo> > maps = dlcOptionsOf(options).pointer->getMaps();
                // Only the first of the maps 65 and 66 is listed: any later
                // one is erased (0x65ad35).
                bool seen = false;
                for (std::vector<ref_ptr<MapInfo> >::iterator it = maps.begin(); it != maps.end();) {
                    int id = it->pointer->m_id;
                    if (id == 0x41 || id == 0x42) {
                        if (seen) {
                            it = maps.erase(it);
                            continue;
                        }
                        seen = true;
                    }
                    ++it;
                }
                // The groups of random maps first, in their order; the other
                // maps after them sorted by the names the list shows (not
                // by their numbers, which the executable does not
                // do), std::sort's instance called as the executable calls it.
                ref_ptr<MapInfo> *mapsEnd = maps.data() + maps.size();
                ref_ptr<MapInfo> *groupsEnd = FUN_00646850(maps.data(), mapsEnd, IsRandomMapGroup(),
                                                          std::bidirectional_iterator_tag());
                FUN_00646f10(groupsEnd, mapsEnd, mapsEnd - groupsEnd, mapNameLess());
                for (std::vector<ref_ptr<MapInfo> >::const_iterator it = maps.begin(); it != maps.end(); ++it) {
                    if (!it->pointer->isChoosable(settings.m_category, options->mGameMode, options->mMultiPlayerKind == 1))
                        continue;
                    String name(localizedText(it->pointer->m_name));
                    int id = it->pointer->m_id;
                    TextPanel::Line *line = static_cast<DropDownPanel *>(m_locationDropDown.get())->CreateLine();
                    line->m_columns[0].pointer->text = String(name.cString());
                    line->set_data(new MapLocationDropDownData(id));
                    copyAssign<PanelHelp>(line->m_help, PanelHelp(String(localizedText(it->pointer->m_description)), 35));
                }
            }
        }
    }
    static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->SetDisabled(locked);
    {
        int show = !transferring && style != -1;
        static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->set_visible(show);
        m_mapStyleLabel.get()->set_visible(show);
    }

    // The custom maps: the screen's own list of them (0x88c/0x890). The
    // location's lines are made again from it when they changed.
    if (style == 2) {
        unsigned int count = m_customMaps.size(); // unsigned: the executable's jbe/jb
        bool same = static_cast<DropDownPanel *>(m_locationDropDown.get())->GetLineCount() == count;
        if (same) {
            for (unsigned int i = 0; i < count; i++) {
                ref_ptr<MapLocationDropDownData> data =
                    static_cast<DropDownPanel *>(m_locationDropDown.get())->GetLineData<MapLocationDropDownData>(i);
                if (data.pointer != m_customMaps[i].pointer) {
                    same = false;
                    break;
                }
            }
        }
        if (!same) {
            static_cast<DropDownPanel *>(m_locationDropDown.get())->ClearChoice();
            for (std::vector<ref_ptr<RefCounted> >::iterator it = m_customMaps.begin(), itEnd = m_customMaps.end(); it != itEnd; ++it)
                static_cast<DropDownPanel *>(m_locationDropDown.get())
                    ->AddDataLine(static_cast<const MapLocationDropDownDataCustom *>(it->pointer)->getName(), *it);
        }
        // The custom map the options have is chosen (0x644d70 makes the
        // function; its body is 0x653df0).
        // (The executable copies the file straight into the function's
        // capture.)
        static_cast<DropDownPanel *>(m_locationDropDown.get())->ChoiceFromListSelection([file = options->mCustomRandomMapFile](const TextPanel::Line *line) {
            ref_ptr<RefCounted> data = line->m_data;
            return static_cast<MapLocationDropDownDataCustom *>(data.pointer)->m_mapFile == file;
        });
    } else if (style != -1) {
        // The map type the options have is chosen (its body is 0x653d50).
        int mapType = options->getMapType();
        static_cast<DropDownPanel *>(m_locationDropDown.get())->ChoiceFromListSelection([mapType](const TextPanel::Line *line) {
            ref_ptr<RefCounted> data = line->m_data;
            return static_cast<MapLocationDropDownData *>(data.pointer)->m_mapType == mapType;
        });
    }
    static_cast<DropDownPanel *>(m_locationDropDown.get())->SetDisabled(locked);
    {
        int show = gameMode != 3 && !transferring;
        static_cast<DropDownPanel *>(m_locationDropDown.get())->set_visible(show);
        m_locationLabel.get()->set_visible(show);
    }

    // The map size, and the list's rollover. Both only in a mode that may
    // use a map size; the label follows.
    static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->SetChoiceByValue(options->mMapSize);
    static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->SetDisabled(locked);
    {
        int show = gameMode != 3 && m_mapSizeVisible != 0;
        static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->set_visible(show);
        copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_mapSizeDropDown.get())->m_rolloverHelp,
            PanelHelp(String(show ? localizedText(0x762a) : ""), 35));
        static_cast<TextPanel *>(m_mapSizeLabel.get())->set_visible(show);
    }

    // The victory condition, when the mode's kinds changed: one line per
    // kind, the list and its label shown when there is a choice.
    // The count read once (endgreedy --size: 0.743).
    // (The executable keeps the bare pointer of a copy it lets go at once.)
    const GameMode *mode = gameModeOf(options).pointer;
    if (m_victoryListNeedsRebuild != 0) {
        static_cast<DropDownPanel *>(m_victoryDropDown.get())->ClearChoice();
        const std::vector<int> &kinds = getGameOptions().pointer->mMultiPlayerKind != 0
                                            ? mode->m_multiplayerVictoryTypes
                                            : mode->m_victoryTypes;
        for (unsigned int i = 0, iCount = kinds.size(); i < iCount; i++) {
            ref_ptr<VictoryType> kind = victoryTypeOf(kinds[i]);
            TextPanel::Line *line = static_cast<DropDownPanel *>(m_victoryDropDown.get())->CreateLine();
            line->m_columns[0].pointer->text = String(panelText(kind.pointer->m_name));
            line->m_value = kind.pointer->m_id;
            copyAssign<PanelHelp>(line->m_help, PanelHelp(String(panelText(kind.pointer->m_description)), 35));
        }
        unsigned int count = kinds.size();
        ref_ptr<VictoryType> chosen = g_victoryTypes[options->mVictory.m_type];
        int show = count > 1;
        static_cast<DropDownPanel *>(m_victoryDropDown.get())->set_visible(show);
        copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_victoryDropDown.get())->m_rolloverHelp,
            PanelHelp(String(count > 1 ? localizedText(0x762c) : ""), 35));
        m_victoryLabel.get()->set_visible(show);
        if (count > 1)
            static_cast<DropDownPanel *>(m_victoryDropDown.get())->SetChoiceByValue(chosen.pointer->m_id);
        m_victoryListNeedsRebuild = 0;
        m_victoryAmountListNeedsRebuild = 1;
    }
    if (DropDownPanel *victory = static_cast<DropDownPanel *>(m_victoryDropDown.get()))
        victory->SetDisabled(locked);

    // The last row: the chosen kind of victory's own choices (0x7f0 and its
    // label 0x7e4). The row is only there in a mode with more than one kind
    // of victory and when the kind has choices.
    bool hasChoices = false;
    if (m_victoryAmountListNeedsRebuild != 0) {
        const std::vector<int> &kinds = getGameOptions().pointer->mMultiPlayerKind != 0
                                            ? mode->m_multiplayerVictoryTypes
                                            : mode->m_victoryTypes;
        unsigned int count = kinds.size();
        copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->m_rolloverHelp, PanelHelp(String(""), 35));
        if (count > 1) {
            ref_ptr<VictoryType> kind = g_victoryTypes[options->mVictory.m_type];
            m_victoryAmountLabel.get()->set_visible(kind.pointer->m_amounts.pointer != NULL);
            static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->set_visible(kind.pointer->m_amounts.pointer != NULL);
            static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->ClearChoice();
            if (kind.pointer->m_amounts.pointer != NULL) {
                hasChoices = true;
                static_cast<TextPanel *>(m_victoryAmountLabel.get())
                    ->set_text(kind.pointer->m_amounts.pointer->m_title.GetText(), std::vector<TextFontChange>());
                copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->m_rolloverHelp,
                    PanelHelp(String(kind.pointer->m_amounts.pointer->m_rollover.GetText()), 35));
                const std::vector<VictoryChoice> &choices = kind.pointer->m_amounts.pointer->m_choices;
                for (std::vector<VictoryChoice>::const_iterator choice = choices.begin(); choice != choices.end();
                     ++choice) {
                    int value = choice->m_value;
                    static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->AddLine(panelText(choice->m_text), value);
                }
                static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->SetChoiceByValue(options->mVictory.m_amount);
            }
        }
        static_cast<DropDownPanel *>(m_victoryAmountDropDown.get())->set_visible(count > 1 && hasChoices);
        m_victoryAmountLabel.get()->set_visible(count > 1 && hasChoices);
        m_victoryAmountListNeedsRebuild = 0;
    }
    if (DropDownPanel *lastRow = static_cast<DropDownPanel *>(m_victoryAmountDropDown.get()))
        lastRow->SetDisabled(locked);

    // The treaty length.
    static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->SetChoiceByValue(options->mTreatyLength);
    static_cast<DropDownPanel *>(m_treatyLengthDropDown.get())->SetDisabled(locked);

    // The difficulty, the resources, the two ages, the team mode, the
    // starting age's line, the population and the speed.
    static_cast<DropDownPanel *>(m_difficultyDropDown.get())
        ->SetChoiceByValue(ref_ptr<const Difficulty>(options->mrefDifficulty).pointer->m_id);
    static_cast<DropDownPanel *>(m_difficultyDropDown.get())->SetDisabled(locked);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->SetChoiceByValue(options->mResourceLevel);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->SetDisabled(locked);
    static_cast<DropDownPanel *>(m_resourcesDropDown.get())->set_visible(m_resourcesVisible);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_resourcesDropDown.get())->m_rolloverHelp,
        PanelHelp(String(m_resourcesVisible ? localizedText(0x7632) : ""), 35));
    static_cast<TextPanel *>(m_resourcesLabel.get())->set_visible(m_resourcesVisible);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->SetChoiceByValue(options->mStartingAge);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->SetDisabled(locked);
    static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->set_visible(m_startingAgeVisible);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_startingAgeDropDown.get())->m_rolloverHelp,
        PanelHelp(String(m_startingAgeVisible ? localizedText(0x7631) : ""), 35));
    static_cast<TextPanel *>(m_startingAgeLabel.get())->set_visible(m_startingAgeVisible);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->SetChoiceByValue(options->mEndingAge);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->SetDisabled(locked);
    static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->set_visible(m_endingAgeVisible);
    copyAssign<PanelHelp>(static_cast<DropDownPanel *>(m_endingAgeDropDown.get())->m_rolloverHelp,
        PanelHelp(String(m_endingAgeVisible ? localizedText(0x7630) : ""), 35));
    static_cast<TextPanel *>(m_endingAgeLabel.get())->set_visible(m_endingAgeVisible);
    static_cast<DropDownPanel *>(m_revealMapDropDown.get())->SetChoice(options->mVisibility);
    static_cast<DropDownPanel *>(m_revealMapDropDown.get())->SetDisabled(locked);
    static_cast<DropDownPanel *>(m_populationDropDown.get())->SetChoiceByValue(options->mPopulationLimit);
    static_cast<DropDownPanel *>(m_populationDropDown.get())->SetDisabled(locked);
    {
        int speed = findGameSpeed(options->mGameSpeed);
        static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->SetChoiceByValue(speed < 2 ? speed : 2);
        static_cast<DropDownPanel *>(m_gameSpeedDropDown.get())->SetDisabled(locked);
    }
    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        static_cast<DropDownPanel *>(m_playerCountDropDown.get())->SetChoiceByValue(options->mNumPlayersExcludingGaia);
        static_cast<DropDownPanel *>(m_playerCountDropDown.get())->SetDisabled(locked || gameMode == 3);
    }

    // The check boxes, each a form field: the field enabled while the game
    // may change, its box showing the option. The positions' box is shown
    // as the scenario places its teams in the mode that plays one; the
    // teams' box may only change in a kind of victory that allows it and
    // when the scenario does not fix the teams (it locks them or has two
    // players or fewer).
    FIELD(m_teamTogetherField)->set_enabled(!locked);
    if (getScenario().pointer != NULL && gameMode == 3)
        FIELD(m_teamTogetherField)->set_visible(
            static_cast<TribeScenario *>(getScenario().pointer)->m_randomStartPoints == 1);
    else
        FIELD(m_teamTogetherField)->set_visible(gameMode != 3);
    static_cast<ButtonPanel *>(FIELD(m_teamTogetherField)->m_control.get())->set_state(!options->mRandomizePositions);
    FIELD(m_teamTogetherField)->set_enabled(!locked);
    if (m_lockTeamsField.pointer != NULL) {
        ref_ptr<VictoryType> kind = g_victoryTypes[options->mVictory.m_type];
        int allowsLockedTeams = kind.pointer->m_allowsLockedTeams;
        static_cast<ButtonPanel *>(FIELD(m_lockTeamsField)->m_control.get())->set_state(options->mTeamsLocked);
        bool teamsFixed = false;
        // One scenario read for both tests (callscan: not read
        // again before the count).
        if (gameMode == 3 && getScenario().pointer != NULL)
            teamsFixed = teamsLockedOrFew(static_cast<TribeScenario *>(getScenario().pointer));
        FIELD(m_lockTeamsField)->set_enabled(allowsLockedTeams != 0 && !teamsFixed && !locked);
    }
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        static_cast<ButtonPanel *>(FIELD(m_lockSpeedField)->m_control.get())->set_state(options->mSpeedLocked);
        FIELD(m_lockSpeedField)->set_enabled(!locked);
    }
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        static_cast<ButtonPanel *>(FIELD(m_allowCheatsField)->m_control.get())->set_state(options->mCheatsEnabled);
        FIELD(m_allowCheatsField)->set_enabled(!locked);
    }
    static_cast<ButtonPanel *>(FIELD(m_allTechsField)->m_control.get())
        ->set_state(getGameOptions().pointer->mFullTechTreeEnabled);
    FIELD(m_allTechsField)->set_enabled(!locked);
    static_cast<ButtonPanel *>(FIELD(m_recordGameField)->m_control.get())
        ->set_state(getGameOptions().pointer->mRecordGameEnabled);
    FIELD(m_recordGameField)->set_enabled(!locked);

    // The "I am ready" box: its last face once this player is ready, face 0
    // before; a box that a transfer does not let the player use.
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        static_cast<ButtonPanel *>(m_readyCheckBox.get())
            ->set_state(m_clientState.m_isReady ? static_cast<ButtonPanel *>(m_readyCheckBox.get())->m_stateCount - 1 : 0);
        m_readyCheckBox.get()->set_enabled(!transferring);
    }

    // The start button: the host may start once every player is ready and
    // the countdown is over; this player may in a single player game once
    // the countdown is over.
    if (isMultiplayerHost()) {
        bool ready = m_comm->m_hostState2.isEveryoneReady();
        bool start = m_clientState.m_isReady && countdown == 0 && !transferring && ready;
        m_startGameButton.get()->set_enabled(start);
    } else if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        m_startGameButton.get()->set_enabled(countdown == 0);
    }

    // The lobby's lines, the game's own victory list and the players.
    refreshCivilizationLists();
    // The teams and colours the players may choose, which the game's options
    // make (0x60e9f0).
    PlayerChoices choices = options->getPlayerChoices();
    ScenarioPlayerIndexNoGaia players = getPlayerCount();
    int playerCount = players.m_value;
    int hostPlayer = m_comm->getHostPlayerIndex().m_value;
    // Which players this computer plays (1) and which it does not (0), one
    // number per player (0x659cc0). The colours' and the team's controls read
    // it (0x65dee3, 0x65e015).
    int localPlayers[8];
    markLocalPlayers(localPlayers, playerCount);

    // Each player's line: the name's drop-down list and its choice, the
    // hourglass that shows whose turn it is, and the line's visibility.
    for (int i = 0; i < playerCount && i < 8; i++) {
        GameOptionsPlayer *player = &options->mPlayerInfo[i];
        GameSetupPlayerSlot &slot = m_slots[i];
        int humanity = player->mHumanity;
        CommHandler *comm = m_comm;
        // The civilization's list is shown for the states {2,4,6}, and a
        // choice is only made for the states {2,0,4,6} (a closed slot has
        // none).
        bool choosesCivilization = isOneOf(humanity, {2, 0, 4, 6});
        bool civilizationListVisible = isOneOf(humanity, {2, 4, 6});
        bool isAi = isOneOf(humanity, {2, 3, 6});
        // The index of this computer's player, read again for each line
        // (0x5836c0).
        bool mine = comm->getLocalPlayerIndex().m_value == i && isOneOf(player->mHumanity, {2, 3, 6});
        // Whether the player's state is 4 and the host's own (0x657010): its
        // civilization and its colour are this computer's to change.
        bool stateFourMine = humanity == 4 && isSinglePlayerOrHost();
        bool aiPresent = comm->m_hostState2.m_preGameClientStates[i + 1].m_isInLobby || !isOneOf(humanity, {2, 3, 6});

        // The hourglass turns behind the player whose computer runs it.
        bool waiting = false;
        if (getGameOptions().pointer->mMultiPlayerKind == 1)
            waiting = isOneOf(player->mHumanity, {2, 3, 6}) && !aiPresent;
        slot.m_hourglassPicture.get()->set_visible(waiting);

        // The player's name's list: a person of this computer in a single
        // player game, a computer player or an open or closed slot of a
        // lobby.
        std::vector<ref_ptr<PlayerNameDropDownData> > names;
        if (options->mMultiPlayerKind == 0) {
            if (i == 0) {
                String name = getLocalPlayerName(false);
                names.push_back(new PlayerNameDropDownDataRealPerson(name, name, m_comm->getLocalSteamId()));
            }
            addAiNames(names, NULL);
        } else if (options->mMultiPlayerKind == 1) {
            if (isAi) {
                String aiName;
                if (mine) {
                    // The player's rating as its prefix (the statistics'
                    // slot 22, by comm player).
                    aiName = String("[%d] ", m_comm->m_provider->m_stats->getPlayerRating(CommPlayerIndexIncludingGaia(i + 1)));
                }
                String playerName(player->mHumanPlayerName);
                names.push_back(
                    new PlayerNameDropDownDataRealPerson(aiName + playerName, playerName, player->mSteamId));
            }
            // Every slot of a lobby can be opened; any but the host's own
            // can be closed or given to a computer player (the executable
            // goes on from the person's line to the open one at 0x65d4f3,
            // and skips the closed line and the computer players' names
            // when the slot is the host's, 0x65d590 and 0x65d63f; this
            // build gave a person's slot neither line and the host's slot
            // the computer players' names).
            names.push_back(new PlayerNameDropDownDataOpen());
            if (hostPlayer != i)
                names.push_back(new PlayerNameDropDownDataClosed());
            if (hostPlayer != i)
                addAiNames(names, m_comm->IsHost() ? NULL : player);
        }

        // The list is made again when its lines stand for other choices.
        // (Each line's data is asked whether it is the same choice, slot 5.)
        int lineCount = static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->GetLineCount();
        bool same = lineCount == static_cast<int>(names.size());
        if (same) {
            for (unsigned int n = 0; n < static_cast<unsigned int>(lineCount); n++) {
                ref_ptr<PlayerNameDropDownData> line =
                    static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->GetLineData<PlayerNameDropDownData>(n);
                if (!line.pointer->equals(names[n].pointer)) {
                    same = false;
                    break;
                }
            }
        }
        if (!same) {
            static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->ClearChoice();
            for (unsigned int n = 0; n < names.size(); n++) {
                String name = names[n].pointer->getName();
                static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->AddDataLine(name, ref_ptr<RefCounted>(names[n].pointer));
            }
        }

        // The choice: the line that stands for this player.
        int line = static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->FindLine([player](const TextPanel::Line *const &choice) {
                           const PlayerNameDropDownData *data =
                               static_cast<const PlayerNameDropDownData *>(choice->m_data.pointer);
                           return data != NULL && data->matches(player);
                       });
        // A lobby's name list is only a player's to change: the host's
        // state must allow it and the line must not be this computer's own
        // player (0x656f40).
        bool found = line != -1;
        if (getGameOptions().pointer->mMultiPlayerKind == 1)
            found = found && isHostOfNewMultiplayerGame() && !mine;
        static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->SetChoice(line);
        static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->set_visible(1);
        static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->SetDisabled(!found);
        // In a lobby the name's text is in the colour of the player's state:
        // ready or not for a person present, another for a slot no person
        // holds; outlined for the list's third style (0x65d186 to 0x65d858).
        if (getGameOptions().pointer->mMultiPlayerKind == 1) {
            ui::Color colour = !aiPresent ? g_uiColors[ColorPreset::PlayerSlotNotRealPerson]
                               : m_comm->m_hostState2.isPlayerReady(CommPlayerIndexIncludingGaia(i + 1))
                                   ? g_uiColors[ColorPreset::PlayerSlotReady]
                                   : g_uiColors[ColorPreset::PlayerSlotNotReady];
            ui::TextStyle style(colour, g_uiColors[ColorPreset::Black], ui::TextStyle::DropShadow);
            static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->SetNormalTextStyle(style);
            style.m_style = ui::TextStyle::Outlined;
            static_cast<DropDownPanel *>(slot.m_nameDropDown.get())->SetThirdTextStyle(style);
        }

        // The civilization's list shows the line of the choice this player's
        // stands for. A player of another computer follows the first earlier
        // player that this one plays (0x60d0a0), so that a slot it does not
        // choose itself shows the civilization it will play.
        DropDownPanel *civilizationList = static_cast<DropDownPanel *>(slot.m_civilizationDropDown.get());
        bool substituted = false;
        if (choosesCivilization) {
            int local = options->getLocalPlayerIndex(ScenarioPlayerIndexNoGaia(i)).m_value;
            const CivilizationChoice *choice = &player->mCivilizationChoice;
            substituted = static_cast<int>(local) != i;
            if (substituted)
                choice = &options->mPlayerInfo[local].mCivilizationChoice;
            // A game being restored takes the number a game is set up with
            // (0x607840); otherwise the number the choice stands for
            // (0x607820).
            int civilization = m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0 ? choice->getGameCivilizationId() : choice->getCivilizationId();
            int civilizationLine = civilizationList->GetLineIndexByValue(civilization);
            if (civilizationLine != -1)
                civilizationList->SetChoice(civilizationLine);
        }

        // The civilization's list; below, the colour's button and text, the
        // team's button and text, and the ping's text.
        // The civilization's list is only there for some states and may only
        // be changed by this computer's own player, outside a transfer and
        // without a saved game being restored.
        civilizationList->set_visible(civilizationListVisible);
        bool civilizationEditable = civilizationListVisible && !substituted && !busy && !(m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0)
                                    && (mine || stateFourMine);
        civilizationList->SetDisabled(!civilizationEditable);

        // The colour's button: the choices the player's state gives it, a face
        // for each player's number in that player's colour. The face the
        // player's place in the scenario stands for is the one chosen, and its
        // text and style are the button's label while its faces are not shown.
        std::vector<int> faces;
        if (humanity == 4) {
            faces = choices.m_facesForFour;
        } else if (isOneOf(humanity, {2, 0})) {
            faces = choices.m_facesForTwoAndZero;
        }
        static_cast<ButtonPanel *>(slot.m_colorButton.get())
            ->set_face_count(static_cast<short>(faces.size()));
        String chosenText;
        int chosenFace = -1;
        ui::TextStyle chosenStyle;
        for (unsigned int f = 0; f < faces.size(); f++) {
            const PlayerChoiceFace *face = &choices.m_faces[faces[f]];
            String text("%d", face->m_number + 1);
            static_cast<ButtonPanel *>(slot.m_colorButton.get())
                ->set_text(static_cast<short>(f), text.cString());
            // Each face's number in the colour of the players' palette it
            // stands for, outlined.
            ui::TextStyle style(g_uiPlayerColors[face->m_color].m_normal, g_uiColors[ColorPreset::Black],
                                ui::TextStyle::Outlined);
            static_cast<ButtonPanel *>(slot.m_colorButton.get())
                ->SetTextStyle(static_cast<short>(f), style);
            static_cast<ButtonPanel *>(slot.m_colorButton.get())
                ->set_notify_info(static_cast<short>(f), static_cast<int>(face->m_number), 0);
            if (player->mScenarioPlayerIndex.m_value == face->m_number
                && GameSetupScreen::isHumanOrComputer(humanity)) {
                chosenFace = static_cast<int>(f);
                chosenText = std::move(text);
                chosenStyle = style;
            }
        }
        if (chosenFace != -1)
            static_cast<ButtonPanel *>(slot.m_colorButton.get())->set_state(static_cast<short>(chosenFace));
        static_cast<TextPanel *>(slot.m_colorText.get())
            ->set_text(chosenText.cString(), std::vector<TextFontChange>());
        static_cast<TextPanel *>(slot.m_colorText.get())->m_styles[0] = chosenStyle;
        // The faces are this computer's player's to change, and only while
        // the game may not change; another player's number is its text.
        bool teamFacesVisible = !busy && !(m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0)
                                && static_cast<ButtonPanel *>(slot.m_colorButton.get())->m_stateCount > 1
                                && chosenFace != -1 && mine;
        bool teamTextVisible = chosenFace != -1 && !teamFacesVisible;
        static_cast<ButtonPanel *>(slot.m_colorButton.get())->set_visible(teamFacesVisible);
        static_cast<TextPanel *>(slot.m_colorText.get())->set_visible(teamTextVisible);

        // The team's button: the player's team, 1 to 6, as the face of its
        // state; this computer's player may change it, and another player's
        // team is the button's text (`colour` and colourOurs are the team's).
        bool colourOurs = !busy && localPlayers[i] != 0 && (mine || stateFourMine)
                          && isOneOf(humanity, {2, 4});
        int team = player->mResolvedTeam != 0 ? player->mResolvedTeam : player->mUserChosenTeam;
        if (team < 1 || team > 6)
            team = 1;
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_state(static_cast<short>(team - 1));
        static_cast<ButtonPanel *>(slot.m_teamButton.get())->set_visible(colourOurs);
        {
            ButtonPanel *colour = static_cast<ButtonPanel *>(slot.m_teamButton.get());
            static_cast<TextPanel *>(slot.m_teamText.get())
                ->set_text(colour->m_states[colour->m_state].text1);
        }
        static_cast<TextPanel *>(slot.m_teamText.get())
            ->set_visible(!colourOurs && isOneOf(humanity, {2, 4}) && localPlayers[i] != 0);

        // The Ping column's text: the player's ping or connection state, in
        // the state's colour (CommPlayerInfo, 0x5960a0).
        CommPlayerInfo nameInfo(&g_commPlayers.m_players.m_items[i], false);
        static_cast<TextPanel *>(slot.m_pingText.get())->m_styles[0] = nameInfo.m_textStyle;
        static_cast<TextPanel *>(slot.m_pingText.get())
            ->set_text(nameInfo.m_text.cString(), std::vector<TextFontChange>());

        // The bar of the files this player's computer has to receive: the
        // percentage of every file, the colour of the state it is in, and how
        // many of the files are there. The workshop item the computer has to
        // subscribe to counts as one more file.
        {
            CommPacketPreGameClientState *state = &m_comm->m_hostState2.m_preGameClientStates[i + 1];
            int percent = state->getProgress();
            unsigned int fileCount = static_cast<unsigned int>(state->m_fileTransferStatuses.size());
            unsigned int complete = 0;
            for (std::vector<FileTransferStatus>::const_iterator status =
                     state->m_fileTransferStatuses.begin();
                 status != state->m_fileTransferStatuses.end(); ++status) {
                if (status->m_progressOrNegative1IfError >= 100)
                    complete++;
            }
            if (m_modWorkshopId != 0) {
                if (percent != -1) {
                    int workshop = state->m_workshopSubscribeStatus.m_progressOrNegative1IfError;
                    if (hostPlayer == i)
                        workshop = 100;
                    fileCount++;
                    if (fileCount == 1)
                        percent = workshop;
                    else
                        percent = (percent * (fileCount - 1) + workshop) / fileCount;
                    if (workshop == 100)
                        complete += 1;
                }
            }
            ui::Color fill;
            if (percent == -1) {
                fill = g_uiColors[ColorPreset::FileTransferBarNotStarted];
                percent = 100;
            } else if (percent == 100) {
                fill = g_uiColors[ColorPreset::FileTransferBarComplete];
            } else {
                fill = g_uiColors[ColorPreset::FileTransferBarInProgress];
            }
            int show;
            if (fileCount > 0) {
                // The bar is only there for a person's slot, in a lobby, and
                // when the game's map is not one this computer already has
                // (or a saved game is being restored). Before the bar's
                // values, as the executable orders them (0x65e328).
                bool mapFits = getGameOptions().pointer->mGameMode != 3;
                if (getGameOptions().pointer->getMapStyle() == 2)
                    mapFits = findMapInfoByScript(
                                  GetFileName(getGameOptions().pointer->mCustomRandomMapFile.m_filePath.Resolve())
                                      .cString())
                              != NULL;
                bool hasEverything =
                    m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length == 0 ? mapFits
                                                                                                   : false;
                show = isAi && getGameOptions().pointer->mMultiPlayerKind != 0 && !hasEverything;
                static_cast<ProgressBarPanel *>(slot.m_fileProgressBar.get())->set_progress(percent);
                static_cast<ProgressBarPanel *>(slot.m_fileProgressBar.get())->set_fill_color(fill);
                // Complete files first, then all of them (0x65e4c4).
                static_cast<ProgressBarPanel *>(slot.m_fileProgressBar.get())->set_text(String("%d/%d", complete, fileCount));
            } else {
                show = 0;
            }
            static_cast<ProgressBarPanel *>(slot.m_fileProgressBar.get())->set_visible(show);
        }
        slot.m_warnedOfConnection = false;
    }

    // The players past the game's: their lines are hidden.
    if (playerCount < 8) {
        for (int i = playerCount; i < 8; i++) {
            GameSetupPlayerSlot &slot = m_slots[i];
            slot.m_hourglassPicture.get()->set_visible(0);
            slot.m_nameDropDown.get()->set_visible(0);
            slot.m_civilizationDropDown.get()->set_visible(0);
            slot.m_pingText.get()->set_visible(0);
            slot.m_colorButton.get()->set_visible(0);
            slot.m_colorText.get()->set_visible(0);
            slot.m_teamButton.get()->set_visible(0);
            slot.m_teamText.get()->set_visible(0);
            slot.m_fileProgressBar.get()->set_visible(0);
            slot.m_warnedOfConnection = false;
        }
    }

    (void)editable;
    (void)location;
}

// 0x64a5f0 (deleting)
// The person's choice's deleting destructor (the compiler's: its two names,
// then RefCounted's, 0x28 bytes freed). It lies in gamesetupscreen.cpp's
// span, after the computer player's (0x64a570, claimed there); the refresh
// above is the one function that makes a person's choice, so its virtual
// table, and the destructor, are made in this file.
KEPT_OUT_OF_LINE_CALLED(PlayerNameDropDownDataRealPerson::~PlayerNameDropDownDataRealPerson);
