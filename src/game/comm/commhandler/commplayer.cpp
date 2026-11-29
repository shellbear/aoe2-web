// commplayer.cpp: the players of a game as the network code knows them
// (commplayer.h). Partly reconstructed: the constructors, which the static
// initialiser of the players runs before main, and what the comm handler's
// reset reaches: the players' clear and what it calls in this file.
//
// Original path: game/comm/commhandler/commplayer.cpp, the path its checks
// pass (0x5975c0, 0x5976b0). The file runs from 0x5963a0 to 0x598dd0:
// - in front of it lie the comm players' stopwatch and two constructors
//   that are probably CommPlayerDroppedMessage's
//   (game/comm/commhandler/commplayertimer.cpp), and 0x5960a0, a function of
//   another file.
// - it starts with instances of templates (`??$`, which sort first), from
//   0x5963a0 to 0x5968c0, among them the std::map's node making (0x5963a0)
//   and insertion (0x596740) for the turns' commands. Then the constructors (CommPlayer's at 0x596a20, the
//   players' at 0x596ab0, and 0x596b40, the move constructor of a class of
//   three Strings and a bool that 0x5979f0 makes), the destructors (the
//   players' array's at 0x596c10, std::_Tree's, std::array's and std::map's
//   at 0x596c70, 0x596d20 and 0x596d70, CommPlayer's at 0x596dc0), the
//   map's iterator (0x597000), CommPlayer's default constructor's closure
//   (0x597090, `??_F`), and from 0x5970f0 the std::map's members whose names
//   start with an underscore. The methods follow from 0x5975c0, every name in
//   lower case: addTurnCmds (0x5975c0) and cleanTurnCmds (0x5976b0), whose
//   log texts name them, then clear (0x597760, which sorts behind
//   cleanTurnCmds) and the players' clear (0x5977d0, the same name of the
//   next class), on to setIndex (0x598d40) and 0x598da0.
// - at 0x598dd0 a constructor starts the next file (the vote controller's,
//   game/comm/commhandler/commhandlervotecontroller.cpp, or one in front of
//   it).
// Its static initialiser is 274 (0x418520): the players (0xaf1af8), whose
// destructor it registers (0x9a6b60, the compiler's). Initialisers 271 to
// 273 (two Strings of the slide show's texts, 0xaad4fc and 0xaad524, and an
// object that only has a destructor, 0x9a6b10) come before it; whose they
// are is not settled.
//
// The names getPreGameClientState and setIndex are ours, chosen to sort
// where the functions lie (between 0x5984b0 and 0x5985a0, and
// between 0x598ca0 and 0x598d50).
//
// Not written here, as they come from templates or from the compiler:
//   0x5963a0 to 0x5968c0   instances of templates (std::map's _Buynode and
//                          _Insert_at among them)
//   0x596c10               TypedIndexArray<CommPlayer, 8>'s destructor
//   0x596c70, 0x596d20,    the destructors of std::_Tree, std::array and
//   0x596d70               std::map
//   0x596dc0               CommPlayer's destructor
//   0x597000               the map's iterator's operator++
//   0x597090               CommPlayer's default constructor's closure
//   0x5970f0 to 0x597580   the std::map's members (_Buyheadnode at 0x5970f0,
//                          _Buynode0, _Freenode0, _Erase at 0x597220, ...)
//   0x9a6b60               the players' destructor, registered at exit
// Written here though not this file's: LocalizedString's GetText (0x5970a0,
// engine/reflect/pending.h), an inline function the compiler kept out of
// line among this file's code (its name starts with a capital: it sorts
// between `??_F` and the std::map's members). 0x5985b0 is
// ScenarioServer::getScenario (game/campaign/scenarioserver.cpp), the
// linker's one copy of the getters with its
// code. 0x596fa0 is the map's iterator's operator-- (a template's instance).
// Not reconstructed yet: everything else from 0x5963a0 to
// 0x598dd0: 0x598430 (getOnlineId) and the methods from 0x5984b0 to
// 0x598560, 0x598a20, and 0x598da0. Written: CommPlayer's move assignment
// (0x596e30) and CommPlayers' packPlayers (0x598a70), CommPlayers'
// broadcastText (0x5976a0). CommPlayerName's move constructor
// (0x596b40) is the compiler's.

