// gamesetupscreen_status.cpp: the game setup screen's status, its player list's
// lines and the lobby's countdown (GameSetupScreen, by RTTI).
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp (the path the
// file's check passes, 0x64f0e0, that the screen's other parts here use too).
// This is the part of that file's handlers that reads the game's and the comm
// handler's state and writes what the lobby shows, kept in a file of its own
// so that units can work side by side (as gamesetupscreen_refresh.cpp,
// gamesetupscreen_setup.cpp and gamesetupplayerlist.cpp are).
//
// The addresses here, in order:
//   0x656e20   whether a file's transfer is going on
//   0x658ab0   the kind of map chosen: the options' custom map files, or the
//              map type the style offers
//   0x6599c0   the lobby's music: this player's civilization's, or a random
//              one, played by the sound manager
//   0x659d30   whether a scenario file is the game's: the one the options
//              hold, or one read from the disk
//   0x659ee0   the screen's list of custom maps rebuilt from the random map
//              files on disk
//   0x65a560   the rows of the Game tab that a game mode has (the ages, the
//              resources), and the map style's row
//   0x65e700   the civilization list of every player's line
//   0x65eed0   the chat's note of the game's civilization pool
//   0x65f050   the civilization a client's human player's choice stands for
//   0x65f240   the tab order and the focus of the lobby's buttons
//   0x65f590   the scenario setup's screen pushed (the file screen)
//   0x65f730   the lobby's state: the files every player needs, and the
//              workshop item of the mod the game plays
//   0x65fe40   the players' names and the lobby's texts
//   0x6600d0   the countdown's tick
//
// The stubs above the functions stand for other files' functions; their
// bodies write s_stubCall so that the compiler keeps the calls to them (it
// drops a call to a function of this file whose body it has seen to do
// nothing, and its arguments with it).

#include "game/ui/gamesetupscreen/gamesetupscreen.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/core/stringmap.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/localization/localizationmanager.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/steam/steamapp.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawable.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textpanel.h"
#include "game/campaign/scenarioserver.h"
#include "game/comm/commfiletransfer.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/commpregamehoststate.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/comm/providers/icomm_workshop.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/limitedcivpool.h"
#include "game/filetypes/randommap/randommapfile.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/rankedgamestatus.h"
#include "game/ui/filescreen.h"
#include "game/ui/gamesetupscreen/gamesetupplayerlist.h"
#include "game/ui/gamesetupscreen/maplocationdropdowndata.h"
#include "launchlevel.h"
#include "libraryinstances.h"

// The executable destroys the map types of a style (0x658ab0) through the
// vector's _Tidy kept out of line (0x43c4c0; 0.932 so).
LIBRARY_INSTANCE(void std::vector<int>::_Tidy())

// Not reconstructed yet.

// The stubs write this, so that the compiler keeps the calls to them.
static volatile int s_stubCall;
// And they read these, so that the compiler cannot fold what they return or
// what they leave in their arguments: it sees their bodies (the same file),
// and otherwise knows, say, that a list of civilizations comes back empty.
static volatile int s_stubValue;
static void *volatile s_stubPointer;

// Whether the lobby restores a saved game: the name of its file is not empty
// (CommHandler::m_hostState2's m_restoreGameUniqueFile; the word at +0xfa8).
// Inline.
static inline bool isRestoringGame(CommHandler *comm)
{
    return comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0;
}

// The screen's texts at +0x948: a hash table of texts by key. Its layout says
// so: the first word is the largest bucket size (1.0f), then the list of the
// entries, then the vector of the buckets' iterators, then the mask (7) and
// the count (8). Slots 12 and 13 of the matchmaking interface read and write
// one, and the destructor the screen expands (0x649173) destroys a hash
// table: the vector's buffer, the list's, and the list's node. Its hasher
// is String::Hash (0x433a10) and its keys compare with String's ==
// (0x432a40): engine/core/stringmap.h's StringMap, the header's member
// (a look-alike of its layout, reached by a cast,
// would be wrong in the browser, where the map's layout differs).

// Where this computer's player is (0x60d0a0).

// Whether a list of numbers holds a value (0x46ab30, engine/sound/sound.cpp).
bool contains(const std::vector<int> &values, const int &value);



// The random map files the game finds, each with the scenario it plays
// (RandomMapFileType::findMapsWithScenarios, 0x5e1ef0).
typedef std::pair<ref_ptr<GameFileInfo>, ref_ptr<GameFileInfo> > RandomMapFilePair;

// The interface of the Steamworks API the screen asks about the workshop item
// of the mod it plays (ISteamUGC, the import slot 0x9ac4b4). The state flags
// of an item and its download's progress are slots 52 and 54. No Steam
// client runs in the browser: the interface here is the offline one below,
// which knows no items.
class ISteamUGC {
public:
    virtual void vfunc_0() {}
    virtual void vfunc_1() {}
    virtual void vfunc_2() {}
    virtual void vfunc_3() {}
    virtual void vfunc_4() {}
    virtual void vfunc_5() {}
    virtual void vfunc_6() {}
    virtual void vfunc_7() {}
    virtual void vfunc_8() {}
    virtual void vfunc_9() {}
    virtual void vfunc_10() {}
    virtual void vfunc_11() {}
    virtual void vfunc_12() {}
    virtual void vfunc_13() {}
    virtual void vfunc_14() {}
    virtual void vfunc_15() {}
    virtual void vfunc_16() {}
    virtual void vfunc_17() {}
    virtual void vfunc_18() {}
    virtual void vfunc_19() {}
    virtual void vfunc_20() {}
    virtual void vfunc_21() {}
    virtual void vfunc_22() {}
    virtual void vfunc_23() {}
    virtual void vfunc_24() {}
    virtual void vfunc_25() {}
    virtual void vfunc_26() {}
    virtual void vfunc_27() {}
    virtual void vfunc_28() {}
    virtual void vfunc_29() {}
    virtual void vfunc_30() {}
    virtual void vfunc_31() {}
    virtual void vfunc_32() {}
    virtual void vfunc_33() {}
    virtual void vfunc_34() {}
    virtual void vfunc_35() {}
    virtual void vfunc_36() {}
    virtual void vfunc_37() {}
    virtual void vfunc_38() {}
    virtual void vfunc_39() {}
    virtual void vfunc_40() {}
    virtual void vfunc_41() {}
    virtual void vfunc_42() {}
    virtual void vfunc_43() {}
    virtual void vfunc_44() {}
    virtual void vfunc_45() {}
    virtual void vfunc_46() {}
    virtual void vfunc_47() {}
    virtual void vfunc_48() {}
    virtual void vfunc_49() {}
    virtual void vfunc_50() {}
    virtual void vfunc_51() {}
    virtual unsigned int getItemState(unsigned long long item) = 0;                   // slot 52, 0xd0
    virtual void vfunc_53() {}
    virtual bool getItemDownloadInfo(unsigned long long item, unsigned long long *downloaded,
                                     unsigned long long *total) = 0;                // slot 54, 0xd8
};

// The lobbies of the Steamworks API (ISteamMatchmaking, the import slot
// 0x9ac48c): the data of a lobby by its key, slot 19.
class ISteamMatchmaking {
public:
    virtual void vfunc_0() {}
    virtual void vfunc_1() {}
    virtual void vfunc_2() {}
    virtual void vfunc_3() {}
    virtual void vfunc_4() {}
    virtual void vfunc_5() {}
    virtual void vfunc_6() {}
    virtual void vfunc_7() {}
    virtual void vfunc_8() {}
    virtual void vfunc_9() {}
    virtual void vfunc_10() {}
    virtual void vfunc_11() {}
    virtual void vfunc_12() {}
    virtual void vfunc_13() {}
    virtual void vfunc_14() {}
    virtual void vfunc_15() {}
    virtual void vfunc_16() {}
    virtual void vfunc_17() {}
    virtual void vfunc_18() {}
    virtual const char *getLobbyData(unsigned long long lobby, const char *key) = 0;  // slot 19, 0x4c
};

ISteamUGC *SteamUGC();
ISteamMatchmaking *SteamMatchmaking();

// The offline Steam: no workshop item is known, and no lobby has data.
// The interfaces are abstract, so their type information is made wherever
// it is needed. The browser reaches neither offline class yet.

class OfflineSteamUGC : public ISteamUGC {
public:
    unsigned int getItemState(unsigned long long item) override
    {
        s_stubCall = 1;
        return 0;
    }
    bool getItemDownloadInfo(unsigned long long item, unsigned long long *downloaded,
                             unsigned long long *total) override
    {
        s_stubCall = 1;
        return false;
    }
};

class OfflineSteamMatchmaking : public ISteamMatchmaking {
public:
    const char *getLobbyData(unsigned long long lobby, const char *key) override
    {
        s_stubCall = 1;
        return "";
    }
};

ISteamUGC *SteamUGC()
{
    static OfflineSteamUGC ugc;
    return &ugc;
}

ISteamMatchmaking *SteamMatchmaking()
{
    static OfflineSteamMatchmaking matchmaking;
    return &matchmaking;
}

// The three icons of the choices that are not a civilization: random, mirror
// and spectator (0xaf3a54, 0xaf3a64, 0xaf3a74; gamesetupscreen.cpp's data).
extern FilePath g_playerIconRandom;
extern FilePath g_playerIconMirror;
extern FilePath g_playerIconSpectator;

// The key of the chat's note of the civilization pool, which 0x65eed0 reads
// from its global (0xaae008, gamesetupscreen.cpp's data), and the lobby
// data's key of the countdown's skip (0xaae5bc, among the lobby data's keys
// of the multiplayer code, Decomp/Data.cpp).
extern const char *g_civilizationPoolNotificationKey;
extern const char *g_skipCountdownLobbyKey;

// The texts of the three choices (9686, 9684 and 9685), and the numbers they
// stand for in the old lists of civilizations (32 at random, 34 a mirror, 33
// a spectator).
static const int kRandomCivilizationText = 0x281e;
static const int kMirrorCivilizationText = 0x281c;
static const int kSpectatorCivilizationText = 0x281d;
static const int kRandomCivilization = 32;
static const int kMirrorCivilization = 34;
static const int kSpectatorCivilization = 33;

// The texts of a number of the string tables, or "" (-2 for none). Inline:
// the executable expands it at every use.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The localized text of a key of the string tables, or "". Inline.
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// Defined here.

// Not reconstructed yet.

// 0x656e20
bool GameSetupScreen::isTransferringFiles()
{
    return m_comm->m_fileTransfer.get()->isBusy();
}

// 0x658ab0
//
// The kind of map chosen. A custom map (2) is the first of the screen's own
// list of them: its two files become the options' custom map files, and the
// map type is 59. The other kinds are the map types the style offers: the one
// the options have is kept when the style has it, and otherwise one of the
// style's own (60, 62 and 65 for the three styles) is chosen. The map style's
// list is then told the style, and the map size's row follows whether the
// style is one of the real-world ones.
void GameSetupScreen::setMapStyle(int value)
{
    int style = getGameOptions().pointer->getMapStyle();
    if (value == 2) {
        if (m_customMaps.size() > 0) {
            MapLocationDropDownDataCustom *map = static_cast<MapLocationDropDownDataCustom *>(m_customMaps[0].pointer);
            GameOptions *options = getGameOptions().pointer;
            options->setUserChosenMapType(0x3b);
            options->mCustomRandomMapFile = map->m_mapFile;
            options->mCustomRandomMapScenarioFile = map->m_scenarioFile;
        }
    } else {
        std::vector<int> types = getGameOptions().pointer->getMapTypesOfStyle(value);
        int mapType = getGameOptions().pointer->getMapType();
        if (!contains(types, mapType)) {
            int chosen = types[0];
            switch (value) {
            case 0:
                if (contains(types, 0x3c))
                    chosen = 0x3c;
                break;
            case 1:
                if (contains(types, 0x3e))
                    chosen = 0x3e;
                break;
            case 3:
                if (contains(types, 0x41))
                    chosen = 0x41;
                break;
            }
            getGameOptions().pointer->setUserChosenMapType(chosen);
        }
    }
    static_cast<DropDownPanel *>(m_mapStyleDropDown.get())->SetChoiceByValue(style);
    onSettingsChanged();
    m_mapSizeVisible = 1;
    switch (getGameOptions().pointer->getMapStyle()) {
    case 1:
    case 3:
        m_mapSizeVisible = 0;
        break;
    }
}

// 0x6599c0
//
// The lobby's music: the music of the civilization this computer's player
// chose, or a random one when its choice is not a specific civilization. A
// streamed sound of it is made, unless the one playing is already it; the
// old one is let go and the new one starts.
// Same 0.855: the sound manager read first,
// as the executable reads it before any call (lever uu), and the mode the
// choice's getMode (0x43c0d0) compared with a temporary of
// CivilizationMode::get, destroyed after the test. Left: the executable
// loads the temporary's pointer before calling getMode (either operand
// order compiles the load after), and the frame's slots; the calls, tests
// and stores match in order (layout only, two attempts).
// 0.881 with the player's index a one-element array (lever ag).
void GameSetupScreen::playMusic()
{
    SoundManager *soundManager = g_soundManager;
    int playerIndex[1] = {m_comm->getLocalPlayerIndex().m_value};
    GameOptions *options = getGameOptions().pointer;
    CivilizationChoice &choice = options->mPlayerInfo[playerIndex[0]].mCivilizationChoice;
    ref_ptr<const Civilization> civilization;
    if (choice.getMode() == CivilizationMode::get(0).pointer)
        civilization = choice.getCivilization();
    const char *music = civilization.pointer != NULL ? civilization.pointer->m_music : Civilization::getRandomMusic();
    ResourceName resource(0, FilePath(StoragePoint::SOUND_CIV, String(music)), 0);
    if (m_music.pointer != NULL) {
        const ResourceName *playing = m_music.pointer->getResourceName();
        if (resource.m_resourceId == playing->m_resourceId
            && resource.m_resourceType == playing->m_resourceType
            && playing->m_filePath.m_storagePoint == resource.m_filePath.m_storagePoint
            && playing->m_filePath.m_fileName == resource.m_filePath.m_fileName
            && m_music.pointer->isPlaying())
            return;
    }
    ref_ptr<Sound> sound = soundManager->createStreamingSound(resource, 1, 1);
    m_music = static_cast<ref_ptr<Sound> &&>(sound);
    m_music.pointer->start();
}

// 0x659d30
//
// Whether a scenario file is the one the game's options already hold: the same
// file (its CRC and its path), or else a file the game's scenario type reads
// and that the options take. A file that is not the options' own is read into
// a new scenario server; a file that cannot be read is not the game's.
bool GameSetupScreen::loadScenarioFile(const UniqueFile &file)
{
    GameOptions *options = getGameOptions().pointer;
    ref_ptr<RefCounted> scenario(options->mrefScenarioServer);
    if (scenario.pointer != NULL) {
        ScenarioServer *server = static_cast<ScenarioServer *>(scenario.pointer);
        if (file.m_crc == server->m_file.m_crc
            && server->m_file.m_filePath.m_storagePoint == file.m_filePath.m_storagePoint
            && server->m_file.m_filePath.m_fileName == file.m_filePath.m_fileName)
            return true;
        ref_ptr<RefCounted> none;
        options->setScenarioServer(none);
    }
    if (file.m_filePath.m_fileName.Length() == 0)
        return false;
    Result result = g_scenarioFileType.pointer->readScenario(&scenario, file.m_filePath);
    if (!result)
        return false;
    ScenarioServer *server = static_cast<ScenarioServer *>(scenario.pointer);
    if (file.m_crc != server->m_file.m_crc
        || server->m_file.m_filePath.m_storagePoint != file.m_filePath.m_storagePoint
        || !(file.m_filePath.m_fileName == server->m_file.m_filePath.m_fileName))
        return false;
    options->setScenarioServer(scenario);
    options->unk_0x78 = true;
    onSettingsChanged();
    options->unk_0x78 = false;
    return true;
}

// Whether the game's DLC options provide every package a map needs: the
// options taken by value, as the executable's temporary (with its flag)
// shows.
static __forceinline bool providesPackages(ref_ptr<const DlcOptions> options,
                                           const std::vector<ref_ptr<DlcPackage>> &packages)
{
    bool provided = DlcPackage::providesAll(options.pointer->m_packages, packages);
    return provided;
}

// 0x659ee0
//
// The screen's list of custom maps rebuilt: the random map files the game
// finds, those whose packages the game's data set brings, with their CRCs and
// the scenarios the real-world ones play, made into the location list's own
// entries. A file whose CRC cannot be taken is left out, and so is a scenario
// whose CRC cannot.
// 0.787 with the options' counted pointer a temporary
// (providesPackages). Left: the executable keeps a flag bit on that
// temporary (`or 1` before the call, `and -2` after) this build does not
// make, and its frame's slots; the calls and tests are in order.
// Tried and reverted: the helper taking a const reference to an
// explicit temporary (0.783); the options through an expanded by-value
// getter, which does give the flag (as launchGame's scenarioOf does), with
// the helper by reference (0.772, 0.776 with its result named): the frame
// grows and moves more than the flag gains.
void GameSetupScreen::refreshCustomMaps()
{
    std::vector<RandomMapFilePair> files = g_randomMapFileType.pointer->findMapsWithScenarios(3);
    m_customMaps.clear();
    for (std::vector<RandomMapFilePair>::const_iterator it = files.begin(); it != files.end(); ++it) {
        if (!providesPackages(getGameOptions().pointer->mrefDlcOptions, (*it).first.pointer->m_packages))
            continue;
        FilePath mapPath = (*it).first.pointer->m_path;
        unsigned int mapCrc = 0;
        Result mapCrcResult = mapPath.getCrc32(&mapCrc);
        if (!mapCrcResult)
            continue;
        UniqueFile mapFile(mapPath, mapCrc);
        UniqueFile scenarioFile;
        if ((*it).second.pointer != NULL) {
            FilePath scenarioPath = (*it).second.pointer->m_path;
            unsigned int scenarioCrc = 0;
            Result scenarioCrcResult = scenarioPath.getCrc32(&scenarioCrc);
            if (!scenarioCrcResult)
                continue;
            scenarioFile = UniqueFile(scenarioPath, scenarioCrc);
        }
        ref_ptr<RefCounted> custom(new MapLocationDropDownDataCustom(std::move(mapFile), std::move(scenarioFile)));
        m_customMaps.push_back(std::move(custom));
    }
}

// 0x65a560
//
// The rows of the Game tab a game mode has. A lobby's host keeps the ages and
// the resources; a single player game's rows are all there first, and the
// mode's own ones hidden: the resources for mode 2, the ages for modes 7 and
// 8, and neither age for 8. The map size's row is hidden for a real-world
// style of map.
// 0.973 with the cases in the order of the executable's
// bodies, and the map style's test a switch, as its subtractions show;
// left, `add -2` where the executable has `sub 2` (an unsigned switch value
// changed nothing): layout only.
void GameSetupScreen::updateRowVisibility()
{
    if (m_comm->IsHost())
        return;
    m_startingAgeVisible = 1;
    m_endingAgeVisible = 1;
    m_resourcesVisible = 1;
    m_mapSizeVisible = 1;
    switch (getGameOptions().pointer->mGameMode) {
    case 3:
        m_startingAgeVisible = 1;
        m_endingAgeVisible = 1;
        m_resourcesVisible = 1;
        break;
    case 8:
        m_startingAgeVisible = 0;
        // The mode 8 has no ending age either.
    case 7:
        m_endingAgeVisible = 0;
        break;
    case 2:
        m_resourcesVisible = 0;
        break;
    }
    switch (getGameOptions().pointer->getMapStyle()) {
    case 1:
    case 3:
        m_mapSizeVisible = 0;
        break;
    }
}

// 0x65e700
//
// The civilization list of every player's line. A player is offered the
// civilizations the game's data set allows it (none for a lobby's other
// players: their choice is the one this computer sees). The list is made
// again when what it should hold changed; the choices that are not a
// civilization (random, mirror, spectator) are added while the game is a
// single player one, and the spectator when the game allows spectators.
// 0.915 with the player passed as the typed index the
// executable builds on the stack, the list's handle cast again at each use,
// the options' pool and the second getGameOptions as the executable reads
// them, the rebuild test in its block, and each line's icon a temporary of
// them, the rebuild test in its block, and each line's icon a temporary of
// its call. Left: the handle's cast is called after the line's arguments
// difference), and the frame's slots: layout only.
// 0.918 with the list's pointer a one-element array (lever ag),
// 0.939 with the civilizations' end read once before their loop.
void GameSetupScreen::refreshCivilizationLists()
{
    GameOptions *options = getGameOptions().pointer;
    for (unsigned int i = 0; i < 8; i++) {
        OwnedHandle<Panel> &civilizationList = m_slots[i].m_civilizationDropDown;
        DropDownPanel *list[1] = {static_cast<DropDownPanel *>(civilizationList.get())};
        bool restricted = false;
        std::vector<ref_ptr<Civilization> > civilizations =
            getPlayableCivilizations(m_comm, getGameOptions(), ScenarioPlayerIndexNoGaia(i), &restricted);
        bool allowSpectators = options->mAllowSpectators && restricted;
        int localPlayer = options->getLocalPlayerIndex(ScenarioPlayerIndexNoGaia(i)).m_value;
        Civilization *chosen = NULL;
        if (static_cast<int>(i) != localPlayer) {
            CivilizationChoice &choice = options->mPlayerInfo[localPlayer].mCivilizationChoice;
            std::vector<ref_ptr<Civilization> > localCivilizations =
                getPlayableCivilizations(m_comm, getGameOptions(), ScenarioPlayerIndexNoGaia(localPlayer), &restricted);
            int civilizationId = isRestoringGame(m_comm) ? choice.getGameCivilizationId() : choice.getCivilizationId();
            for (std::vector<ref_ptr<Civilization> >::const_iterator it = localCivilizations.begin();
                 it != localCivilizations.end(); ++it) {
                if ((*it).pointer->m_id == civilizationId) {
                    chosen = (*it).pointer;
                    break;
                }
            }
        }
        unsigned int extra = (isRestoringGame(m_comm) ? 0u : 2u) + (chosen != NULL ? 1u : 0u)
                             + (allowSpectators ? 1u : 0u);
        bool rebuild = true;
        if (static_cast<unsigned int>(list[0]->GetLineCount()) == civilizations.size() + extra && chosen == NULL) {
            rebuild = false;
            for (unsigned int k = 0; k < civilizations.size(); k++) {
                if (list[0]->GetLine(static_cast<int>(k))->m_value != civilizations[k].pointer->m_id) {
                    rebuild = true;
                    break;
                }
            }
        }
        if (rebuild) {
            static_cast<DropDownPanel *>(civilizationList.get())->ClearChoice();
            LimitedCivPool *pool = getGameOptions().pointer->mrefLimitedCivPool.pointer;
            unsigned int dataSetId = options->mrefDlcOptions.pointer->m_dataSet.pointer->m_id;
            for (std::vector<ref_ptr<Civilization> >::const_iterator it = civilizations.begin(), itEnd = civilizations.end();
                 it != itEnd; ++it) {
                Civilization *civilization = (*it).pointer;
                bool modded = pool != NULL && pool->contains(civilization, SteamApp::UNSUBSCRIBED)
                              && options->mMultiPlayerKind == 1 && dataSetId != 0;
                static_cast<DropDownPanel *>(civilizationList.get())->AddIconLine(civilization->GetIcon(0, modded).pointer,
                                                                               localizedText(civilization->m_nameId), civilization->m_id);
            }
            if (chosen != NULL) {
                static_cast<DropDownPanel *>(civilizationList.get())->AddIconLine(chosen->GetIcon(0, true).pointer, localizedText(chosen->m_nameId),
                                                                               chosen->m_id);
            }
            if (!isRestoringGame(m_comm)) {
                static_cast<DropDownPanel *>(civilizationList.get())->AddIconLine(
                    ui::g_imageFactoryManager->GetImage(g_playerIconRandom.Resolve().cString()).pointer,
                    localizedText(kRandomCivilizationText), kRandomCivilization);
                static_cast<DropDownPanel *>(civilizationList.get())->AddIconLine(
                    ui::g_imageFactoryManager->GetImage(g_playerIconMirror.Resolve().cString()).pointer,
                    localizedText(kMirrorCivilizationText), kMirrorCivilization);
            }
            if (allowSpectators) {
                static_cast<DropDownPanel *>(civilizationList.get())->AddIconLine(
                    ui::g_imageFactoryManager->GetImage(g_playerIconSpectator.Resolve().cString()).pointer,
                    localizedText(kSpectatorCivilizationText), kSpectatorCivilization);
            }
        }
    }
}

// 0x65eed0
//
// The chat's note of the game's civilization pool: the text of the
// notification and the pool's name, in a line of the lobby's chat.
void GameSetupScreen::announceCivilizationPool()
{
    String text(localizedString(g_civilizationPoolNotificationKey));
    String poolName = getGameOptions().pointer->mrefLimitedCivPool.pointer
                          ->civilizationsDescription();
    text += poolName;
    addChatLine(text.cString(), 0);
}

// 0x65f050
//
// The civilization this client's player's choice stands for, in its state.
// In another's lobby, a human player (humanity 2) has its list restricted by
// the provider; the choice is the number its mode stands for (32 at random, 34 a
// mirror), or the civilization it names while the list holds it. A
// civilization the list does not hold is replaced by a random one with
// civilization 15's music, and the choice becomes random (32).
// 0.885 with that last store the executable
// makes, the list walked by index and the choice's getMode, 0x43c0d0, asked
// as the executable does; 0.93 with the player a typed index
// passed by value, the local index a named local, the replacement's
// civilization a temporary of the call (so its release comes before the
// store the random mode shares). Left: the frame's slots (layout only).
void GameSetupScreen::updateClientCivilization()
{
    if (!isNewMultiplayerGame())
        return;
    if (isHostOfNewMultiplayerGame())
        return;
    GameOptions *options = getGameOptions().pointer;
    CommPlayerIndexExcludingGaia local = m_comm->getLocalPlayerIndex();
    int playerIndex = local.m_value;
    GameOptionsPlayer *player = &options->mPlayerInfo[playerIndex];
    if (player->mHumanity != 2)
        return;
    bool restricted = false;
    std::vector<ref_ptr<Civilization> > civilizations =
        getPlayableCivilizations(m_comm, getGameOptions(), ScenarioPlayerIndexNoGaia(playerIndex), &restricted);
    int civilizationId = player->mCivilizationChoice.getGameCivilizationId();
    int modeId = player->mCivilizationChoice.getMode()->m_id;
    if (modeId == 1) {
        m_clientState.m_civilizationId = static_cast<CivType>(kRandomCivilization);
    } else if (modeId == 3) {
        m_clientState.m_civilizationId = static_cast<CivType>(kMirrorCivilization);
    } else if (modeId == 0) {
        for (unsigned int k = 0; k < civilizations.size(); k++) {
            if (civilizationId == civilizations[k].pointer->m_id) {
                m_clientState.m_civilizationId = static_cast<CivType>(civilizationId);
                return;
            }
        }
        player->setCivilization(
            CivilizationChoice(CivilizationMode::get(1), ref_ptr<const Civilization>(g_civilizations.Find(0xf))));
        m_clientState.m_civilizationId = static_cast<CivType>(kRandomCivilization);
    }
}

// 0x65f240
//
// The tab order of the lobby's buttons and the one the focus starts on. A
// single player game's are the Start Game button and the one that leaves; a
// lobby's are its chat's input, then the Start Game button when this computer
// hosts, and the one that leaves. Exact with one array of four
// for both branches (the executable's frame; two arrays gave 0.910).
void GameSetupScreen::setupTabOrder()
{
    Panel *panels[4];
    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        panels[0] = m_startGameButton.get();
        panels[1] = m_cancelButton.get();
        set_tab_order(panels, 2);
        set_focus_child(m_startGameButton.get());
    } else {
        panels[0] = m_chatEdit.get();
        int count = 1;
        if (m_comm->IsHost()) {
            panels[1] = m_startGameButton.get();
            count = 2;
        }
        panels[count] = m_cancelButton.get();
        set_tab_order(panels, static_cast<short>(count + 1));
        set_focus_child(m_chatEdit.get());
    }
}

