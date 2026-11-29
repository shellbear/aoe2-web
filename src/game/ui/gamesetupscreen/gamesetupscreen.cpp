// gamesetupscreen.cpp: the screen a game is set up on (GameSetupScreen, by
// RTTI).
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp, the path the
// file's check passes (0x64f0e0). The file starts after
// game/ui/campaignmenuscreen.cpp, at 0x6444f0 or at 0x644170 (whether the
// instance of engine/serialize/serializers/stdserializer.h there is this
// file's or the one before's is not settled); from 0x644550 on, functions
// build the std::functions of this file's lambdas. Then come
// GameSetupScreen's constructor (0x647430, which stores its virtual table),
// the deleting destructors of the screen and of PlayerNameDropDownDataAi and
// PlayerNameDropDownDataRealPerson (0x64a540 to 0x64a5f0), the members of the
// lambdas' std::functions (0x652e30 to 0x654790) and the methods. Where it
// ends is not settled: 0x6600d0 still calls the file's functions (0x655200,
// 0x655450); the code from 0x6602a0 to 0x662330, where
// MapLocationDropDownDataCustom's constructor begins, holds instances of
// templates and the methods of the class whose method 0x661610 the screen
// forwards to (0x656db0, through its member at +0x968).
// Its static initialisers are 413 to 419 (0x4223a0 to 0x422730): the
// localized texts IDS_MPS_NO_PLAYERS (413, 0xaadfe8) and MODMGR_HEADER_FILES
// (414, 0xaadffc), the three player icons (415 to 417, 0xaf3a54 to 0xaf3a80),
// the category (419) and 418, which sets 0xaae070 from 0xaae060. 411 and 412
// in front are game/ui/campaignmenuscreen.cpp's (0xaf3a0c is used by 0x640483
// and 0x6424ee), 420 behind (IDS_SCENARIO_EDITOR_FIELD_PLAYER_NAME) the
// scenario editor's. In the order of the names the category comes after 413
// to 417 (0x422670, after 0x4225c0) and before 418 (0x422730): their names,
// written later, must sort so around s_commandLineOptions.
//
// The adder (0x656dc0) lies after the overrides of Panel's slots 24 and 17
// (0x656ba0, 0x656c60) and the forwarding function 0x656db0, before 0x656de0
// (whether a number is 2 or 4), 0x656e20 and the overrides of
// PlayerNameDropDownData's slot 3 (0x656e40 to 0x656eb0, by class name). In
// Panel's own file slot 17 sorts after slot 15, draw, and thirteen more of
// its methods (game/ui/gamescreen.cpp), so a name starting "add" cannot sort
// there. The name here is ours, the one game/baseworld.cpp's order allows.
//
// Partly reconstructed. Written here:
//   0x647430   the constructor, and the layout of the class's members (the
//              header): the five handles of the Game tab's controls, the
//              lobby's rows (+0x2b8), the eight player slots (+0x2d0), the
//              rest of the controls (49 owning handles), the eight players'
//              pictures (ref_ptr), the lobby's texts (+0x948), the two
//              pre-game state packets, the two lists (a client's and a
//              host's), the ten callbacks, the two texts and the comm
//              handler; then the four listeners for a multiplayer game, the
//              list the player is given, the provider's listener and the AI
//              players' names cleared; then the screen is set up and
//              refreshed
//   0x648de0   the destructor (0x64a540, the deleting destructor the
//              compiler makes, claimed on its comment)
//   0x648440   the player slot's constructor (0.986), 0x649e60 its
//              destructor (exact)
//   0x648cd0   the lobby's rows' destructor (exact; its constructor
//              0x473860 is gamesetuprows.cpp's)
//   0x648b20   the client's list's destructor; its constructor
//              0x660cd0 and 0x6547a0, the host's list's, are in
//              game/ui/gamesetupscreen/gamesetupplayerlist.cpp, which holds
//              both classes
//   0x655d70   the game options accessor (exact)
//   0x656ba0   handle_user_command (0.953), 0x656c60 handle_update (0.684)
//   0x656db0, 0x660290   the two forwarding functions (exact)
//   0x656dc0   the command-line category (exact)
//   0x656de0, 0x656fd0   the tables of states (0.73, 0.74)
//   0x656f10, 0x656f40, 0x656f70, 0x656fa0, 0x657010   the state
//              predicates (exact, except 0x657010, which is exact too)
//   0x655200, 0x655450   the two small handlers (0.947, 0.929)
//
//   0x658340 to 0x659d30   the setting-change handlers the Game tab's and the
//              lobby's lists run (written here in address order): the data
//              set and its mod (0x658340), the difficulty (0x6584f0), the
//              two ages (0x658540, 0x6596e0), the game type (0x6585b0), the
//              speed (0x658780), the kind of map (0x6589e0), the size
//              (0x658a80), the players' count (0x658cb0), the visibility
//              (0x659990), a player's civilization (0x658ce0), team (0x6590a0),
//              colour (0x658e40) and name list (0x658f30), the population
//              (0x659400), I'm Ready! (0x659430), the resources (0x659690),
//              the treaty (0x6598e0), the victory (0x659930, 0x659950); the
//              free function that marks the local game's players (0x659cc0)
//   0x657fb0 to 0x659720   the six check boxes of the Game tab (written here
//              in address order): the cheats (0x657fb0), the full tech tree
//              (0x658580), the speed's lock (0x658980), the teams' lock
//              (0x6589b0), the recorded game (0x659660) and the positions'
//              randomization (0x659720, whose option is the box's state
//              inverted); each sets its GameOptions member and calls the
//              refresh hub 0x657af0
//   0x65edb0, 0x65efb0   the options of a single player game kept, and the
//              state this computer tells the host sent
//   0x65f340   the countdown's lines in the lobby's chat
//
// Not written from this unit (declared in the header, to be filled in):
//   0x658ab0   the kind of map: the map a location stands for, and the
//              options' two custom map files
//   0x6599c0   the lobby's music
//   0x659d30   the scenario or campaign file taken (its parameter is a
//              UniqueFile, not the String the header had)
//   0x659ee0   the custom map list, +0x88c, rebuilt (1,664 bytes)
//   0x65e700   the player list filled (1,712 bytes)
//   0x65eed0   the chat's note of the civilization pool
//   0x65f050   a client's civilization choice put in its state
//   0x65f240   the tab order and the focus
//   0x65f590   the scenario screen pushed
//   0x65f730   the lobby's state and its players' (1,808 bytes)
//   0x65fe40   the players' names
//   0x6600d0   the countdown's tick
//   0x65eeb0   the game type's detail (another unit's file, 0x65eeb0)
//
// The handlers' stub classes at the top of the file stand for other files'
// methods and are replaced when those are written (their addresses are in the
// comments above each); the sink they write (s_stubCall) keeps the compiler
// from dropping a call to a function of this file whose body it has seen to do
// nothing, which the original's call sites do not do.
//
// The differences that are left, and why:
//   - 0x648cd0: exact: the rows'
//     constructor defined earlier in this file would make the compiler call the
//     vector's destructor out of line here; it lies in gamesetuprows.cpp.
//   - 0x647430 (0.804): the member list and the body match instruction for
//     instruction except for the stack slots of the temporaries (the
//     std::function objects the connects build) and the exception states
//     from the player slots on: the original's array of eight slots counts
//     one destructor action more than this compiler gives it, so its
//     `movb $N, -0x4(%ebp)` values are one higher from there to the
//     ref_ptr at +0x6e4. 875 instructions against 833.
//   - 0x656de0, 0x656fd0: the executable loops over a two- or three-int
//     table on the stack with a pointer and no stack cookie; every spelling
//     of it here (an array with a range-for, a local array with an index,
//     std::initializer_list) either takes a cookie or indexes the array.
//     The values and the answer are the same.
//   - 0x656c60 (0.684): the tail, the message the game is left with when
//     +0xbbc is set, is built by 0x430a20 (a class whose constructor makes a
//     chat message and adds it to a list); that class is not identified yet,
//     so the message is made by a call instead of the expanded constructor.
//   - 0x64a540: the deleting destructor is the compiler's, as every class's
//     is; there is no source function to put the address on.
//
// Not reconstructed yet:
//   0x657af0   the refresh/apply hub (2,128 bytes), which 28 handlers call
//              and which ends in the refresh 0x65a640; it applies the host's
//              or the client's state to the list, tells the provider and the
//              chat, and refreshes. Its body is left empty here.
//   0x64f0e0   the whole-screen factory and the lobby's controls (another
//              unit's, declared in the header and called by the constructor)
//   0x65a640   the refresh that rewrites every control (another unit's)
//   0x64a670   the Game tab's controls (another unit's)
//   0x652e30 to 0x654790   the lambdas the constructor connects: their
//              compiler thunks and bodies are not written (the constructor
//              builds the same std::functions from lambdas with empty bodies;
//              the bodies are the other units' handlers)
//   0x65f340, 0x65ee90, 0x6599c0, 0x659d30, 0x65efb0, 0x65f730, 0x65fe40,
//   0x6600d0   the countdown, the status and the refresh functions the
//              handlers call (another unit's, declared in the header)