#include "game/comm/commhandler/commplayer.h"

#include "Decomp/Placeholders.h"

#include "game/comm/com_q.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/commpregamehoststate.h"
#include "game/ai/aiscripts.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/comm/com_speed.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlccampaign.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/uicolor.h"

// Defined here.

// The invalid indices of three kinds (TypedIndex<...>::Null in the Definitive
// Edition), -1 in the executable's .data. Their files are not settled (a
// template's static data lies with the first file that uses it); they are
// defined here, with their contents, until those files are known.
CommPlayerIndexIncludingGaia g_nullCommPlayerIndexIncludingGaia = CommPlayerIndexIncludingGaia{0xffffffff};     // 0xaad300
// The host of a game without a network: player 1 (0xaad530; the comm
// handler's getLocalPlayerNumber outside a multiplayer game).
CommPlayerIndexIncludingGaia g_offlineLocalPlayerNumber = CommPlayerIndexIncludingGaia{1};               // 0xaad530
CommPlayerIndexExcludingGaia g_nullCommPlayerIndexExcludingGaia = CommPlayerIndexExcludingGaia{0xffffffff};     // 0xaad534
ScenarioPlayerIndexNoGaia g_nullScenarioPlayerIndex = ScenarioPlayerIndexNoGaia{0xffffffff};           // 0xaad538

// 0x418520 (static initialiser 274)
CommPlayers g_commPlayers;              // 0xaf1af8

// Whether a value is one of a list of values. Inline: the tests of the
// humanity expand it; the list is a temporary array the loop runs through,
// which leaves the functions without a stack cookie (as in
// game/comm/commhandler/commhandler.cpp).
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// The text of a number in the player's language, "" for none (-2) or when
// there is no such text. Inline: the binary expands it.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x596a20
CommPlayer::CommPlayer(CommPlayerIndexExcludingGaia index) : m_index(index)
{
}

// 0x596ab0
CommPlayers::CommPlayers()
{
    for (unsigned int i = 0; i < 8; i++)
        m_players.m_items[i].setIndex(CommPlayerIndexExcludingGaia(i));
}

// CommPacketPreGameClientState's assignment, member by member: the
// executable expands the compiler's here (0x596e30), which this build keeps
// out of line (game/comm/commhandler/commhandler.cpp calls its
// copy, 0x57d2e0, in both).
static __forceinline void assignClientState(CommPacketPreGameClientState &to, const CommPacketPreGameClientState &from)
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

// 0x596e30
// The connection is moved with ref_ptr's move assignment, whose returned
// copy is dropped.
CommPlayer &CommPlayer::operator=(CommPlayer &&other)
{
    assignClientState(CommHandler::get()->m_hostState2.m_preGameClientStates[getIndexIncludingGaia().m_value],
                      CommHandler::get()->m_hostState2.m_preGameClientStates[other.getIndexIncludingGaia().m_value]);
    CommHandler::get()->getGameOptions().pointer->movePlayer(m_index, other.m_index);
    unk_0x0 = other.unk_0x0;
    unk_0x4 = other.unk_0x4;
    m_channel = std::move(other.m_channel);
    m_timer = other.m_timer;
    m_state = other.m_state;
    other.clear();
    return *this;
}

// 0x5970a0
const char *LocalizedString::GetText() const
{
    if (!m_isLocalized)
        return m_keyOrText.cString();
    if (m_id != -2)
        return StyledPanel::GetString(m_id);
    if (m_keyOrText.Length() == 0)
        return "";
    const char *text = g_localization->GetString(m_keyOrText.cString());
    return text != NULL ? text : "";
}