// 0x65f590, 0x64a2e0 (lambda)
//
// The screen of the scenario's setup pushed. A file is opened on the screen
// of the game's scenarios; it starts on no file. Its cancel does nothing; a
// file chosen is taken as the game's scenario: its path and its CRC become
// the options' custom scenario file, the game's mode becomes the scenario's,
// the scenario server is let go and the screen refreshes. A file whose CRC
// cannot be taken is described in a message box instead. The lambda
// (0x64a2e0) reads the chosen file at each use, assigns the scenario's file
// by copy (the executable's String copy, 0x432970) and passes the scenario
// server a temporary, as the executable does.
void GameSetupScreen::showScenarioFileScreen()
{
    g_screenStack->push(new OpenFileScreen(
        g_scenarioFileType.pointer, NULL,
        [this](const ref_ptr<const GameFileInfo> &chosen, bool) {
            unsigned int crc = 0;
            Result result = chosen.pointer->m_path.getCrc32(&crc);
            if (!result) {
                popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
                return;
            }
            GameOptions *options = getGameOptions().pointer;
            options->setGameMode(3);
            options->mCustomScenarioOrCampaignFile = static_cast<const UniqueFile &>(UniqueFile(chosen.pointer->m_path, crc));
            options->setScenarioServer(ref_ptr<RefCounted>());
            onSettingsChanged();
        },
        [] {},
        getGameOptions().pointer->getDlcOptions().pointer->m_packages));
}