#include "game/ui/gamesetupscreen/gamesetupscreen.h"

#include "game/ui/gamesetupscreen/gamesetupplayerlist.h"
#include "game/ui/gamesetupscreen/maplocationdropdowndata.h"
#include "game/ui/gamesetupscreen/playernamedropdowndata.h"
#include "game/ui/steamstoreprompt.h"

#include <stddef.h>

#include <algorithm>
#include <initializer_list>
#include <list>
#include <memory>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/callback.h"
#include "engine/core/commandline.h"
#include "engine/core/handleobject.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/localization/localizationmanager.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/core/errors.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/campaign/missionscreensequenceitem.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/sequenceitem.h"
#include "game/campaign/sequencer.h"
#include "game/campaign/stopmusic.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/dlc/civilization.h"
#include "game/dlc/gamedataset.h"
#include "game/game.h"
#include "game/programmode/movieprogrammode.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/gamespeed.h"
#include "game/settings/mapinfo.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/settings/randommapgroupmanager.h"
#include "game/comm/commpackets.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/ui/techtreescreen.h"
#include "launchlevel.h"
#include "tchat.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The screen's member at +0x948 is not identified: what its constructor
// (expanded in the screen's) and its destructor (at 0x649173) do is known, not
// the class. It is an opque blob here only so that its size is right; the
// screen's constructor and destructor do not build or destroy it.

// The methods the screen calls that the headers of their classes do not
// declare yet, under the address of the code (0x57d900 and the rest), and the
// members of those classes it reaches.

// The stubs write this, so that the compiler keeps the calls to them (it
// drops a call to a function of this file whose body it has seen to do
// nothing, with its arguments).
static volatile int s_stubCall;

// The stubs' member functions are defined below: they stand for the
// classes' own methods (another unit's) and are replaced when those are
// written. Their signatures are what the screen's code shows.



// The player who is this computer (0x60d0a0, the game's options').

// The debugging log (0xdda27c) and its printf-like log, as
// game/comm/com_q.cpp declares them.
extern TDebuggingLog *g_debuggingLog;
void FUN_0044a090(TDebuggingLog *log, const char *format, ...);

// The chat (0xaeefb4), game/basegame.cpp's.
extern TChat *g_chat;

// Every player, the count of ScenarioPlayerIndexNoGaia (0xaae078, 8 in the
// executable's .data; the next word, 0xaae07c, is 9, the count of the comm
// players with Gaia).
ScenarioPlayerIndexNoGaia g_scenarioPlayerIndexCount(8);

// The screen's lists. Both hold rows of the lobby (GameSetupRowEntry, the
// same 0x1c-byte object): their classes are not recovered (the original keeps
// them in gamesetupplayerlist.h, another unit).

// The screen's two player lists (GameSetupPlayerList at +0x968, the files
// and their transfers, and GameSetupPlayerFileSlots at +0x96c, the same files
// as plain rows) are game/ui/gamesetupscreen/gamesetupplayerlist.cpp's.

// Not inline: the caller must build the text it passes, as it does for the
// class's own constructor (0x430a20).

// The texts of a number, or "" (the other files write the helper out so; the
// original's is not known). Forced inline: the executable expands it at every
// site in this file, where this build called it out of line in the countdown
// (0x65f340, 0.825 to 0.985) and the ready box (0x659430, 0.881 to 0.921).
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key of the string tables, or "".
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// The text of a LocalizedString: its own text when it is not looked up, else
// its number's or its key's ("" for none). Inline: the start check expands it
// (LocalizedString::GetText, 0x5970a0, is the copy kept out of line).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id == -2) {
        key = text.m_keyOrText.cString();
        if (text.m_keyOrText.Length() == 0)
            return "";
    } else {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// Whether a value is one of a list of values. Inline: the tests of the
// players' states expand it; the list is a temporary array the loop runs
// through. (The same helper as gamesetupscreen_refresh.cpp's.)
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// Defined here.

// The file's data, made by its static initialisers 413 to 419 in the order of
// their names (the compiler emits them so): the two texts, the three icons of
// the player-name choices that are not a civilization (in the storage point
// TEXTURES; gamesetupscreen_status.cpp draws them), and the command line's
// category of the screen (0x422670; s_commandLineOptions, defined in front of
// the adder below). The names are ours, chosen to sort as the initialisers
// lie. 418 (0x422730, 0xaae070 = 0x11d - 0xaae060) is at the end of the
// file.

// 0x4223a0 (static initialiser 414)
// At 0xaadff4; the key at +0x8, 0xaadffc.
LocalizedString g_modManagerHeaderFilesText("MODMGR_HEADER_FILES");
// 0x422400 (static initialiser 413)
// At 0xaadfe0; the key at 0xaadfe8.
LocalizedString g_noPlayersText("IDS_MPS_NO_PLAYERS");
// At 0xaae008 (initialised data): the key of the chat's note of the
// civilization pool, which announceCivilizationPool reads.
const char *g_civilizationPoolNotificationKey = "IDS_MPS_CHAT_BOX_CIV_POOL_NOTIFICATION";
// 0x422460 (static initialiser 417)
// At 0xaf3a64.
FilePath g_playerIconMirror(StoragePoint::TEXTURES, "ui\\mirror-icon-16x16.png");
// 0x422510 (static initialiser 415)
// At 0xaf3a54.
FilePath g_playerIconRandom(StoragePoint::TEXTURES, "ui\\random-icon-16x16.png");
// 0x4225c0 (static initialiser 416)
// At 0xaf3a74.
FilePath g_playerIconSpectator(StoragePoint::TEXTURES, "ui\\spectator-icon-16x16.png");
// 0x648440
GameSetupPlayerSlot::GameSetupPlayerSlot() : m_warnedOfConnection(false)
{
}

// 0x6485a0
// A computer's choice's constructor (playernamedropdowndata.h), the copy
// the compiler kept out of line; addAiNames calls it.
KEPT_OUT_OF_LINE_CALLED(PlayerNameDropDownDataAi::PlayerNameDropDownDataAi);

// 0x649e60
GameSetupPlayerSlot::~GameSetupPlayerSlot()
{
}

// 0x64a0a0
// An owning handle's assignment of a panel (engine/core/handleobject.h),
// the compiler's instance kept out of line here: the setup tab's builder
// (0x64a670, gamesetuptab.cpp) calls it 46 times.
template
OwnedHandle<Panel> &OwnedHandle<Panel>::operator=(Panel *object);

// 0x64a100
// A counted pointer's move assignment (engine/core/refcounted.h), kept out of
// line here.
template
ref_ptr<RefCounted> ref_ptr<RefCounted>::operator=(ref_ptr<RefCounted> &&other);

// GameSetupRows' constructor (0x473860) and addPanel (0x473cf0) are
// gamesetuprows.cpp's, in their address range (defined in front
// of the destructor here, the constructor keeps this compiler from
// expanding the vector's destructor in it).

// 0x648b20
// The client's list's destructor (gamesetupplayerlist.h): its vector of
// files and its callback list destroyed. Written out here (not left
// implicit), which gives the screen's constructor the executable's delete
// (0.830) and expands the vector's destructor (0.342 when
// in gamesetupplayerlist.cpp behind its constructor). Exact
// once the callback list's destructor is declared inline
// (engine/core/callback.h), which the executable expands here only.
GameSetupPlayerList::~GameSetupPlayerList()
{
}

// 0x648cd0
// The vector of columns' destructor expanded (each column's rows' vector
// destroyed through its out-of-line _Tidy, 0x4744a0, then its title's
// handle, then the storage freed). Exact so: with the class's
// constructor defined earlier in this file, this compiler calls the
// vector's destructor out of line (0.40; the constructor's cleanup instantiates
// it first); the constructor lies in gamesetuprows.cpp.
GameSetupRows::~GameSetupRows()
{
}

// 0x647430
// The player list and the file slots owned by
// std::unique_ptr, each moved in from a temporary, and the workshop item's
// two words (+0x970, +0x974) zeroed, as the executable does;
// std::make_unique, whose return object the executable
// tracks with a flag word (-0x20: set, then cleared before the temporary's
// destructor). Left: the frame's slots, the exception states two lower
// from the player slots on, and the client's list deleted through its
// scalar deleting destructor (push 1) where the executable calls its
// destructor 0x648b20 and frees 0x24 bytes. With that destructor
// written out (below), 0.830.
GameSetupScreen::GameSetupScreen(CommHandler *comm)
    : ScreenPanel(NULL), m_playerRows(this), m_slots{}, m_startingAgeVisible(1), m_endingAgeVisible(1), m_resourcesVisible(1), m_mapSizeVisible(1),
      m_hasFileConflict(false), m_isDownloadingMod(false), m_isModUseRequested(false), m_isStarting(false), m_comm(comm)
{
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        unk_0x980.connect(&m_comm->m_gameLaunched, [this] {});
        m_fileOffered.connect(&m_comm->m_fileOffered, [this](const ref_ptr<CommSendFile> &file) { return false; });
        m_playerDropped.connect(&m_comm->m_playerDropped, [this](const CommPlayerDroppedMessage &message) {});
        m_chatMessage.connect(&g_chat->m_messageListeners, [this](const ChatMessage &message) {});
    }
    if (m_comm->IsHost()) {
        m_fileSlots = std::make_unique<GameSetupPlayerFileSlots>();
    } else {
        m_playerList = std::make_unique<GameSetupPlayerList>();
        unk_0xb78.connect(&m_playerList->m_callbacks, [this](const FilePath &) {});
    }
    if (comm != NULL) {
        m_joinRequested.connect(&m_comm->m_provider->m_matchmaking->unk_0x30, [this](unsigned long long lobby) {});
    }
    // TODO(decomp): the function at +0xb40 is disconnected here, though the
    // constructor never connects it.
    // The options are fetched first (0x648354), and the computer players'
    // names cleared outside a lobby and for its host (not for a
    // guest; the
    // executable's `je` over the clear at 0x64839a).
    GameOptions *options = getGameOptions().pointer;
    int lobby = options->mMultiPlayerKind;
    if (m_lobbyStateChanged.m_list != NULL)
        m_lobbyStateChanged.m_list->remove(&m_lobbyStateChanged);
    m_lobbyStateChanged.m_list = NULL;

    if (lobby != 1 || m_comm->IsHost())
        options->clearAiPlayerNames();
    createControls();
    refreshControls();
}