// 0x5975c0
void CommPlayer::addTurnCmds(unsigned int turn, unsigned int count)
{
    if (g_syncLogger->FUN_0076bc60(15))
        g_syncLogger->FUN_005785d0(__FILE__, 396, 15, "CommPlayer::addTurnCmds: Player %d |  for Turn %d |  add %d cmds.",
                                   (unsigned long)getIndexIncludingGaia().m_value, turn, count);
    std::map<unsigned int, unsigned int>::iterator found = m_turnCmds.find(turn);
    if (found == m_turnCmds.end() || found->second < count)
        m_turnCmds[turn] = count;
}

// 0x5976a0
// Through CommHandler::s_instance (0xaf1af4), as the executable reads it, not
// g_commHandler: the same object.
void CommPlayers::broadcastText(const char *text)
{
    CommHandler::s_instance->sayToAll(text);
}

// 0x5976b0
// The records of the turns up to this one let go, each logged.
void CommPlayer::cleanTurnCmds(unsigned int turn)
{
    if (m_turnCmds.size() == 0)
        return;
    std::map<unsigned int, unsigned int>::iterator it = m_turnCmds.begin();
    while (it != m_turnCmds.end()) {
        if (it->first <= turn) {
            if (g_syncLogger->FUN_0076bc60(15))
                g_syncLogger->FUN_005785d0(__FILE__, 431, 15,
                                           "CommPlayer::cleanTurnCmds: Player:%d | for Turn:%d  | remove %d cmds.",
                                           (unsigned long)getIndexIncludingGaia().m_value, it->first, it->second);
            m_turnCmds.erase(it++);
        } else {
            ++it;
        }
    }
}

// 0x597760
void CommPlayer::clear()
{
    m_timer.clear();
    unk_0x0 = 0;
    unk_0x4 = 0;
    m_state = 5;
    m_channel = NULL;
    getPreGameClientState()->clear();
    CommHandler::get()->m_commandQueue.FlushPlayer(getIndexIncludingGaia());
}

// 0x5977d0
void CommPlayers::clear()
{
    for (int i = 0; i < 8; i++)
        m_players.m_items[i].clear();
}

// 0x597800
void CommPlayer::drop()
{
    bool playing = isHumanPlaying();
    GameOptionsPlayer *player = getGameOptionsPlayer();
    if (playing)
        player->setHumanLeft();
    else
        player->setClosed();
    m_channel = NULL;
    setFinalState(3);
}

// 0x5978b0
const String &CommPlayer::getAiScript()
{
    return getGameOptionsPlayer()->mAiScriptBaseName;
}

// 0x5978c0
ref_ptr<Civilization> CommPlayer::getCivilization()
{
    return const_cast<Civilization *>(getGameOptionsPlayer()->mCivilizationChoice.getCivilization());
}

// 0x597930
const ColorPlayerSet *CommPlayer::getColors()
{
    return &g_uiPlayerColors[getColorIndex()];
}

// 0x597940
int CommPlayer::getColorIndex()
{
    if (isSpectator())
        return 6;
    ref_ptr<GameOptions> options = CommHandler::get()->getGameOptions();
    return options.pointer->getPlayerColor(m_index);
}