// A temporary assigned by copy: the executable copies each empty file
// member by member (its name's String by operator=, 0x432970) and the
// transfers' lists by their range, where this build's move assignments
// would take the temporaries' buffers.
template <class T>
static __forceinline const T &copyOf(const T &value)
{
    return value;
}

// 0x65f730
//
// The lobby's state. A host's lobby makes the list of the files its game needs
// and tells every player what its transfers are; a file that cannot be checked
// drops the game back to a random map. The other players of a lobby make their
// own list of the files they need from the host's state, and then read the
// workshop item of the mod the game plays: its state's flags, its download's
// progress and, once it is installed, that it may be used. The changed files
// of a scenario game are checked again, and a map type that is no longer made
// rebuilds the location list.
// Same 0.73 with the game's options asked for at each use,
// the temporaries assigned by copy and the error's dialog one
// expression, as the executable does: the calls in order; the rest is the
// workshop's state flags kept in other slots and registers. Screens' bar
// 0.90: below it, layout only as far as read. 0.735 with the host's
// state taken again for the file statuses' store; the changed flag already
// sits under the cookie in neither build's way (an array of one, lever s,
// left it at -0x19 behind a spill at -0x14: layout only).
// 0.758 with the slots' refresh result a one-element array (lever
// ag).
void GameSetupScreen::updateLobbyFiles()
{
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        return;
    CommPreGameHostState *hostState = &m_comm->m_hostState2;
    if (isMultiplayerHost()) {
        Result result[1] = {m_fileSlots->refresh(*hostState)};
        CommPreGameHostState *state = &m_comm->m_hostState2;
        state->m_preGameClientStates[state->m_hostPlayerNumber.m_value].m_fileTransferStatuses =
            copyOf(m_fileSlots->getFileStatuses());
        if (!result[0]) {
            getGameOptions().pointer->setGameMode(0);
            getGameOptions().pointer->setUserChosenMapType(0xd);
            getGameOptions().pointer->mCustomRandomMapFile = copyOf(UniqueFile());
            getGameOptions().pointer->mCustomRandomMapScenarioFile = copyOf(UniqueFile());
            getGameOptions().pointer->mCustomScenarioOrCampaignFile = copyOf(UniqueFile());
        }
        onSettingsChanged();
        return;
    }

    bool changed = false;
    m_playerList->refresh(*hostState, &changed);
    m_clientState.m_fileTransferStatuses = copyOf(m_playerList->getFileStatuses());
    m_modSubscribeStatus.m_workshopId = m_modWorkshopId;
    unsigned int stateFlags = 0;
    unsigned long long downloaded = 0;
    unsigned long long total = 0;
    bool hasDownloadInfo = false;
    if (m_modWorkshopId != 0) {
        unsigned long long workshopId = m_modSubscribeStatus.m_workshopId;
        stateFlags = SteamUGC()->getItemState(workshopId);
        if ((stateFlags & 8) != 0)
            hasDownloadInfo = SteamUGC()->getItemDownloadInfo(workshopId, &downloaded, &total);
        if (m_isDownloadingMod) {
            String status("    --> StateFlags: ");
            if ((stateFlags & 1) != 0)
                status += "Subscribed ";
            if ((stateFlags & 2) != 0)
                status += "Legacy ";
            if ((stateFlags & 4) != 0)
                status += "Installed ";
            if ((stateFlags & 8) != 0)
                status += "NeedsUpdate ";
            if ((stateFlags & 0x10) != 0)
                status += "Downloading ";
            if ((stateFlags & 0x20) != 0)
                status += "DownloadPending ";
            if (hasDownloadInfo) {
                String info(" (DownloadInfo: %d/%d)", downloaded, total);
                status += info;
            }
            status += "\n";
        }
        if ((stateFlags & 0x10) != 0) {
            if (total == 0) {
                m_modSubscribeStatus.m_progressOrNegative1IfError = 0;
            } else {
                m_modSubscribeStatus.m_progressOrNegative1IfError = static_cast<int>(static_cast<float>(downloaded) / static_cast<float>(total) * 100.0f);
            }
        } else if ((stateFlags & 0x20) != 0 || (stateFlags & 8) != 0) {
            m_modSubscribeStatus.m_progressOrNegative1IfError = 0;
        } else if ((stateFlags & 1) != 0 && (stateFlags & 4) != 0) {
            m_modSubscribeStatus.m_progressOrNegative1IfError = 100;
            if (g_modManager->getDataMod() == NULL && !m_isModUseRequested) {
                m_isModUseRequested = true;
                m_comm->m_provider->m_workshop->useWorkshopItem(m_modWorkshopId);
            }
        }
    }
    m_clientState.m_workshopSubscribeStatus = m_modSubscribeStatus;

    if (changed) {
        ref_ptr<const GameMode> mode = getGameMode(getGameOptions().pointer->mGameMode);
        if (mode.pointer->m_id == 3) {
            if (!loadScenarioFile(getGameOptions().pointer->mCustomScenarioOrCampaignFile))
                popupOKDialog(Result(0, "", 0, "Failed to parse scenario file %s",
                                     getGameOptions().pointer->mCustomScenarioOrCampaignFile.getDescription(0).cString())
                                  .description()
                                  .c_str(),
                              NULL, std::function<void()>());
            return;
        }
        if (mode.pointer->m_randomMap == 1 && getGameOptions().pointer->getMapType() == 0x3b)
            refreshCustomMaps();
    }
    onSettingsChanged();
}

