// gameoptionsplayer.cpp: a player of a game's options
// (gameoptionsplayer.h). Partly reconstructed: the constructor and the reset
// that GameOptions' constructor reaches, the details a saved game's options
// show (getDetails).
//
// Original path: not known (provisional, after the Definitive Edition's).
// The file runs from 0x613b70 to 0x6160b0: in front of it
// game/settings/gameoptions.cpp ends with 0x6139c0 (which passes its
// "CurrentGameOptionsVersion"), behind it the file of the game speeds and
// the score's options starts with the instances of templates (0x6160b0).
// The compiler emits a file's functions in the order of their decorated
// names: the instances of templates that start it (0x613b70 to 0x614010:
// std::max, the readers of its members), the constructor (0x614100),
// CivilizationChoice's move assignment (0x614230, `??4`), then the methods.
// Its texts lie from 0x9cd154 to 0x9cd4a0.
//
// Not written here: std::max's instance (0x613b70). Not
// reconstructed yet (the run does not reach them):
//   0x614cb0, 0x614cc0     a getter, and the making of a player's
//                          civilization from its choice
//   0x614ec0               the reading of a player (the texts of its checks
//                          name the members)
//   0x615540 to 0x615a30   the ratings and small helpers, but for
//                          setHumanPlayer (0x615820)

#include "game/settings/gameoptionsplayer.h"

#include <stdlib.h>

#include <algorithm>
#include <initializer_list>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/indent.h"
#include "engine/core/mainthread.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"
#include "game/ai/aiscripts.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/tribescenario.h"
#include "game/dlc/civilization.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/game.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/gameoptions.h"
#include "game/settings/multiplayerquickmatchoptions.h"

// Defined here.

// The invalid index of a player in the world. Its file is not settled: it
// lies at the start of .data (0xaab914), behind the LocalizedString
// constants of the static initialisers 6 to 121, which belong to the first
// object files of the link, and in front of the data of the files behind
// engine/core/errors.cpp; it is a template's static data
// (TypedIndex<...>::Null in the Definitive Edition), which lies with the
// first file that uses it. Defined here, with its contents, as the comm
// players' kinds are in game/comm/commhandler/commplayer.cpp, until that
// file is known.
WorldPlayerIndexIncludingGaia g_nullWorldPlayerIndex = WorldPlayerIndexIncludingGaia{0xffffffff};     // 0xaab914