// 0x648de0, 0x64a540 (deleting)
GameSetupScreen::~GameSetupScreen()
{
}

// 0x64a570 (deleting)
// The computer player choice's deleting destructor (the compiler's: its two
// names, then RefCounted's, 0x20 bytes freed).
KEPT_OUT_OF_LINE_CALLED(PlayerNameDropDownDataAi::~PlayerNameDropDownDataAi);

// 0x655d70
const ref_ptr<GameOptions> &GameSetupScreen::getGameOptions()
{
    return m_comm->getGameOptions();
}

// 0x656ba0
int GameSetupScreen::handle_user_command(WPARAM wParam, LPARAM lParam)
{
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        return 1;
    if (wParam != 0x17aa) {
        FUN_0044a090(g_debuggingLog, "$$$ USER_COMMAND: UNKNOWN (%d, %d)", wParam, lParam);
        return 1;
    }
    if (lParam == 0x29a) {
        m_countdownStartTime = 0;
        m_countdownSecondShown = 0;
        showCountdown(lParam);
        return 1;
    }
    if (m_countdownStartTime == 0) {
        playMusic();
        TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
        m_countdownSecondShown = lParam;
        m_countdownStartTime = now + lParam * 1000 - 10000;
        showCountdown(lParam);
    }
    return 1;
}

// 0x656c60
// Same 1.0: the text made by a named String and its
// Format, which the executable makes (and /sdl zeroes) before it looks the
// format up, where a formatting constructor looks it up first.
int GameSetupScreen::handle_update()
{
    StyledPanel::handle_update();
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        updateLobbyFiles();
        updateLobbyTexts();
    }
    if (tickCountdown())
        return 0;
    refreshControls();
    if (m_hasFileConflict) {
        String text;
        text.Format(localizedText(20620), m_conflictingFileName);
        close(Result("", 0, text.cString()));
    }
    return 0;
}

// 0x656db0
bool GameSetupScreen::hasReceivedFiles()
{
    return m_playerList->isReady();
}

// 0x660290
bool GameSetupScreen::hasFileTransferFailed()
{
    return m_playerList->hasFailed();
}

// The rectangles of the lobby's buttons in .data (0xaae048 to 0xaae074:
// left, top, width, height), which gamesetupscreen_setup.cpp reads (not
// literals there). The third's (0xaae068,
// 515, -8, ?, 24) width is the 285 pixels it and the reset button share
// less the reset button's; nothing reads the third.
GameSetupButtonRect g_setupLobbyNameButtonRect = {12, -11, 130, 24};    // 0xaae048
GameSetupButtonRect g_setupResetButtonRect = {705, -18, 80, 24};        // 0xaae058
// 0x422730 (static initialiser 418)
static int s_setupOtherButtonWidth = 0x11d - g_setupResetButtonRect.width; // 0xaae070, not read

// 0x422670 (static initialiser 419)
// The screen's category (0xaf3a18). It has no options in this build.
static CommandLineCategory s_commandLineOptions("GameSetupScreen");   // 0xaf3a18

// 0x656dc0
void installGameSetupScreenOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x656de0
// Exact with a range-for over the array and __declspec(safebuffers)
// (no stack cookie in the executable).
__declspec(safebuffers) bool GameSetupScreen::isHumanOrComputer(int value)
{
    int states[] = {2, 4};
    for (int state : states) {
        if (value == state)
            return true;
    }
    return false;
}

// 0x656fd0
// Exact with a range-for over the array and __declspec(safebuffers)
// (no stack cookie in the executable).
__declspec(safebuffers) bool GameSetupScreen::isHumanOrSpectator(int value)
{
    int states[] = {2, 3, 6};
    for (int state : states) {
        if (value == state)
            return true;
    }
    return false;
}

// 0x656f10
bool GameSetupScreen::isNewMultiplayerGame()
{
    return getGameOptions().pointer->mMultiPlayerKind == 1
           && m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0;
}

// 0x656f40
bool GameSetupScreen::isHostOfNewMultiplayerGame()
{
    return isNewMultiplayerGame() && m_comm->IsHost();
}

// 0x656f70
bool GameSetupScreen::isMultiplayerClient()
{
    return getGameOptions().pointer->mMultiPlayerKind == 1
           && !m_comm->IsHost();
}

// 0x656fa0
bool GameSetupScreen::isMultiplayerHost()
{
    return getGameOptions().pointer->mMultiPlayerKind == 1
           && m_comm->IsHost();
}

// 0x657010
bool GameSetupScreen::isSinglePlayerOrHost()
{
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        return true;
    if (m_comm->IsHost())
        return true;
    return false;
}

// 0x655180
bool GameSetupScreen::startCountdown()
{
    for (unsigned int player = 1; player < 9; player++)
        g_chat->setDestination(CommPlayerIndexIncludingGaia(player), true);
    if (!checkCanStart())
        return false;
    playMusic();
    m_countdownStartTime = TimeSystem::GetMilliseconds();
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        onSettingsChanged();
        m_countdownSecondShown = 0;
    }
    m_isStarting = true;
    return true;
}

// 0x655200
void GameSetupScreen::cancelCountdown(int mode)
{
    if (m_music.pointer != NULL)
        m_music.pointer->fadeOut();
    m_music = NULL;
    if (m_comm->IsHost() && m_countdownStartTime != 0) {
        if (mode == 1)
            sendCountdownNotice(0x29a);
        else if (mode == 2)
            sendCountdownNotice(0x29b);
        m_countdownStartTime = 0;
        m_countdownSecondShown = 0;
    }
    onSettingsChanged();
}

// 0x655450
bool GameSetupScreen::areConnectionsReady()
{
    if (getGameOptions().pointer->mMultiPlayerKind != 1)
        return true;
    CommPlayer *player = &g_commPlayers.m_players.m_items[0];
    for (unsigned int i = 0; i < 8; i++, player++) {
        if (!player->isPerson() || !player->isInLobby())
            continue;
        if (player->m_channel.pointer == NULL) {
            if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0)
                return false;
            continue;
        }
        if (player->getChannel()->getState() != 1)
            return false;
    }
    return true;
}

// 0x6548f0
void GameSetupScreen::reportPoorConnections()
{
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *player = m_comm->getPlayer(CommPlayerIndexExcludingGaia(i));
        if (player->m_channel.pointer == NULL || player->isLocal())
            continue;
        CommP2PChannel *connection = player->getChannel();
        if (connection != NULL && connection->isRelayed() && !m_slots[i].m_warnedOfConnection) {
            m_slots[i].m_warnedOfConnection = true;
            String text(localizedText(180002), player->getDisplayName(0).m_name.cString());
            addChatLine(text.cString(), 0);
        }
        if (player->getLatency() >= 400) {
            IComm_Provider *provider = m_comm->m_provider;
            char text[512];
            sprintf_s(text, 512, localizedText(180003), provider->getPersonaName(0),
                      player->getDisplayName(0).m_name.cString());
            addChatLine(text, 0);
        }
    }
}