// 0x65fe40
//
// The players' names and the lobby's texts. In a lobby, the local player's
// name goes in its panel and the statistics of every player are given this
// computer's ratings. The host of the lobby then tells the lobby its pending
// data, reads the host's state of the game set up as a map of texts, and
// gives the lobby the texts of that map the screen's own does not hold with
// the same value. When the lobby takes them the screen keeps the host's map.
void GameSetupScreen::updateLobbyTexts()
{
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        showRankedGameStatus(getGameOptions().pointer, static_cast<TextPanel *>(m_rankedStatusText.get()));
        GameOptions *options = getGameOptions().pointer;
        GameOptionsPlayer *player = options->mPlayerInfo.data();
        for (unsigned int i = 0; i < 8; i++, player++) {
            m_comm->m_provider->m_stats->setPlayerRating(CommPlayerIndexExcludingGaia(i), player->mPlayer_RM_ELO, player->mPlayer_DM_ELO);
        }
    }
    if (!isMultiplayerHost())
        return;
    if (m_comm->IsHost())
        m_comm->m_provider->m_matchmaking->vfunc_27();
    StringMap lobbyTexts = m_comm->m_provider->m_matchmaking->getSetupTexts(&m_comm->m_hostState2);
    StringMap &texts = m_lobbyTexts;
    StringMap changed = getChangedEntries(texts, lobbyTexts);
    if (!changed.empty() && m_comm->m_provider->m_matchmaking->setSetupTexts(changed))
        texts = std::move(lobbyTexts);
}

