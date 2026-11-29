// engine.cpp: starting and stopping the engine. Main starts it before the
// game exists: the registry of reflected types, the command line (each part of
// the engine adds its options, then the text the program was started with is
// parsed), the kinds of game file, and the subsystems, each a Singleton<T> in
// one list, created first to last. The game's setup later calls
// createContent(), the part that needs the file system; Main stops it all on
// the way out, the subsystems last to first.
//
// Original path: not known; engine/engine.cpp is provisional, as is the class
// name Engine. Nothing in the unit passes a source path or logs. The compiler
// emits a unit's functions in the order of their decorated names, and the
// names here are chosen to fall where the binary has the functions: the
// instantiations of Singleton<T>::create, then this file's start (an
// `?create@<class>@@` or a free `create`), the two functions after it, the
// instantiations of Singleton<T>::destroy, and the stop, whose name must be
// `destroy` in a scope that sorts before SyncLogger (or none).
//
// The unit runs from 0x81ac70 to 0x81eaa6. In it but not written here:
//   0x81ad50, 0x81ad70     std::function's _Copy/_Move and _Target_type for the
//                          lambda of createContent (0x81ad60 is its body)
//   (The members of the engine's intrusive list for the list of singletons,
//   0x81ac70 to 0x81ad00, which this unit is the first to use, are claimed
//   below by explicit instantiation. The 59 instantiations of Singleton<T>::create and ::destroy are
//   written below once, as the template's two members.)
//   0x81e930               SyncLogger::destroy, an inline function of
//                          SyncLogger's header the compiler kept out of line
//                          (it deletes the sync logger with its members)

#include <stddef.h>

#include <functional>

#include "Decomp/Placeholders.h"
#include "command.h"
#include "engine/core/commandline.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/log.h"
#include "engine/core/randommanager.h"
#include "engine/core/singleton.h"
#include "engine/core/timesystem.h"
#include "engine/core/updatemanager.h"
#include "engine/engine.h"
#include "engine/errorhandler.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/render/sprite.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/sound/soundmanager.h"
#include "engine/steam/steamapp.h"
#include "engine/strings/strings.h"
#include "engine/ui/alignment.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/border.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/labelstyle.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/system.h"
#include "engine/ui/textstyle.h"
#include "fpscontrol.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/campaign/campaign.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/campaign/newdlccampaign.h"
#include "game/campaign/sequence.h"
#include "game/campaign/sequenceitem.h"
#include "game/campaign/slideshow.h"
#include "game/comm/com_sync.h"
#include "game/comm/commcommandlog.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commpacket.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/providers/steam/steam_com_matchmaking.h"
#include "game/comm/providers/steam/steam_com_provider.h"
#include "game/comm/providers/steam/steam_com_stats.h"
#include "game/dlc/civilization.h"
#include "game/filetypes/fileupgrade.h"
#include "game/filetypes/randommap/randommapfile.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/dlc/gameversionmanager.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/gamemode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/randommapgroupmanager.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/team.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/campaignmenuscreen.h"
#include "game/ui/gamescreen.h"
#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/ui/iconscreenpanel.h"
#include "game/ui/mainmenuscreen.h"
#include "game/ui/retailcampaignscenarioselectionscreen.h"
#include "game/ui/workshoptransferdialog.h"
#include "game/world.h"
#include "game/world/worldplayerfactory.h"
#include "modmanager.h"
#include "mshortpather.h"
#include "networkspeeddata.h"
#include "obstructionmanager.h"
#include "performancetracker.h"
#include "sinfile.h"
#include "terrain.h"
#include "timesincelastcall.h"
#include "unit.h"

// 0x426160 (static initialiser 529)
// The list of the subsystems, in the order they are created.
static IntrusiveList<SingletonBase, &SingletonBase::link, true> g_singletons;   // 0xddb680

// 0x426180 (static initialiser 530)
// An empty String in .data (0xab1e58) that nothing reads: made in the
// image, its initialiser only registers its destructor. TODO(decomp): its
// file is not certain: the initialiser lies between this file's and
// obstructionmanager.cpp's, its data in front of map.cpp's (0xab1e68), so
// it is this file's or that of one of the files whose code lies between
// this one's and map.cpp's.
static String s_unusedText;

// 0x81ac70
// The list of singletons' members (engine/core/intrusivelist.h); the
// destructor is a jump to RemoveAll.
template
IntrusiveList<SingletonBase, &SingletonBase::link, true>::~IntrusiveList();

// 0x81ac80
template
SingletonBase *IntrusiveList<SingletonBase, &SingletonBase::link, true>::GetPrevious(SingletonBase *element);

// 0x81aca0
template
void IntrusiveList<SingletonBase, &SingletonBase::link, true>::Remove(SingletonBase *element);

// 0x81ad00
template
void IntrusiveList<SingletonBase, &SingletonBase::link, true>::RemoveAll();