// 0x654ba0
// 0.987 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void GameSetupScreen::addChatLine(const char *text, int highlighted)
{
    TextPanel *chat = static_cast<TextPanel *>(m_chatText.get());
    int lines = static_cast<int>(chat->m_lines.size());
    int followLast;
    if (lines > 0 && (chat->m_firstLine != -1 ? chat->m_firstLine - 1 + chat->m_shownLines : -1) == lines - 1)
        followLast = 1;
    else
        followLast = 0;
    if (lines >= 100)
        chat->remove_line(0);
    {
        // 0.878: this build zeroes the vector before constructing it (the
        // executable does not); the calls and the rest match.
        std::vector<TextFontChange> colors;
        static_cast<TextPanel *>(m_chatText.get())->wrap_text(text, &colors, 0);
    }
    if (highlighted) {
        ui::Color foreground(g_uiColors[ColorPreset::PlayerSlotNotRealPerson]);
        ui::Color background(g_uiColors[ColorPreset::Black]);
        ui::Color unk_0x14(g_uiColors[ColorPreset::Black]);
        ui::Color unk_0x18(g_uiColors[ColorPreset::White]);
        TextPanel *panel = static_cast<TextPanel *>(m_chatText.get());
        panel->set_line_colors(static_cast<int>(panel->m_lines.size()) - 1, foreground, background, unk_0x14,
                               unk_0x18);
    }
    if (followLast)
        static_cast<TextPanel *>(m_chatText.get())->scroll(7, 0, true);
}

// 0x654d10
// The executable calls the choices' getName (0x605a70) directly, not through
// the virtual table: the list holds PlayerNameDropDownDataAi. 0.990:
// the choice's constructor is called out of line
// (0x6485a0), as the executable does, as it is declared noinline.
void GameSetupScreen::addAiNames(std::vector<ref_ptr<PlayerNameDropDownData> > &names,
                                 const GameOptionsPlayer *player)
{
    String scriptName;
    bool found = false;
    if (player != NULL && player->mHumanity == 4)
        scriptName = player->getAiScriptName().GetText();
    for (const ref_ptr<PlayerNameDropDownDataAi> &ai : m_aiNames) {
        names.push_back(ref_ptr<PlayerNameDropDownData>(ai.pointer));
        if (scriptName.Length() != 0 && scriptName == ai.pointer->PlayerNameDropDownDataAi::getName())
            found = true;
    }
    if (scriptName.Length() != 0 && !found)
        names.push_back(ref_ptr<PlayerNameDropDownData>(new PlayerNameDropDownDataAi(scriptName, scriptName)));
}

// 0x654f90
// A player's line of the lobby takes a line of its name's list: the line's
// choice (a person, a computer's script, closed or open) set on the player's
// options, and the screen refreshed. (same 0.840: the calls, arguments and
// order match; the executable keeps the line's data in the slot that held
// `this` and its cookie in a pushed register, where this build makes a frame
// of 0xc bytes: layout only, two attempts.)
// 0.929 with __declspec(safebuffers): the cookie was the
// frame difference (lever ak).
__declspec(safebuffers) void GameSetupScreen::setPlayerFromNameLine(ScenarioPlayerIndexNoGaia playerIndex, int line)
{
    unsigned int player = playerIndex.m_value;
    GameOptionsPlayer *optionsPlayer = &getGameOptions().pointer->mPlayerInfo[player];
    ref_ptr<PlayerNameDropDownData> data =
        static_cast<DropDownPanel *>(m_slots[player].m_nameDropDown.get())->GetLineData<PlayerNameDropDownData>(line);
    data.pointer->setPlayer(optionsPlayer);
    onSettingsChanged();
}

// 0x655290
void GameSetupScreen::close(const Result &result)
{
    g_modManager->setModInUse(NULL);
    if (result)
        saveGameOptions();
    Result outcome(result);
    if (m_music.pointer != NULL) {
        m_music.pointer->fadeOut();
        m_music = NULL;
    }
    m_fileSlots.reset();
    m_playerList.reset();
    m_comm->Reset();
    delete this;
    if (!outcome)
        g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
}

// 0x6554c0
bool GameSetupScreen::checkCanStart()
{
    String reason = getReasonsNotToStart();
    if (reason.Length() != 0) {
        popupOKDialog(reason.cString(), NULL, std::function<void()>());
        return false;
    }
    return true;
}

// 0x655570
// 0.756: the calls and tests follow the executable's. It copies the
// options' DlcOptions with a copy constructor that sets the count of
// references to zero (RefCounted's own copy, which engine/core/refcounted.h
// does not declare yet), inside the `new` expression, so its temporary
// lives in a flag word; and it returns the options without a stack cookie.
// 0.855 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak); the rest not read further.
__declspec(safebuffers) ref_ptr<GameOptions> GameSetupScreen::makeStartOptions()
{
    ref_ptr<GameOptions> options = new GameOptions(*getGameOptions().pointer);
    options.pointer->copyFollowedCivilizations();
    if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0)
        options.pointer->mGuid = Guid(Guid::create());
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        return options;
    ref_ptr<DlcOptions> dlcOptions;
    {
        ref_ptr<const DlcOptions> current = options.pointer->getDlcOptions();
        dlcOptions = new DlcOptions(current.pointer->m_dataSet, current.pointer->m_packages);
    }
    dlcOptions.pointer->m_packages = const_cast<GameDataSet *>(dlcOptions.pointer->m_dataSet.pointer)->GetPackages(1);
    options.pointer->mrefDlcOptions = dlcOptions.pointer;
    return options;
}

// 0x655940
// TODO(decomp): both ways out return false, so the message the start check
// gives for it (9716, "Have not yet sent required files to all players.")
// never shows; the executable's code does the comparisons and then clears al
// at its one exit.
bool GameSetupScreen::filesNotYetSent()
{
    CommPreGameHostState &state = m_comm->m_hostState2;
    const CommPacketPreGameClientState &host = state.m_preGameClientStates[state.m_hostPlayerNumber.m_value];
    for (unsigned int i = 0; i < 8; i++) {
        if (isOneOf(getGameOptions().pointer->mPlayerInfo[i].mHumanity, {2, 3, 6})) {
            if (!(state.m_preGameClientStates[i + 1].m_fileTransferStatuses == host.m_fileTransferStatuses))
                return false;
        }
    }
    return false;
}

// 0x655a50
std::vector<ref_ptr<const Difficulty> > getDifficultiesEasiestFirst()
{
    std::vector<ref_ptr<const Difficulty> > difficulties(g_difficulties);
    std::reverse(difficulties.begin(), difficulties.end());
    return difficulties;
}

// 0x655cf0
std::vector<FileTransferStatus> GameSetupScreen::getFileStatuses()
{
    if (isMultiplayerHost())
        return m_fileSlots->getFileStatuses();
    return m_playerList->getFileStatuses();
}

// 0x655d80
String GameSetupScreen::getLocalPlayerName(bool fromSteam)
{
    if (fromSteam && m_comm->m_provider->isLoggedOn())
        return String(m_comm->m_provider->getPersonaName(0));
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    return profiles->m_profiles[profiles->m_current].pointer->m_name;
}

// 0x655f20
ScenarioPlayerIndexNoGaia GameSetupScreen::getPlayerCount()
{
    if (isNewMultiplayerGame())
        return g_scenarioPlayerIndexCount;
    return ScenarioPlayerIndexNoGaia(getGameOptions().pointer->mNumPlayersExcludingGaia);
}

// 0x655f60
// Same 0.941. The executable (ehstates.py) builds the result in
// place under a state of its own (2) and sets, then clears, a second flag
// bit (2) before setting the result's (1): a temporary whose copy into the
// result was elided, most likely an inline getter returning the pointer
// by value. Tried: the result by a ternary (0.671), a named local returned
// (0.878); both reverted. An inline getter returning the
// scenario by value (inline, and __forceinline) gives 0.549: getGameOptions
// is then expanded where the executable calls it (0x655f94); reverted,
// two attempts.
ref_ptr<RefCounted> GameSetupScreen::getScenario()
{
    ref_ptr<RefCounted> server(getGameOptions().pointer->mrefScenarioServer);
    if (server.pointer != NULL)
        return static_cast<ScenarioServer *>(server.pointer)->m_scenario.pointer;
    return ref_ptr<RefCounted>();
}