// The civilization of a number. Ours, and inline (the original's is likely
// an accessor of game/dlc/civilization.h): the search takes the address of
// the number, which gives the functions that expand it their stack cookie,
// as the binary has them.
inline Civilization *findCivilization(int id)
{
    return g_civilizations.Find(id);
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

const int GameOptionsPlayer::VERSION;

// The instances of the readers and writers of the player's members, the
// templates' (engine/serialize/streamserializer.h), in the order of their
// decorated names. 0x613b70 in front of them is std::max of two unsigned
// chars, the library's.

// 0x613b90
template
Result ReadWithTypeConversion<char, int>(const char *file, int line, const char *expression, Stream *stream,
                                         int *value);

// 0x613d00 (also the world's, the score's mode's and the master players'
// types', the same instance)
template
Result ReadWithTypeConversion<unsigned char, int>(const char *file, int line, const char *expression,
                                                  Stream *stream, int *value);

// 0x613e70
template
Result SRead<unsigned long long>(const char *file, int line, const char *expression, Stream *stream,
                                 unsigned long long *value);

// 0x613f50
Result SWrite(const char *file, int line, const char *expression, Stream *stream, CivilizationChoice *value)
{
    return PassOn(value->Write(stream));
}

// 0x614010
template
Result SWrite<unsigned long long>(const char *file, int line, const char *expression, Stream *stream,
                                  const unsigned long long *value);

// 0x614100
GameOptionsPlayer::GameOptionsPlayer()
    : mCivilizationChoice(CivilizationMode::get(1), ref_ptr<const Civilization>(findCivilization(1)))
{
    reset(ScenarioPlayerIndexNoGaia(0));
}

// 0x614230
CivilizationChoice &CivilizationChoice::operator=(CivilizationChoice &&other)
{
    mrefCivilizationMode = static_cast<ref_ptr<const CivilizationMode> &&>(other.mrefCivilizationMode);
    mrefSpecificCivilization = static_cast<ref_ptr<const Civilization> &&>(other.mrefSpecificCivilization);
    return *this;
}

// 0x614310
void GameOptionsPlayer::reset(ScenarioPlayerIndexNoGaia index)
{
    mCivilizationChoice = CivilizationChoice(CivilizationMode::get(1), ref_ptr<const Civilization>(findCivilization(1)));
    mScenarioPlayerIndex = index;
    mUserChosenTeam = 1;
    mResolvedTeam = 0;
    mAiCivNameIndex = 0;
    mMultiPlayerGameVersion = 0;
    mDatFileCrc = 0;
    mAiScriptBaseName.Clear(false);
    mHumanPlayerName.Clear(false);
    mHumanity = 1;
    mWorldPlayerArrayIndexIncludingGaia = g_nullWorldPlayerIndex;
    mOverrideScenarioColorTableId = -1;
}

// 0x614450
void GameOptionsPlayer::resetAiScript()
{
    static String s_noScript;
    mAiCivNameIndex = 0;
    mAiScriptBaseName = s_noScript;
}

// 0x614510
void GameOptionsPlayer::clearHuman()
{
    mHumanPlayerName.Clear(false);
    mSteamId = 0;
    mMultiPlayerGameVersion = 0;
    mDatFileCrc = 0;
    mPlayer_DM_ELO = 0;
    mPlayer_RM_ELO = 0;
}

// 0x614550
LocalizedString GameOptionsPlayer::getAiScriptName() const
{
    return ::getAiScriptName(mAiScriptBaseName);
}

// Whether a humanity is one of a list (2, 3 and 6: a person's). Ours, and
// inline: the list is a temporary of the test, whose room the executable
// reuses for the texts' arguments.
static inline bool isOneOf(int humanity, std::initializer_list<int> values)
{
    for (int value : values) {
        if (humanity == value)
            return true;
    }
    return false;
}

// 0x6145b0
// Each name is led by the indent of its depth: the human's name (a person:
// humanity 2, 3 or 6), the humanity, a computer's script, the
// civilization, the indices in the world and the scenario, the two teams;
// then a person's Steam id, data file CRC and game version. Same 0.94:
// registers only (the executable keeps the indent's text in a register and
// reloads the list, this build the reverse); the calls, texts, arguments'
// kinds and tests are the executable's. A range-for over the three values
// in place of isOneOf scored 0.70, std::find 0.86.
void GameOptionsPlayer::getDetails(std::vector<std::pair<String, String>> *details, int depth)
{
    String indent = Indent(depth);
    const char *prefix = indent.cString();
    ref_ptr<const Civilization> civilization = mCivilizationChoice.getCivilization();
    if (isOneOf(mHumanity, {2, 3, 6}))
        addDetail(*details, String("%sName", prefix), String(mHumanPlayerName.cString()));
    addDetail(*details, String("%sHumanity", prefix), MultiPlayerQuickMatchOptions::getHumanityText(mHumanity));
    if (mHumanity == 4)
        addDetail(*details, String("%sAI Script Base Name", prefix), String(mAiScriptBaseName));
    addDetail(*details, String("%sCivilization", prefix), String(civilization.pointer->getName()));
    addDetail(*details, String("%sWorld Player Index (Including Gaia)", prefix),
              String("%d", mWorldPlayerArrayIndexIncludingGaia.raw()));
    addDetail(*details, String("%sScenario Player Index", prefix), String("%d", mScenarioPlayerIndex.raw()));
    addDetail(*details, String("%sTeam (user chosen)", prefix), String("%d", mUserChosenTeam));
    addDetail(*details, String("%sTeam (resolved)", prefix), String("%d", mResolvedTeam));
    if (isOneOf(mHumanity, {2, 3, 6})) {
        addDetail(*details, String("%sSteam ID", prefix), String("%llu", mSteamId));
        addDetail(*details, String("%s.dat file Crc", prefix), String("%d", static_cast<unsigned int>(mDatFileCrc)));
        addDetail(*details, String("%sMP Game Version", prefix), String("%d", mMultiPlayerGameVersion));
    }
}

// 0x614cb0
int GameOptionsPlayer::getOverrideColor() const
{
    return mOverrideScenarioColorTableId;
}

// 0x614cc0
//
// The humanities of the players a person plays: 2 a human, 3 (TODO(decomp):
// not identified), 6 a spectator. A spectator's choice stays one only where
// spectators are allowed; any other player in a spectator's choice is made
// a random one (the mode 1).
//
// 0.872: the code is the same but for a stack cookie
// this build gives the frame (for the list of humanities and the address of
// the last name index) and the executable does not: safebuffers keeps it
// off; the rest is frame slots (layout only).
__declspec(safebuffers) void GameOptionsPlayer::makeValid(bool allowSpectators)
{
    if (mCivilizationChoice.getMode()->m_id == 2) {
        bool person = false;
        for (int humanity : {2, 3, 6}) {
            if (mHumanity == humanity) {
                person = true;
                break;
            }
        }
        if (person && allowSpectators) {
            setSpectator(mSteamId, mHumanPlayerName);
        } else {
            if (mHumanity == 6)
                setHumanPlayer(mSteamId, mHumanPlayerName);
            mCivilizationChoice.setMode(CivilizationMode::get(1).pointer);
        }
    } else if (mHumanity == 6) {
        setHumanPlayer(mSteamId, mHumanPlayerName);
    }

    if (mHumanity == 4) {
        unsigned char last = (unsigned char)(mCivilizationChoice.getCivilization()->getAiNameCount() - 1);
        mAiCivNameIndex = Min(mAiCivNameIndex, last);
    } else {
        resetAiScript();
    }

    bool person = false;
    for (int humanity : {2, 3, 6}) {
        if (mHumanity == humanity) {
            person = true;
            break;
        }
    }
    if (!person)
        clearHuman();
}

// 0x614ec0
Result GameOptionsPlayer::Read(Stream *stream)
{
    unsigned int version = 0;
    RESULT_CHECK(SRead("", 0, "& version", stream, &version));
    RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& mScenarioPlayerIndex", stream, &mScenarioPlayerIndex.m_value));
    RESULT_CHECK(ReadWithTypeConversion<signed char>("", 0, "& mOverrideScenarioColorTableId", stream,
                                                     &mOverrideScenarioColorTableId));
    if (version < 2)
        mOverrideScenarioColorTableId--;
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& mUserChosenTeam", stream, &mUserChosenTeam));
    if (version > 3)
        RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&mResolvedTeam", stream, &mResolvedTeam));
    RESULT_CHECK(SRead("", 0, "& mDatFileCrc", stream, &mDatFileCrc));
    RESULT_CHECK(SRead("", 0, "& mMultiPlayerGameVersion", stream, &mMultiPlayerGameVersion));
    RESULT_CHECK(SRead("", 0, "& mCivilizationChoice", stream, &mCivilizationChoice));
    RESULT_CHECK(SRead("", 0, "& mAiScriptBaseName", stream, &mAiScriptBaseName));
    RESULT_CHECK(SRead("", 0, "& mAiCivNameIndex", stream, &mAiCivNameIndex));
    if (version > 2)
        RESULT_CHECK(SRead("", 0, "&mAiPlayerName", stream, &mAiPlayerName));
    RESULT_CHECK(SRead("", 0, "& mHumanPlayerName", stream, &mHumanPlayerName));
    RESULT_CHECK(SRead("", 0, "& mHumanity", stream, &mHumanity));
    RESULT_CHECK(SRead("", 0, "& mSteamId", stream, &mSteamId));
    RESULT_CHECK(SRead("", 0, "& mWorldPlayerArrayIndexIncludingGaia", stream, &mWorldPlayerArrayIndexIncludingGaia));
    if (version > 4) {
        RESULT_CHECK(SRead("", 0, "&mPlayer_DM_ELO", stream, &mPlayer_DM_ELO));
        RESULT_CHECK(SRead("", 0, "&mPlayer_RM_ELO", stream, &mPlayer_RM_ELO));
    }
    return Result("", 0);
}

// 0x615820
// 0.923 with the local id's test in the executable's
// operand order: getUserStat takes the id as an 8-byte class by value in
// the executable (built in place on the stack, lever w; the Steam
// matchmaking interface is out of scope), the name's store comes later.
void GameOptionsPlayer::setHumanPlayer(unsigned long long steamId, String name)
{
    mSteamId = steamId;
    mHumanity = 2;
    mHumanPlayerName = static_cast<String &&>(name);
    int fromLobby = -1;
    if (steamId == g_game->comm_handler->m_provider->getLocalSteamId())
        fromLobby = 0;
    mPlayer_DM_ELO = g_game->comm_handler->m_provider->m_matchmaking->getUserStat(steamId, "STAT_ELO_DM", fromLobby);
    mPlayer_RM_ELO = g_game->comm_handler->m_provider->m_matchmaking->getUserStat(steamId, "STAT_ELO_RM", fromLobby);
    resetAiScript();
}

// 0x615540
void GameOptionsPlayer::setCivilization(CivilizationChoice choice)
{
    if (choice.getCivilizationId() == 33)
        mHumanity = 6;
    mCivilizationChoice = static_cast<CivilizationChoice &&>(choice);
}

// 0x6155d0
// 0.87: the same stores and call; the executable loads the name before the
// stores, this build pushes it after them (`+name`, lever cc, changes
// nothing; layout only).
void GameOptionsPlayer::setLoadedPlayer(int humanity, WorldPlayerIndexIncludingGaia index, const char *name)
{
    mHumanity = humanity;
    mWorldPlayerArrayIndexIncludingGaia = index;
    mHumanPlayerName = name;
}

// The scenario a server serves, a counted copy (inline: the returned copy's
// flag word is the caller's, lever ii).
static __forceinline ref_ptr<TribeScenario> scenarioOf(ScenarioServer *server)
{
    return server->m_scenario;
}

// 0x6155f0
//
// The name is made in a String of its own from the expression that reads
// it, with the scenario's counted pointer as its temporary.
// 0.963: the scenario through scenarioOf.
void GameOptionsPlayer::setScenarioPlace(const PlayerChoiceFace &face)
{
    mScenarioPlayerIndex = ScenarioPlayerIndexNoGaia(face.m_number);
    int civilization = face.m_civilization;
    GameOptions *options = CommHandler::get()->getGameOptions().pointer;
    if (options != NULL) {
        ref_ptr<RefCounted> server = options->mrefScenarioServer;
        if (server.pointer != NULL) {
            String name;
            const ScenarioText *place =
                scenarioOf(static_cast<ScenarioServer *>(server.pointer)).pointer->getPlaceName(mScenarioPlayerIndex);
            if (place->m_textId != -2) {
                _itoa_s(place->m_textId, DAT_00ada368, 100, 10);
                const char *text = g_localization->GetString(DAT_00ada368);
                name = text != NULL ? text : "";
            } else {
                name = place->m_text.cString();
            }
            mAiPlayerName = name;
        }
    }
    if (civilization != -1)
        mCivilizationChoice.setFromOldId(civilization);
}

// 0x615780
void GameOptionsPlayer::setComputer(String script)
{
    clearHuman();
    mHumanity = 4;
    mAiScriptBaseName = static_cast<String &&>(script);
}

// 0x615800
void GameOptionsPlayer::setClosed()
{
    clearHuman();
    resetAiScript();
    mHumanity = 1;
    mWorldPlayerArrayIndexIncludingGaia = g_nullWorldPlayerIndex;
}

// 0x615940
void GameOptionsPlayer::setHumanLeft()
{
    resetAiScript();
    mHumanity = 3;
}

// 0x615960
void GameOptionsPlayer::setOpen()
{
    clearHuman();
    resetAiScript();
    mHumanity = 0;
    mWorldPlayerArrayIndexIncludingGaia = g_nullWorldPlayerIndex;
}

// 0x615980
void GameOptionsPlayer::setSpectator(unsigned long long steamId, String name)
{
    resetAiScript();
    mHumanity = 6;
    mCivilizationChoice.setFromOldId(33);
    mSteamId = steamId;
    mHumanPlayerName = static_cast<String &&>(name);
    mWorldPlayerArrayIndexIncludingGaia = g_nullWorldPlayerIndex;
}

// 0x615a20
void GameOptionsPlayer::setOverrideColor(int color)
{
    mOverrideScenarioColorTableId = color;
}

// 0x615a30
void GameOptionsPlayer::setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index)
{
    mScenarioPlayerIndex = index;
}