// 0x81ad80 (TimeSystem), 0x81ae00 (Difficulty), 0x81ae80 (FontManager),
// 0x81af70 (FpsControl), 0x81b060 (GameMode), 0x81b0e0 (GameMusicManager),
// 0x81b160 (GameSoundEffectsManager), 0x81b1e0 (GameVersionManager),
// 0x81b2f0 (LocalizationManager), 0x81b3f0 (Loggg), 0x81b470 (sound::Mixer),
// 0x81b4f0 (ModManager), 0x81b5f0 (NetworkSpeedData), 0x81b6e0 (PanelSystem),
// 0x81b7f0 (PlayerProfileManager), 0x81b8f0 (RandomManager),
// 0x81b9f0 (RegistryOptions), 0x81baf0 (ScreenStack), 0x81bc10 (SoundManager),
// 0x81bd20 (SpriteFrameOffsetTable), 0x81be20 (SteamSystem),
// 0x81bea0 (SyncLogger), 0x81bfb0 (ui::System), 0x81c030 (TErrorHandler),
// 0x81c120 (TFileSystem), 0x81c240 (TOSServices), 0x81c340 (Terrain),
// 0x81c3c0 (ToolManager), 0x81c440 (Unit), 0x81c4c0 (UpdateManager)
// Creates the subsystem; the singleton counts as created when that
// succeeded. The instantiations lie in the order of their decorated names.
template <class T>
Result Singleton<T>::create()
{
    Result result = T::create();
    if (!result.failure)
        created = true;
    return result;
}

// 0x81c540
// Same instructions as the binary (tools/compare.py: same 0.96) but for one
// inlining decision: in the loop the binary calls the out-of-line copy of
// std::shared_ptr<Result::FailureInfo>::operator= (0x452250) from the inlined
// Result::operator=, as it does in most of the executable, where this
// compiler inlines it (as the binary's Main does); the inlined copy's
// temporary takes 8 more bytes of stack, which moves the other locals.
Result Engine::create(const char *commandLine)
{
    g_reflectRegistry = new ReflectRegistry();
    createTypes();

    new CommandLine();
    CommandLine *options = g_commandLine;
    Loggg::addOptions(options);
    installFontManagerOptions(options);
    installModManagerOptions(options);
    FUN_0044a090(options);
    installWorkshopTransferDialogOptions(options);
    installBaseGameOptions(options);
    installGameOptions(options);
    installSteamAppOptions(options);
    installCommandLogOptions(options);
    installTimeSinceLastCallOptions(options);
    installSynchronizeOptions(options);
    installSteamMatchmakingOptions(options);
    installSteamStatsOptions(options);
    installCommandOptions(options);
    installMissionScreenOptions(options);
    installObstructionManagerOptions(options);
    installWorldOptions(options);
    installGameScreenOptions(options);
    installGameSetupScreenOptions(options);
    installShortPatherOptions(options);
    FUN_0044a090(options);
    installPerformanceTrackerOptions(options);
    NetworkSpeedData::addOptions(options);
    installBaseWorldOptions(options);
    g_commandLine->parse(commandLine);

    g_campaignFileType = new CampaignFileType();
    g_singlePlayerSaveGameFileType = new SinglePlayerSaveGameFileType();
    g_multiPlayerSaveGameFileType = new MultiPlayerSaveGameFileType();
    g_randomMapFileType = new RandomMapFileType();
    g_randomMapGroupManager = new RandomMapGroupManager();
    g_scenarioFileType = new ScenarioFileType();

    g_singletons.Append(new Singleton<SteamSystem>());
    g_singletons.Append(new Singleton<TErrorHandler>());
    g_singletons.Append(new Singleton<TFileSystem>());
    g_singletons.Append(new Singleton<ToolManager>());
    g_singletons.Append(new Singleton<TOSServices>());
    g_singletons.Append(new Singleton<Loggg>());
    g_singletons.Append(new Singleton<TimeSystem>());
    g_singletons.Append(new Singleton<ui::System>());
    g_singletons.Append(new Singleton<RegistryOptions>());
    g_singletons.Append(new Singleton<FontManager>());
    g_singletons.Append(new Singleton<LocalizationManager>());
    g_singletons.Append(new Singleton<ModManager>());
    g_singletons.Append(new Singleton<Terrain>());
    g_singletons.Append(new Singleton<GameVersionManager>());
    g_singletons.Append(new Singleton<FpsControl>());
    g_singletons.Append(new Singleton<Difficulty>());
    g_singletons.Append(new Singleton<GameMode>());
    g_singletons.Append(new Singleton<PlayerProfileManager>());
    g_singletons.Append(new Singleton<UpdateManager>());
    g_singletons.Append(new Singleton<sound::Mixer>());
    g_singletons.Append(new Singleton<SoundManager>());
    g_singletons.Append(new Singleton<GameMusicManager>());
    g_singletons.Append(new Singleton<GameSoundEffectsManager>());
    g_singletons.Append(new Singleton<PanelSystem>());
    g_singletons.Append(new Singleton<ScreenStack>());
    g_singletons.Append(new Singleton<Unit>());
    g_singletons.Append(new Singleton<SyncLogger>());
    g_singletons.Append(new Singleton<SpriteFrameOffsetTable>());
    g_singletons.Append(new Singleton<RandomManager>());
    g_singletons.Append(new Singleton<NetworkSpeedData>());

    // Creates the subsystems in order until one fails; then stops them all.
    Result result;
    for (SingletonBase *singleton = g_singletons.GetFirst(); singleton != NULL;
         singleton = g_singletons.GetNext(singleton)) {
        result = singleton->create();
        if (result.failure)
            break;
    }
    if (result.failure)
        destroy();
    return result;
}