// 0x656040, 0x64a4b0 (lambda)
// The count test is in the executable's operand
// order: the tests, texts and their order follow the executable's. The
// executable calls the lambda (0x64a4b0) for the first, the map's and the
// spectator's reasons and expands it for the others; this build expands it
// everywhere, and the frame's temporaries lie elsewhere.
// The computers' count is a one-element array
// (lever ag). 0.945 with the version's and the data
// file's reasons made by a named String and its Format, as the executable
// makes them (the String zeroed and made before the format's lookup).
String GameSetupScreen::getReasonsNotToStart()
{
    String reason;
    auto addReason = [&reason](const String &text) {
        if (reason.Length() != 0)
            reason += String("\n");
        reason += text;
    };

    if (getGameOptions().pointer->mMultiPlayerKind == 1 && !m_comm->m_hostState2.isEveryoneReady())
        addReason(String(localizedText(9665)));

    GameOptions *options = getGameOptions().pointer;
    std::vector<GameOptionsPlayer *> players;
    bool hostIsSpectator = false;
    bool placeTaken[8] = {};
    unsigned int people = 0;
    int computers[1] = {0};
    for (unsigned int i = 0; i < 8; i++) {
        GameOptionsPlayer *player = &options->mPlayerInfo[i];
        int humanity = player->mHumanity;
        if (isOneOf(humanity, {2, 4, 6}))
            players.push_back(player);
        if (humanity == 2)
            people++;
        else if (humanity == 4)
            computers[0]++;
        else if (humanity == 6 && m_comm->getLocalPlayerNumber().m_value - 1 == i)
            hostIsSpectator = true;
        if (isOneOf(humanity, {2, 4})) {
            if (humanity == 2 && !placeTaken[player->mScenarioPlayerIndex.m_value])
                placeTaken[player->mScenarioPlayerIndex.m_value] = true;
        }
    }

    if (computers[0] + people == 0)
        addReason(String(localizedText(g_noPlayersText)));

    if (options->mMultiPlayerKind == 1) {
        MapInfo *map = getMapInfo(options->getMapType());
        if (computers[0] != 0 && options->isRandomMapMode() && map != NULL) {
            MapSettings settings = map->m_settings;
            if (!settings.unk_0x10)
                addReason(String(localizedText(2511)));
        }
        if (hostIsSpectator && computers[0] != 0 && people != 0)
            addReason(String(localizedString("NO_HOST_SPEC_WITH_AI")));
        if (filesNotYetSent())
            addReason(String(localizedText(9716)));
        for (GameOptionsPlayer *player : players) {
            if (isOneOf(player->mHumanity, {2, 3, 6})) {
                if (player->mMultiPlayerGameVersion != g_gameVersionManager->getVersion()) {
                    String text;
                    text.Format(localizedText(9698), player->mHumanPlayerName.cString());
                    addReason(text);
                }
                unsigned int checksum = player->mDatFileCrc;
                unsigned int expected = const_cast<GameDataSet *>(
                                            getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                                            ->GetDataFileChecksum();
                if (ModPackage *mod = g_modManager->getDataMod())
                    expected = mod->getDataChecksum();
                if (checksum != expected) {
                    String text;
                    text.Format(localizedString("GAMEDATA_CRC_CHECK"), player->mHumanPlayerName.cString());
                    addReason(text);
                }
            }
        }
    }

    int mode = getGameOptions().pointer->mGameMode;
    if ((mode == 5 || mode == 3 || mode == 4) && getScenario().pointer == NULL)
        addReason(String(localizedText(9666)));

    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        mode = getGameOptions().pointer->mGameMode;
        if (mode == 5 || mode == 3 || mode == 4) {
            unsigned int count = static_cast<BaseScenario *>(getScenario().pointer)->getActivePlayerCount().m_value;
            if (people > count)
                addReason(String(localizedText(9667), count));
            if (static_cast<TribeScenario *>(getScenario().pointer)->hasIndividualConditions() && people != count)
                addReason(String(localizedText(9669), count));
        }
    }
    return reason;
}

// 0x657040, 0x653620 (lambda), 0x653ac0 (lambda)
void GameSetupScreen::confirmRemovePlayer(CommPlayerIndexIncludingGaia number,
                                          const ref_ptr<PlayerNameDropDownData> &previous)
{
    String text(localizedText(9672), m_comm->getPlayerName(number).m_name.cString());
    popupYesNoDialog(
        text,
        [this, number, previous]() {
            m_comm->kickPlayer(&g_commPlayers.m_players.m_items[number.m_value - 1], Dropped);
            int line = static_cast<DropDownPanel *>(m_slots[number.m_value - 1].m_nameDropDown.get())
                           ->FindLine([previous](const TextPanel::Line *const &line) {
                               ref_ptr<PlayerNameDropDownData> data(
                                   static_cast<PlayerNameDropDownData *>(line->m_data.pointer));
                               return data.pointer->equals(previous.pointer);
                           });
            setPlayerFromNameLine(ScenarioPlayerIndexNoGaia(number.m_value - 1), line);
        },
        [] {});
}

// 0x657ce0
void GameSetupScreen::leave()
{
    close(Result());
}

// 0x657da0
//
// The lobby's chat line sent from its input field: a line that starts with
// ';' goes to the players of this player's team (the team buttons' states
// alike), '#' to the others, '*' to every place; any other line to every
// player. The field is emptied after.
// 0.859: every call, test and argument in order; the executable pushes the
// comparison's 1 or 0 from two branches and counts the first loop down from
// 8 in a frame slot (the compiler's; two forms tried).
void GameSetupScreen::sendChatLine()
{
    GameSetupPlayerSlot *mine = &m_slots[m_comm->getLocalPlayerNumber().m_value - 1];
    const char *text = static_cast<EditPanel *>(m_chatEdit.get())->currentText();
    if (text == NULL || *text == '\0')
        return;
    if (*text == ';') {
        for (unsigned int i = 1; i < 9; i++) {
            ButtonPanel *team = static_cast<ButtonPanel *>(m_slots[i - 1].m_teamButton.get());
            g_chat->setDestination(CommPlayerIndexIncludingGaia(i), team->m_state == static_cast<ButtonPanel *>(mine->m_teamButton.get())->m_state);
        }
        m_comm->sendChatFromLocal(text);
    } else if (*text == '#') {
        for (unsigned int i = 1; i - 1 < g_scenarioPlayerIndexCount.m_value; i++) {
            ButtonPanel *team = static_cast<ButtonPanel *>(m_slots[i - 1].m_teamButton.get());
            g_chat->setDestination(CommPlayerIndexIncludingGaia(i), team->m_state != static_cast<ButtonPanel *>(mine->m_teamButton.get())->m_state);
        }
        m_comm->sendChatFromLocal(text);
    } else if (*text == '*') {
        for (unsigned int i = 1; i < DAT_00aae07c; i++)
            g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        m_comm->sendChatFromLocal(text);
    } else {
        m_comm->sayToAll(text);
    }
    static_cast<EditPanel *>(m_chatEdit.get())->setText("");
}

// Whether a scenario's movie is found: the scenario taken by value, the
// executable's temporary with its flag (launchGame).
// ScenarioServer::getScenario expanded: its result is a temporary the
// executable tracks with a flag bit.
static __forceinline ref_ptr<TribeScenario> scenarioOf(ScenarioServer *server)
{
    return server->m_scenario;
}

static __forceinline bool scenarioHasMovie(const ref_ptr<TribeScenario> &scenario)
{
    bool found = MovieProgramMode::LocateMovie(scenario.pointer->m_movie.cString(), NULL);
    return found;
}

// 0x6571f0, 0x653ee0 (lambda)
// 0.805: the calls and the branches match; the executable zeroes the launch
// level's 0x48 bytes before its constructor runs (as /sdl does for a `new`)
// and lays its frame out in another order.
// The server's scenario read through an expanded
// by-value getter (scenarioOf), which gives the executable's flag bit 0x4 on
// the temporary around the movie's lookup.
// 0.874 with the sequence's items a one-element array
// (lever ag), the array initialised from an empty
// vector (lever ba; `= {}` stays at 0.867).
void GameSetupScreen::launchGame()
{
    if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0) {
        Result result = g_game->restoreGame(m_comm->m_restoreFile);
        if (!result)
            close(result);
        return;
    }

    ScenarioPlayerIndexNoGaia scenarioPlayers(
        getScenario().pointer != NULL
            ? static_cast<TribeScenario *>(getScenario().pointer)->getActivePlayerCount().m_value
            : 0);
    LaunchLevel launch(getGameOptions(), m_comm, scenarioPlayers);
    if (getGameOptions().pointer->mMultiPlayerKind == 1)
        m_comm->readyLaunch();
    launch.run();

    // The computer players get one of their civilization's names.
    int computers[2] = {2, 4};
    for (unsigned int i = 0; i < (unsigned int)getGameOptions().pointer->mNumPlayersExcludingGaia; i++) {
        GameOptionsPlayer &player = getGameOptions().pointer->mPlayerInfo[i];
        for (int *humanity = computers; humanity != computers + 2; humanity++) {
            if (player.mHumanity == *humanity) {
                player.mAiCivNameIndex =
                    (unsigned char)player.mCivilizationChoice.getCivilization()->drawAiNameIndex();
                break;
            }
        }
    }

    GameOptions *options = getGameOptions().pointer;
    int mapType = options->getMapType();
    if (options->isRandomMapMode() && g_randomMapGroupManager->isGroupChosen(ref_ptr<GameOptions>(options)))
        mapType = g_randomMapGroupManager->chooseMap(ref_ptr<GameOptions>(options));
    options->setResolvedMapType(mapType);

    if (options->mMultiPlayerKind == 0) {
        unsigned int count = getGameOptions().pointer->mNumPlayersExcludingGaia;
        for (unsigned int i = count; i < 8; i++)
            options->mPlayerInfo[i].setClosed();
    }
    if (options->mMultiPlayerKind == 1) {
        bool ready[8];
        for (unsigned int i = 0; i < 8; i++)
            ready[i] = m_comm->getPlayer(CommPlayerIndexExcludingGaia(i))->hasPlayer();
    }

    saveGameOptions();
    ref_ptr<GameOptions> startOptions = makeStartOptions();
    if (options->mMultiPlayerKind == 0 && startOptions.pointer->mrefScenarioServer.pointer != NULL
        && startOptions.pointer->mGameMode == 3) {
        std::vector<ref_ptr<SequenceItem> > items[1] = {std::vector<ref_ptr<SequenceItem> >()};
        items[0].push_back(ref_ptr<SequenceItem>(new StopMusic()));
        ref_ptr<RefCounted> server = startOptions.pointer->mrefScenarioServer;
        if (scenarioHasMovie(scenarioOf(static_cast<ScenarioServer *>(server.pointer))))
            items[0].push_back(ref_ptr<SequenceItem>(new MovieSequenceItem(
                static_cast<ScenarioServer *>(server.pointer)->getScenario().pointer->m_movie)));
        items[0].push_back(ref_ptr<SequenceItem>(new MissionScreenSequenceItem(
            static_cast<ScenarioServer *>(server.pointer)->getScenario())));
        ref_ptr<Sequencer> sequencer(new Sequencer(items[0], std::shared_ptr<void>()));
        sequencer.pointer->start([sequencer, startOptions, this]() {
            m_comm->setGameOptions(startOptions.pointer);
            Result result = g_game->startGame();
            if (!result)
                close(result);
        });
    } else {
        m_comm->setGameOptions(startOptions.pointer);
        Result result = g_game->startGame();
        if (!result)
            close(result);
    }
}