// 0x615a40
Result GameOptionsPlayer::Write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "VERSION", stream, &VERSION));
    int scenarioPlayerIndex = mScenarioPlayerIndex.m_value;
    RESULT_CHECK(SWrite("", 0, "mScenarioPlayerIndex", stream, &scenarioPlayerIndex));
    RESULT_CHECK(SWriteWithTypeConversion<signed char>("", 0, "mOverrideScenarioColorTableId", stream,
                                                       &mOverrideScenarioColorTableId));
    char team = (char)mUserChosenTeam;
    RESULT_CHECK(SWrite("", 0, "mUserChosenTeam", stream, &team));
    team = (char)mResolvedTeam;
    RESULT_CHECK(SWrite("", 0, "mResolvedTeam", stream, &team));
    RESULT_CHECK(SWrite("", 0, "mDatFileCrc", stream, &mDatFileCrc));
    RESULT_CHECK(SWrite("", 0, "mMultiPlayerGameVersion", stream, &mMultiPlayerGameVersion));
    RESULT_CHECK(SWrite("", 0, "mCivilizationChoice", stream, &mCivilizationChoice));
    RESULT_CHECK(SWrite("", 0, "mAiScriptBaseName", stream, &mAiScriptBaseName));
    RESULT_CHECK(SWrite("", 0, "mAiCivNameIndex", stream, &mAiCivNameIndex));
    RESULT_CHECK(SWrite("", 0, "mAiPlayerName", stream, &mAiPlayerName));
    RESULT_CHECK(SWrite("", 0, "mHumanPlayerName", stream, &mHumanPlayerName));
    RESULT_CHECK(SWrite("", 0, "mHumanity", stream, &mHumanity));
    RESULT_CHECK(SWrite("", 0, "mSteamId", stream, &mSteamId));
    RESULT_CHECK(SWrite("", 0, "mWorldPlayerArrayIndexIncludingGaia", stream, &mWorldPlayerArrayIndexIncludingGaia));
    RESULT_CHECK(SWrite("", 0, "mPlayer_DM_ELO", stream, &mPlayer_DM_ELO));
    RESULT_CHECK(SWrite("", 0, "mPlayer_RM_ELO", stream, &mPlayer_RM_ELO));
    return Result("", 0);
}

// 0x5e5e70 (the executable's copy lies in an earlier file, not reconstructed)
Result SRead(const char *file, int line, const char *expression, Stream *stream, String *value)
{
    Result result = PassOn(value->Read(stream));
    return result;
}

// 0x5e5ff0 (the executable's copy lies in an earlier file, not reconstructed)
Result SWrite(const char *file, int line, const char *expression, Stream *stream, String *value)
{
    return PassOn(value->Write(stream));
}