// 0x81d250, 0x81ad60 (lambda)
// Game::setup logs its failure as "onFileSystemReady() failed: %s". A failed
// call returns its Result as it is; one that succeeded counts as inspected.
// A failed Result is copied with Result's copy constructor kept out of
// line (0x430920), as the compiler calls it here (engine/result.h).
Result Engine::createContent()
{
    g_game->relocateOldFiles();
    {
        Result checked = g_gameVersionManager->setup();
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    g_gameSoundEffectsManager->createInterfaceSounds();
    RgeFile::setCooperativeCallback([] { UpdateManager::Instance()->update(); });

    DebugOutputLogger log;
    ToolTaskOptions options(&log, ".");
    FileUpgrade upgrade;
    {
        Result checked = upgrade.run(options);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    g_playerProfileManager->loadProfiles();
    ToolManager::get()->onFileSystemReady();
    return Result();
}

// 0x81d4e0
void Engine::createTypes()
{
    registerUniqueFile();
    registerFilePath();
    registerIconScreen();
    registerIconScreenButton();
    registerLabelStyle();
    registerTextStyle();
    registerBorder();
    registerBevelledBorder();
    registerAlignment();
    registerResourceName();
    registerScenarioInfo();
    registerSinFile();
    registerStoragePoint();
    registerSequenceItem();
    registerSequence();
    registerMovieSequenceItem();
    registerSlideShow();
    registerSlideShowSlide();
    FUN_0044a090();
    registerMainMenu();
    registerCampaignMenu();
    registerMapScreenData();
    registerScenarioMapData();
    registerTeam();
    registerFileTransferStatus();
    registerWorkshopSubscribeStatus();
    registerCommPacket();
    registerSteamComProvider();
    registerCommPackets();
    registerCivType();
    registerGameOptions();
    registerWorldPlayerFactories();
}

// 0x81d580 (TimeSystem), 0x81d5e0 (Difficulty), 0x81d640 (FontManager),
// 0x81d710 (FpsControl), 0x81d7d0 (GameMode), 0x81d830 (GameMusicManager),
// 0x81d890 (GameSoundEffectsManager), 0x81d8f0 (GameVersionManager),
// 0x81da00 (LocalizationManager), 0x81dac0 (Loggg), 0x81db20 (sound::Mixer),
// 0x81db80 (ModManager), 0x81dc50 (NetworkSpeedData), 0x81dd20 (PanelSystem),
// 0x81dde0 (PlayerProfileManager), 0x81dec0 (RandomManager),
// 0x81dfb0 (RegistryOptions), 0x81e070 (ScreenStack), 0x81e140 (SoundManager),
// 0x81e200 (SpriteFrameOffsetTable), 0x81e2c0 (SteamSystem, and Unit folded
// into it), 0x81e320 (SyncLogger), 0x81e380 (ui::System),
// 0x81e3e0 (TErrorHandler), 0x81e4b0 (TFileSystem), 0x81e580 (TOSServices),
// 0x81e650 (Terrain), 0x81e6b0 (ToolManager), 0x81e710 (UpdateManager)
// Destroys the subsystem.
template <class T>
Result Singleton<T>::destroy()
{
    created = false;
    return T::destroy();
}

// 0x81e770
// Destroys the subsystems that were created, last to first (what each
// returns is not looked at), then deletes the command line and the registry
// of types. The singletons stay in the list. (The same bytes as the binary;
// compare.py counts the int3 the compiler puts after the last call, which
// does not return, as a difference.)
void Engine::destroy()
{
    for (SingletonBase *singleton = g_singletons.GetLast(); singleton != NULL;
         singleton = g_singletons.GetPrevious(singleton)) {
        // What destroy() returns is converted to bool and dropped: the
        // conversion marks it inspected.
        if (singleton->isCreated())
            static_cast<void>(static_cast<bool>(singleton->destroy()));
    }
    delete g_commandLine;
    delete g_reflectRegistry;
    g_reflectRegistry = NULL;
}