// The setting-change handlers, in address order. Each is the function one of
// the Game tab's and the lobby's lists runs when its choice changes; the
// addresses of the lists' lambdas follow the handlers' (the constructor
// connects a lambda that calls one). The six that take a bool are the Game
// tab's check boxes.

// 0x657fb0
//
// The cheats, which the Game tab offers in a multiplayer game only: the
// option takes the box's state.
void GameSetupScreen::setCheatsEnabled(bool state)
{
    getGameOptions().pointer->mCheatsEnabled = state;
    onSettingsChanged();
}

// 0x658340
//
// The game's data set, or one of its mods, chosen: the lobby's own state is
// no longer listened to (0x64f0e0 connects the listener again), and the
// screen is made again from the new data set. Only a data set the player has
// the content of (the subscription state of 3) can be played: it becomes the
// profile's single player data set, the mod that replaces its data file is
// turned on, the comm handler is given that data set's single player options
// and this player's slot is given the provider's id and name. The data set of
// a game that cannot be played is changed back to the options' own.
void GameSetupScreen::setDataSet(GameDataSet *dataSet, ModPackage *mod)
{
    if (m_lobbyStateChanged.m_list != NULL)
        m_lobbyStateChanged.m_list->remove(&m_lobbyStateChanged);
    m_lobbyStateChanged.m_list = NULL;

    if (dataSet->GetSubscriptionState() == SteamApp::INSTALLED) {
        PlayerProfile *profile = static_cast<PlayerProfile *>(getGameOptions().pointer->mParentSettings);
        profile->mrefSinglePlayerGameDataSet = dataSet;
        profile->m_singlePlayerMod = reinterpret_cast<int>(mod);
        g_modManager->setModInUse(mod);
        ref_ptr<GameOptions> &singlePlayer = dataSet->m_id != 0 ? profile->m_expansionsSinglePlayerOptions : profile->m_conquerorsSinglePlayerOptions;
        m_comm->setGameOptions(singlePlayer.pointer);

        GameOptionsPlayer &player = getGameOptions().pointer->mPlayerInfo[m_comm->getLocalPlayerIndex().m_value];
        IComm_Provider *provider = m_comm->m_provider;
        player.setHumanPlayer(provider->getLocalSteamId(), String(provider->getPersonaName(0)));
        createControls();
    } else {
        promptDataSetFromStore(this, dataSet->GetSubscriptionState());
        // The field's drop-down list is its m_control (+0x1c, `push [eax+0x1c]`
        // at 0x6584be; fieldscan.py checks it), not +0x24, read
        // through a placeholder class whose members would sit after RefCounted's
        // eight bytes and an eight-byte pad.
        int line = getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_id << 16;
        m_dataSetField.pointer->m_control.get()->SetChoice(line);
    }
}

// 0x6584f0
//
// The difficulty: the level of a number, Hardest first.
void GameSetupScreen::setDifficulty(int value)
{
    getGameOptions().pointer->mrefDifficulty = g_difficulties[value];
    onSettingsChanged();
}

// 0x658540
//
// The ending age: the starting one is kept, and the ending one is raised to
// it when it is lower.
// Exact with the options asked first for the age, then for the call,
// as the executable calls them.
void GameSetupScreen::setEndingAge(int value)
{
    int startingAge = getGameOptions().pointer->mStartingAge;
    getGameOptions().pointer->setAges(startingAge, value);
    onSettingsChanged();
}

// 0x658580
//
// The full tech tree: the option takes the box's state.
void GameSetupScreen::setFullTechTreeEnabled(bool state)
{
    getGameOptions().pointer->mFullTechTreeEnabled = state;
    onSettingsChanged();
}

// 0x6585b0
//
// The game type: the drop-down list goes back to what the options say, and the
// options take the new kind. A scenario (3) is set up on its own screen, whose
// fields are the ones the lobby's list shows; the kinds 2, 7 and 8 hide the
// rows they do not have.
// 0.970: no parameter (the executable's lambda 0x653740
// drops the value and the function returns with a plain ret), the game type's
// list fetched at each use, a switch on the mode, the map handle released
// once, and __declspec(safebuffers) (no stack cookie in the executable).
__declspec(safebuffers) void GameSetupScreen::setGameType()
{
    int choice = static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->GetChoiceValue();
    static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->SetChoice(getGameOptions().pointer->mGameMode);
    m_victoryListNeedsRebuild = 1;
    if (choice == 3) {
        static_cast<DropDownPanel *>(m_gameTypeDropDown.get())->SetChoice(getGameOptions().pointer->mGameMode);
        showScenarioFileScreen();
        m_startingAgeVisible = 1;
        m_endingAgeVisible = 1;
        m_resourcesVisible = 1;
        return;
    }
    {
        ref_ptr<RefCounted> map;
        getGameOptions().pointer->setScenarioServer(map);
    }
    getGameOptions().pointer->setGameMode(choice);
    onSettingsChanged();
    m_startingAgeVisible = 1;
    m_endingAgeVisible = 1;
    m_resourcesVisible = 1;
    switch (getGameOptions().pointer->mGameMode) {
    case 2:
        m_resourcesVisible = 0;
        break;
    case 7:
        m_endingAgeVisible = 0;
        getGameOptions().pointer->mEndingAge = 5;
        break;
    case 8:
        m_startingAgeVisible = 0;
        m_endingAgeVisible = 0;
        getGameOptions().pointer->setAges(6, 5);
        break;
    }
}

// 0x658780
//
// The game speed: the factor of a number. Exact with the factor
// held in a float local (the executable spills the x87 result to the
// argument's slot and stores it with movss; 0.865 stored straight).
void GameSetupScreen::setGameSpeed(int value)
{
    GameOptions *options = getGameOptions().pointer;
    float speed = getGameSpeed(value);
    options->mGameSpeed = speed;
    onSettingsChanged();
}

// A panel's function set (std::function's copy assignment, 0x4667c0, as
// gamesetupscreen_setup.cpp's setFunction).
static inline void assignFunction(std::function<void()> &member, const std::function<void()> &function)
{
    member = function;
}

// 0x6587c0
//
// The lobby's invitation: the provider's matchmaking opens it (its slot 15).
void GameSetupScreen::inviteFriend()
{
    m_comm->m_provider->m_matchmaking->vfunc_15();
}