// 0x5979f0
// 0.86: the calls, the branches and the texts match. This build calls
// localizedText out of line for the two numbers that are not constants (the
// civilization's name and the place's), where the executable expands it, and
// expands the name's move constructor at one of the two returns, where the
// executable calls it (0x596b40) at both; the frame is laid out in another
// order. Forcing localizedText inline, everywhere or only for the
// two numbers, gives 0.828 (13 more instructions than the executable's).
CommPlayerName CommPlayer::getDisplayName(int form)
{
    GameOptionsPlayer *player = getGameOptionsPlayer();
    int humanity = player->mHumanity;
    if (humanity == 1)
        return CommPlayerName(localizedText(9684), String(), String());     // "Closed"
    if (humanity == 0)
        return CommPlayerName(localizedText(9685), String(), String());     // "Open"
    if (humanity == 6)
        return CommPlayerName(player->mHumanPlayerName, localizedText(10269), String());   // "Spectator"

    CommPlayerName name((String()), String(), String());
    ref_ptr<RefCounted> server = CommHandler::get()->getGameOptions().pointer->mrefScenarioServer;
    String civilization;
    civilization = localizedText(player->mCivilizationChoice.getCivilization()->m_nameId);
    name.m_civilization = civilization;
    if (isHuman(humanity)) {
        name.m_name = player->mHumanPlayerName;
    } else {
        String computer(player->mAiPlayerName);
        if (computer.Length() == 0)
            computer = player->mCivilizationChoice.getCivilization()->getAiName(player->mAiCivNameIndex);
        name.m_name = computer;
    }

    if (humanity == 4) {
        WorldPlayer *worldPlayer = getWorldPlayer();
        bool knownScript = false;
        if (player->mAiScriptBaseName.Length() != 0) {
            name.m_script = String(player->getAiScriptName().GetText());
            for (const AiScript &script : g_aiScripts) {
                if (String(script.m_name.GetText()) == String(player->getAiScriptName().GetText())) {
                    knownScript = true;
                    break;
                }
            }
        }
        ScenarioServer *scenarioServer = static_cast<ScenarioServer *>(server.pointer);
        if (form != 2 && worldPlayer != NULL && worldPlayer->m_nameMode != 0) {
            switch (worldPlayer->m_nameMode) {
            case 1:
                name.m_name = name.m_script;
                break;
            case 2:
                if (scenarioServer != NULL) {
                    if (scenarioServer->getDlcCampaignScenario().pointer == NULL)
                        name.m_name = scenarioServer->getScenario().pointer->getAiRulesFileName(
                            player->mScenarioPlayerIndex.m_value);
                }
                break;
            case 3:
                if (scenarioServer != NULL) {
                    if (scenarioServer->getDlcCampaignScenario().pointer == NULL)
                        name.m_name = scenarioServer->getScenario().pointer->getAiRulesFileName(
                            player->mScenarioPlayerIndex.m_value);
                }
                if (form != 1)
                    name.m_name = name.m_name + " (" + name.m_script + ")";
                break;
            }
        } else if (scenarioServer != NULL) {
            String placeName;
            const ScenarioText *place =
                ref_ptr<TribeScenario>(scenarioServer->m_scenario).pointer->getPlaceName(player->mScenarioPlayerIndex);
            placeName = place->m_textId != -2 ? localizedText(place->m_textId) : place->m_text.cString();
            if (placeName.Length() != 0)
                name.m_name = placeName;
        } else if (!knownScript && name.m_script.Length() != 0) {
            name.m_name = name.m_script;
            name.m_isScriptName = true;
        }
    }
    return name;
}

// 0x598310
GameOptionsPlayer *CommPlayer::getGameOptionsPlayer()
{
    unsigned int index = m_index.m_value;
    return &CommHandler::get()->getGameOptions().pointer->mPlayerInfo[index];
}

// 0x598330
CommPlayer *CommPlayers::getHost()
{
    return &m_players.m_items[getHostIndex().m_value];
}

// 0x598350
CommPlayerIndexExcludingGaia CommPlayers::getHostIndex()
{
    return CommPlayerIndexExcludingGaia(CommHandler::get()->getHostPlayerNumber().m_value - 1);
}

// 0x598380
int CommPlayer::getHumanity()
{
    return getGameOptionsPlayer()->mHumanity;
}

// 0x598390
unsigned int CommPlayer::getLatency()
{
    if (m_channel.pointer == NULL)
        return 0;
    return CommHandler::get()->m_speed->getLatency(getIndexIncludingGaia());
}

// 0x5983c0
CommPlayer *CommPlayers::getLocalPlayer()
{
    return &m_players.m_items[getLocalIndex().m_value];
}

// 0x5983e0
CommPlayerIndexExcludingGaia CommPlayers::getLocalIndex()
{
    return CommPlayerIndexExcludingGaia(CommHandler::get()->getLocalPlayerNumber().m_value - 1);
}

// 0x598410
CommPlayerIndexExcludingGaia CommPlayers::getPlayerCount()
{
    return CommPlayerIndexExcludingGaia(CommHandler::get()->getGameOptions().pointer->mNumPlayersExcludingGaia);
}

// 0x598430
unsigned long long CommPlayer::getOnlineId()
{
    if (m_channel.pointer == NULL)
        return 0;
    return getChannel()->getOnlineId();
}