// 0x6600d0
//
// The countdown's tick. While the lobby counts down, the seconds left are the
// id's countdown (5 unless the host's lobby data says otherwise), less the
// time since the countdown started. The end of the countdown tells the host
// the game starts (or that it cannot); a second that passes is shown in the
// chat and told to the host. A single player game plays its music until it
// starts.
// 0.876 with the countdown's test in the executable's
// operand order (lever ll); frame and registers otherwise, not read further.
// 0.926 with the lobby's skip text a one-element array (lever ag).
// `countdown` declared at the top (declup.py): 0.940.
bool GameSetupScreen::tickCountdown()
{
    unsigned int countdown = 5;
    if (m_countdownStartTime == 0)
        return false;
    GameOptions *options = getGameOptions().pointer;
    if (options->mMultiPlayerKind == 0) {
        if (m_music.pointer->isPlaying())
            return false;
        launchGame();
        return true;
    }
    if (!areConnectionsReady()) {
        setReady(false);
        return false;
    }
    if (isMultiplayerHost() && !checkCanStart()) {
        cancelCountdown(1);
        return false;
    }
    unsigned long long lobby = CommHandler::s_instance->m_provider->m_matchmaking->getLobbyId();
    const char *skip[1] = {SteamMatchmaking()->getLobbyData(lobby, g_skipCountdownLobbyKey)};
    if (strcmp(skip[0], "") != 0) {
        if (atoi(skip[0]) != 0)
            countdown = 0;
    }
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    unsigned int seconds = countdown - (now - m_countdownStartTime) / 1000;
    if (seconds != 0 && seconds <= countdown) {
        if (seconds == static_cast<unsigned int>(m_countdownSecondShown))
            return false;
        m_countdownSecondShown = static_cast<int>(seconds);
        if (m_comm->IsHost())
            sendCountdownNotice(m_countdownSecondShown);
        showCountdown(m_countdownSecondShown);
        return false;
    }
    m_countdownStartTime = 0;
    m_countdownSecondShown = 0;
    if (!m_comm->IsHost())
        return false;
    if (checkCanStart()) {
        launchGame();
        return true;
    }
    sendCountdownNotice(0x29a);
    onSettingsChanged();
    return false;
}