// 0x6587e0, 0x653bb0 (lambda)
//
// The game's title edited: the field at +0x294 made again with the options'
// title and focused, in the place of the title and its button. Enter makes a
// title that is not empty the options' and puts the title and the button
// back. The lambda 0.877: its calls in order; the executable's String's
// construction stores its members without first zeroing the local, and its
// cookie is pushed, not stored (layout).
// 0.929 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak).
__declspec(safebuffers) void GameSetupScreen::editGameTitle()
{
    m_gameTitleEdit.reset(NULL);
    ui::Rect area(10, -15, 780, 23);
    m_gameTitleEdit = create_input(this, reinterpret_cast<int>(getGameOptions().pointer->mGameTitle.cString()), 0x33, 0,
                             area, true, false, true, false);
    assignFunction(static_cast<EditPanel *>(m_gameTitleEdit.get())->m_onEnter, [this] {
        const char *text = static_cast<EditPanel *>(m_gameTitleEdit.get())->currentText();
        if (text != NULL && *text != '\0') {
            {
                String title(text);
                getGameOptions().pointer->mGameTitle = title;
            }
            onSettingsChanged();
            m_gameTitleEdit.get()->set_visible(0);
            m_gameTitleText.get()->set_visible(1);
            m_changeLobbyNameButton.get()->set_visible(1);
        }
    });
    m_gameTitleText.get()->set_visible(0);
    m_gameTitleEdit.get()->set_visible(1);
    m_changeLobbyNameButton.get()->set_visible(0);
    set_focus_child(m_gameTitleEdit.get());
}

// 0x658980
//
// The game speed's lock, which the Game tab offers in a multiplayer game only:
// the option takes the box's state.
void GameSetupScreen::setSpeedLocked(bool state)
{
    getGameOptions().pointer->mSpeedLocked = state;
    onSettingsChanged();
}

// 0x6589b0
//
// The teams' lock: the option takes the box's state.
void GameSetupScreen::setTeamsLocked(bool state)
{
    getGameOptions().pointer->mTeamsLocked = state;
    onSettingsChanged();
}

// 0x6589e0
//
// The kind of map the location list has chosen is made the options' own.
void GameSetupScreen::setMapLocation()
{
    DropDownPanel *location = static_cast<DropDownPanel *>(m_locationDropDown.get());
    ref_ptr<MapLocationDropDownData> chosen =
        location->GetChosenLineData<MapLocationDropDownData>();
    chosen.pointer->apply(getGameOptions().pointer);
    onSettingsChanged();
}

// 0x658a80
//
// The map's size.
void GameSetupScreen::setMapSize(int value)
{
    getGameOptions().pointer->mMapSize = value;
    onSettingsChanged();
}

// 0x658cb0
//
// The number of players (the Game tab's "Other Players" row).
void GameSetupScreen::setPlayerCount(int value)
{
    getGameOptions().pointer->setPlayerCount(ScenarioPlayerIndexNoGaia(value));
    onSettingsChanged();
}

// 0x658ce0
//
// A player's line of the lobby: the civilization its drop-down list has
// chosen. A player whose slot this computer may change takes it; the screen
// keeps the choice of the line it chose itself.
// (same 0.926: it reads the civilization's list,
// +0x18, not the name's.)
void GameSetupScreen::setPlayerCivilization(ScenarioPlayerIndexNoGaia playerIndex, int previousLine, int newLine)
{
    unsigned int player = playerIndex.m_value;
    DropDownPanel *civilization = static_cast<DropDownPanel *>(m_slots[player].m_civilizationDropDown.get());
    int choice = civilization->GetChoiceValue();
    if (isSinglePlayerOrHost()) {
        GameOptionsPlayer *optionsPlayer = &getGameOptions().pointer->mPlayerInfo[player];
        CivilizationChoice chosen(optionsPlayer->mCivilizationChoice);
        chosen.setFromOldId(choice);
        optionsPlayer->setCivilization(chosen);
    }
    if (m_comm->getLocalPlayerIndex().m_value == player)
        m_clientState.m_civilizationId = static_cast<CivType>(choice);
    onSettingsChanged();
}

// 0x658e40
//
// A player's line of the lobby: its colour's button, from the table of the
// faces of the teams' and colours' buttons (GameOptions::getPlayerChoices's
// first list): the face shown gives the place's player number. (The earlier
// reading of this function took the returned lists' own bytes for the table.)
// Same 0.79: the game's options are asked for at each use, as the executable
// does; the executable destroys the choices
// with the compiler's out-of-line ~PlayerChoices (0x564fa0) where this build
// expands the implicit one. Layout only.
// 0.919 with the choices and the face's index one-element
// arrays (lever ag): the choices zeroed by /sdl as the executable's memset of
// 0x30 shows.
void GameSetupScreen::setPlayerColor(ScenarioPlayerIndexNoGaia playerIndex)
{
    unsigned int player = playerIndex.m_value;
    PlayerChoices choices[1] = {getGameOptions().pointer->getPlayerChoices()};

    ButtonPanel *button = static_cast<ButtonPanel *>(m_slots[player].m_colorButton.get());
    int face = button->m_state;
    int index[1] = {button->m_states[face].notifyId};
    unsigned int number = choices[0].m_faces[index[0]].m_number;

    if (getGameOptions().pointer->mMultiPlayerKind == 0) {
        getGameOptions().pointer->mPlayerInfo[player].setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(number));
    } else {
        m_clientState.m_scenarioPlayerIndex = ScenarioPlayerIndexNoGaia(number);
    }
    onSettingsChanged();
}

// 0x658f30
//
// A player's line of the lobby: its name's drop-down list changed (from the
// line previousLine to newLine). In a game of the lobby (+0x408 of the game's options
// 1), leaving a real person's line puts the list back on it and asks whether
// to remove that person (confirmRemovePlayer, with the new line); otherwise
// the screen's handler takes the new line (0x654f90).
// (same 0.836: it reads the right control, not +0x30, and
// takes the handler outside the lobby too. 0.895 with
// the player as the typed index every caller passes as a class by
// value, and so are the ones it passes to 0x657040 and 0x654f90. Left: the
// cookie kept in a pushed register: layout only.)
void GameSetupScreen::onPlayerNameChosen(ScenarioPlayerIndexNoGaia player, int previousLine, int newLine)
{
    if (getGameOptions().pointer->mMultiPlayerKind == 1) {
        OwnedHandle<Panel> &names = m_slots[player.m_value].m_nameDropDown;
        ref_ptr<PlayerNameDropDownData> chosen =
            static_cast<DropDownPanel *>(names.get())->GetLineData<PlayerNameDropDownData>(newLine);
        ref_ptr<PlayerNameDropDownData> earlier =
            static_cast<DropDownPanel *>(names.get())->GetLineData<PlayerNameDropDownData>(previousLine);
        if (earlier.pointer->isRealPerson()) {
            static_cast<DropDownPanel *>(names.get())->SetChoice(previousLine);
            confirmRemovePlayer(CommPlayerIndexIncludingGaia(player.m_value + 1), chosen);
            return;
        }
    }
    setPlayerFromNameLine(player, newLine);
}

// 0x6590a0
//
// A player's team: the face of its button, kept within the teams the
// scenario has (a team 2 to 5 the scenario lacks becomes 6, "?", when it is
// above the player's team, else the scenario's last). The player whose slot
// this computer changes takes it.
// 0.97: the comparison is with the player's chosen team
// (+0xb0, the field stored after it), not its scenario index (+0xfc);
// the bound tests unsigned as the executable makes them
// (ja/jb), and the scenario's handle released once, by its destructor.
// The button's state's id and the scenario's team count read by
// name (ButtonPanel's +0x54a and +0x140 + 0x68, TribeScenario's +0x4a43),
// not by raw offsets (the same in the browser, web_layout.py --members).
void GameSetupScreen::setPlayerTeam(ScenarioPlayerIndexNoGaia playerIndex, int buttonState)
{
    ButtonPanel *button = static_cast<ButtonPanel *>(m_slots[playerIndex.m_value].m_teamButton.get());
    int face = button->m_state;
    int team = button->m_states[face].notifyId;

    ref_ptr<RefCounted> data = getScenario();
    if (data.pointer != NULL && static_cast<unsigned int>(team - 2) <= 3
        && static_cast<unsigned int>(team - 2)
               >= static_cast<unsigned char>(static_cast<TribeScenario *>(data.pointer)->m_maxTeams)) {
        if (team > getGameOptions().pointer->mPlayerInfo[playerIndex.m_value].mUserChosenTeam)
            team = 6;
        else
            team = static_cast<unsigned char>(static_cast<TribeScenario *>(data.pointer)->m_maxTeams) + 1;
    }

    GameOptions *options = getGameOptions().pointer;
    bool store = true;
    if (isSinglePlayerOrHost()) {
        options->mPlayerInfo[playerIndex.m_value].mUserChosenTeam = team;
        store = m_comm->getLocalPlayerIndex().m_value == playerIndex.m_value
                && isHumanOrSpectator(options->mPlayerInfo[playerIndex.m_value].mHumanity);
    }
    if (store)
        m_clientState.m_teamIndex = static_cast<Team::Id>(team);
    onSettingsChanged();
}

// 0x659400
//
// The population limit.
void GameSetupScreen::setPopulationLimit(int value)
{
    getGameOptions().pointer->mPopulationLimit = value;
    onSettingsChanged();
}