// 0x598450
TimeSystem::TimeMs CommPlayer::getPingTime()
{
    return m_timer.elapsed();
}

// 0x598460
CommPlayer *CommPlayers::getPlayerOfSteamId(unsigned long long steamId)
{
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *player = &m_players.m_items[i];
        if (player->m_channel.pointer != NULL && player->getChannel()->getOnlineId() == steamId)
            return player;
    }
    return NULL;
}

// 0x5984b0
std::vector<CommPlayer *> CommPlayers::getPlayersOf(WorldPlayerIndexIncludingGaia index)
{
    std::vector<CommPlayer *> players;
    for (unsigned int i = 0; i < 8; i++) {
        if (index == m_players.m_items[i].getWorldPlayerIndex())
            players.push_back(&m_players.m_items[i]);
    }
    return players;
}

// 0x598580
CommPacketPreGameClientState *CommPlayer::getPreGameClientState()
{
    return &CommHandler::get()->m_hostState2.m_preGameClientStates[getIndexIncludingGaia().m_value];
}

// 0x5985a0
unsigned long long CommPlayer::getReservedSteamId()
{
    return getGameOptionsPlayer()->mSteamId;
}

// 0x598610
ScenarioPlayerIndexNoGaia CommPlayer::getScenarioPlayerIndex()
{
    return getGameOptionsPlayer()->mScenarioPlayerIndex;
}

// 0x598630
WorldPlayerIndexIncludingGaia CommPlayer::getViewWorldPlayerIndex()
{
    if (isSpectator())
        return WorldPlayerIndexIncludingGaia(1);
    return getGameOptionsPlayer()->mWorldPlayerArrayIndexIncludingGaia;
}

// 0x598670
int CommPlayer::getTeam()
{
    return getGameOptionsPlayer()->getTeam();
}

// 0x598690
unsigned int CommPlayer::getTimeSinceHeard()
{
    if (m_channel.pointer == NULL)
        return 0;
    unsigned int heard = getChannel()->getLastHeardTime();
    return TimeSystem::GetMilliseconds() - heard;
}

// 0x5986b0
bool CommPlayer::getTurnCmds(unsigned int turn, unsigned int *count)
{
    *count = 0;
    std::map<unsigned int, unsigned int>::iterator found = m_turnCmds.find(turn);
    if (found == m_turnCmds.end())
        return false;
    *count = found->second;
    return true;
}

// 0x598700
WorldPlayer *CommPlayer::getWorldPlayer()
{
    if (hasWorldPlace()) {
        BaseWorld *world = g_game->world.get();
        if (world != NULL) {
            WorldPlayerIndexIncludingGaia index = getWorldPlayerIndex();
            if (g_nullWorldPlayerIndex.m_value != index.m_value)
                return world->m_players[index.m_value].get();
        }
    }
    return NULL;
}

// 0x598750
WorldPlayerIndexIncludingGaia CommPlayer::getWorldPlayerIndex()
{
    return getGameOptionsPlayer()->mWorldPlayerArrayIndexIncludingGaia;
}

// 0x598770
CommPlayer *CommPlayers::getLocalPlayerIfAny()
{
    CommPlayerIndexExcludingGaia index = getLocalIndex();
    if (g_nullCommPlayerIndexExcludingGaia.m_value == index.m_value)
        return NULL;
    return &m_players.m_items[index.m_value];
}

// 0x5987a0
char CommPlayer::hasResigned()
{
    return g_game->player_resigned[getIndexIncludingGaia().m_value];
}

// 0x5987e0
bool CommPlayer::hasTimedOut(unsigned int limit)
{
    return getTimeSinceHeard() > limit;
}

// 0x598800
bool CommPlayer::isPlaying()
{
    return isOneOf(getHumanity(), {2, 4});
}

// 0x598840
bool CommPlayer::hasPlayer()
{
    return isOneOf(getHumanity(), {2, 4, 6});
}

// 0x598880
bool CommPlayer::hasWorldPlace()
{
    return isOneOf(getHumanity(), {2, 3, 4});
}