// 0x659430
//
// The I'm Ready! check box toggled: on (true) or off (false). The box shows
// m_clientState.m_isReady. Off cancels the countdown. On, this player is
// ready once no file is being transferred, the files have come and the
// connections are ready; a failure is told in a dialog. Ready, it reports
// the poor connections; then it refreshes.
//
void GameSetupScreen::setReady(bool start)
{
    static_cast<ButtonPanel *>(m_readyCheckBox.get())->set_state(m_clientState.m_isReady);
    if (!start) {
        cancelCountdown(1);
        m_isStarting = false;
        m_clientState.m_isReady = false;
    } else {
        if (g_nullScenarioPlayerIndex.m_value == m_clientState.m_scenarioPlayerIndex.m_value) {
            int playerIndex = m_comm->getLocalPlayerIndex().m_value;
            m_clientState.m_scenarioPlayerIndex = getGameOptions().pointer->mPlayerInfo[playerIndex].mScenarioPlayerIndex;
        }
        if (isTransferringFiles()) {
            popupOKDialog(get_text(0x263b), NULL, std::function<void()>());
        } else if (isMultiplayerClient() && hasFileTransferFailed()) {
            popupOKDialog(localizedText(0x3341), NULL, std::function<void()>());
        } else if (!isMultiplayerHost() && !hasReceivedFiles()) {
            popupOKDialog(get_text(0x25f5), NULL, std::function<void()>());
        } else if (!areConnectionsReady()) {
            popupOKDialog(localizedString("LOBBY_PLAYERS_CONNECTION_NOT_READY"), NULL,
                          std::function<void()>());
        } else {
            m_clientState.m_isReady = true;
            reportPoorConnections();
        }
    }
    onSettingsChanged();
}

// 0x659660
//
// The recorded game: the option takes the box's state.
void GameSetupScreen::setRecordGameEnabled(bool state)
{
    getGameOptions().pointer->mRecordGameEnabled = state;
    onSettingsChanged();
}

// 0x659690
//
// The resources.
void GameSetupScreen::setResourceLevel(int value)
{
    getGameOptions().pointer->mResourceLevel = value;
    onSettingsChanged();
}

// 0x6596c0
void GameSetupScreen::onStartClicked()
{
    if (!startCountdown())
        onSettingsChanged();
}

// 0x6596e0
//
// The starting age: the ending one is kept, and the starting one is lowered to
// it when it is higher.
// Exact with the options asked first for the age, then for the call,
// as the executable calls them.
void GameSetupScreen::setStartingAge(int value)
{
    int endingAge = getGameOptions().pointer->mEndingAge;
    getGameOptions().pointer->setAges(value, endingAge);
    onSettingsChanged();
}

// 0x659720
//
// The positions' randomization: the box shows the opposite of the option, so
// the option takes the box's state inverted.
void GameSetupScreen::setTeamTogether(bool state)
{
    getGameOptions().pointer->mRandomizePositions = !state;
    onSettingsChanged();
}

// 0x659750, 0x653880 (lambda)
//
// The tech tree's button: a world made for the screen (a failure is fatal),
// and the tech tree screen of this player's colour and civilization pushed;
// closing it deletes the world.
// 0.988 with the local player's index a one-element array
// (lever ag).
void GameSetupScreen::showTechTree()
{
    GameOptions *options = getGameOptions().pointer;
    CommPlayerIndexExcludingGaia me[1] = {m_comm->getLocalPlayerIndex()};
    GameOptionsPlayer *player = &options->mPlayerInfo[me[0].m_value];
    FatalOnFailure(g_game->createWorld(true));
    g_screenStack->push(new TechTreeScreen([] { g_game->deleteWorld(); }, options, NULL,
                                           options->getPlayerColor(me[0]),
                                           player->mCivilizationChoice.getCivilization()->m_id));
}

// 0x6598e0
//
// The treaty's length.
void GameSetupScreen::setTreatyLength(int value)
{
    getGameOptions().pointer->mTreatyLength = value;
    onSettingsChanged();
}

// 0x659910
void GameSetupScreen::onLobbyStateChanged()
{
    if (m_clientState.m_isReady)
        setReady(false);
    m_victoryListNeedsRebuild = 1;
}

// 0x659930
//
// The victory condition's amount.
void GameSetupScreen::setVictoryAmount(int value)
{
    getGameOptions().pointer->mVictory.getAmount() = value;
    onSettingsChanged();
}

// 0x659950
//
// The victory condition's kind: it has no amount of its own.
void GameSetupScreen::setVictoryType(int value)
{
    m_victoryAmountListNeedsRebuild = 1;
    GameOptions *options = getGameOptions().pointer;
    options->mVictory.getType() = value;
    options->mVictory.getAmount() = 0;
    onSettingsChanged();
}

// 0x659990
//
// The game's visibility.
void GameSetupScreen::setRevealMap(int value)
{
    getGameOptions().pointer->mVisibility = value;
    onSettingsChanged();
}

// 0x659cc0
//
// Which of the players of a game are in the local game (the array is the
// game's options' players): 1 for this computer's player and the computer
// players, 0 for the others. The count is tested and walked unsigned, and
// the index is a named local (the executable's stack cookie;
// 0.66 otherwise).
void GameSetupScreen::markLocalPlayers(int *inLocalGame, int count)
{
    if (inLocalGame == NULL || static_cast<unsigned int>(count) >= 9)
        return;
    GameOptions *options = getGameOptions().pointer;
    for (unsigned int i = 0; i < static_cast<unsigned int>(count); i++) {
        ScenarioPlayerIndexNoGaia index = options->getLocalPlayerIndex(ScenarioPlayerIndexNoGaia(i));
        inLocalGame[i] = i == index.m_value;
    }
}

// 0x65edb0
//
// The options of a single player game are kept, so that the next game of the
// same kind starts from them.
void GameSetupScreen::saveGameOptions()
{
    if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0)
        return;
    if (getGameOptions().pointer->mMultiPlayerKind != 0
        && !m_comm->IsHost())
        return;
    // TODO(decomp): the original saves the options through their virtual
    // table's slot 2, whose Result it lets go at once.
    Result saved = getGameOptions().pointer->save();
    saved.inspected = true;
}

// 0x65ee90
//
// The host's notice of the countdown to every player (a second of it, or the
// start cancelled: 0x29a, 0x29b).
void GameSetupScreen::sendCountdownNotice(int command)
{
    m_comm->sendToAll(CommPacketPreGameNotify(CommPacketPreGameNotify::STARTNOTIFY, command));
}

// 0x65eeb0, 0x65eed0: a note in the lobby's chat and the packet that carries
// it are in another unit's file.

// The client state's copy assignment, member by member, as the executable
// expands it in 0x65efb0 (the files' statuses through the vector's own
// assignment). __forceinline here, not in the shared header (rule 36).
static __forceinline void assignClientState(CommPacketPreGameClientState &to,
                                            const CommPacketPreGameClientState &from)
{
    static_cast<CommPacket &>(to) = from;
    to.m_civilizationId = from.m_civilizationId;
    to.m_scenarioPlayerIndex = from.m_scenarioPlayerIndex;
    to.m_teamIndex = from.m_teamIndex;
    to.m_isInLobby = from.m_isInLobby;
    to.m_isReady = from.m_isReady;
    to.m_datFileCrc = from.m_datFileCrc;
    to.m_multiPlayerGameVersion = from.m_multiPlayerGameVersion;
    to.m_fileTransferStatuses = from.m_fileTransferStatuses;
    to.m_workshopSubscribeStatus = from.m_workshopSubscribeStatus;
}

// 0x65efb0
//
// In a lobby with a game set up, the state this computer tells the host is the
// one the screen keeps, and it is sent.
void GameSetupScreen::sendClientState()
{
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        return;
    if (!(m_sentClientState != m_clientState))
        return;
    assignClientState(m_sentClientState, m_clientState);
    m_comm->sendToHost(m_clientState);
}

// 0x65f340
//
// The countdown's text in the lobby's chat: the game starting, the game
// starting in some seconds, or the game cancelled. The chat is scrolled to
// its last line.
// 0.825 with the last test as <= 1, the executable's
// constant; 0.985 with localizedText forced inline (the executable
// expands it at all five texts); left, the frame slots of the countdown's
// formatting, layout only.
void GameSetupScreen::showCountdown(int seconds)
{
    if (seconds == 0x29a) {
        addChatLine(localizedText(0x2f4d), 1);
    } else if (seconds == 0x29b) {
        addChatLine(localizedText(0x333a), 1);
    } else if (seconds == 5) {
        addChatLine(String(localizedText(0x2f4a), seconds).cString(), 1);
        addChatLine(localizedText(0x2f4e), 1);
        addChatLine(localizedText(0x2f4f), 1);
    } else if (seconds <= 1) {
        addChatLine(localizedText(0x2f4b), 1);
    } else {
        addChatLine(String(localizedText(0x2f4a), seconds).cString(), 1);
    }
    static_cast<TextPanel *>(m_chatText.get())->scroll(7, 0, 1);
}