// 0x5988c0
bool CommPlayer::isHost()
{
    return CommHandler::get()->getHostPlayerIndex().m_value == m_index.m_value;
}

// 0x5988f0
bool CommPlayer::isHumanLeft()
{
    return getHumanity() == 3;
}

// 0x598900
bool CommPlayer::isHumanPlaying()
{
    return getHumanity() == 2;
}

// 0x598910
bool CommPlayer::isHuman(int humanity)
{
    return isOneOf(humanity, {2, 3});
}

// 0x598950
bool CommPlayer::isHuman()
{
    return isOneOf(getHumanity(), {2, 3});
}

// 0x598990
bool CommPlayer::isInLobby()
{
    return getPreGameClientState()->m_isInLobby;
}

// 0x5989a0
bool CommPlayer::isLocal()
{
    return CommHandler::get()->getLocalPlayerIndex().m_value == m_index.m_value;
}

// 0x5989d0
bool CommPlayer::isOpen()
{
    return getHumanity() == 0;
}

// 0x5989e0
bool CommPlayer::isPeer()
{
    return isOneOf(getHumanity(), {2, 6});
}

// 0x598a20
bool CommPlayer::isPerson()
{
    return isOneOf(getHumanity(), {2, 3, 6});
}

// 0x598a60
bool CommPlayer::isSpectator()
{
    return getHumanity() == 6;
}

// 0x598a70
// Each slot no one takes is given the next player behind it, who leaves his
// own. 0.916: the executable orders the loop's counters differently.
void CommPlayers::packPlayers()
{
    unsigned int count = 0;
    for (unsigned int i = 0; i < 8; i++) {
        if (m_players.m_items[i].hasPlayer() || m_players.m_items[i].isPerson()) {
            count++;
        } else {
            for (unsigned int j = i + 1; j < 8; j++) {
                if (m_players.m_items[j].hasPlayer() || m_players.m_items[j].isPerson()) {
                    m_players.m_items[i] = std::move(m_players.m_items[j]);
                    count++;
                    break;
                }
            }
        }
    }
    CommHandler::get()->getGameOptions().pointer->setPlayerCount(ScenarioPlayerIndexNoGaia(count));
}

// 0x598b20
void CommPlayer::addPing()
{
    m_timer.start();
}

// 0x598b30
void CommPlayer::answerPing(TimeSystem::TimeMs time)
{
    m_timer.stopAt(time);
    CommHandler::get()->m_speed->setLatency(getIndexIncludingGaia(), m_timer.elapsed());
}

// 0x598b70
void CommPlayer::resign()
{
    if (isHumanPlaying())
        getGameOptionsPlayer()->setHumanLeft();
    else if (isSpectator())
        getGameOptionsPlayer()->setClosed();
    setFinalState(2);
    unk_0x0 = 0;
    m_channel = NULL;
}

// 0x598bf0
void CommPlayer::setHuman(unsigned long long steamId, String name)
{
    getGameOptionsPlayer()->setHumanPlayer(steamId, static_cast<String &&>(name));
}

// 0x598c90
void CommPlayer::openSlot()
{
    getGameOptionsPlayer()->setOpen();
}

// 0x598ca0
void CommPlayer::setSpectator(unsigned long long steamId, String name)
{
    getGameOptionsPlayer()->setSpectator(steamId, static_cast<String &&>(name));
}

// 0x598d40
void CommPlayer::setIndex(CommPlayerIndexExcludingGaia index)
{
    m_index = index;
}

// 0x598d50
void CommPlayer::setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index)
{
    getGameOptionsPlayer()->setScenarioPlayerIndex(index);
}

// 0x598d70
void CommPlayer::setTeam(int team)
{
    getGameOptionsPlayer()->setTeam(team);
}

// 0x598da0
void CommPlayer::setTurnSpeed(unsigned char speed, unsigned char latency)
{
    CommHandler::get()->m_speed->setReportedSpeed(getIndexIncludingGaia(), speed, latency);
}

// 0x598bd0
void CommPlayer::setFinalState(int state)
{
    if (m_state == 5)
        m_state = state;
}
