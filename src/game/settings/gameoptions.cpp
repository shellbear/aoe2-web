// gameoptions.cpp: the options of a game (gameoptions.h). Partly
// reconstructed: the constructor, the reset to the defaults that a new
// player profile's options reach, the player index the setup screen asks
// for (getLocalPlayerIndex), the choices of the teams and colours
// (0x60e9f0), the content the game may use (getDlcOptions), the details a
// saved game's options show (getDetails) and the registration with the
// reflection, which Engine::createTypes calls thirtieth.
//
// Original path: not known (provisional). The file runs from 0x60a2b0
// (game/settings/gamemode.cpp ends in front of it) to 0x613b70, where
// game/settings/gameoptionsplayer.cpp starts with the instances of
// templates. The compiler emits a file's functions in the order of their
// decorated names: the instances of templates (0x60a2b0 to 0x60b1b0: the
// readers of the members by type, std::vector's), the constructors
// (0x60b2c0, and 0x60b4b0, which passes no data set and no parent), the
// destructors, then the methods; the names here are chosen to sort as they
// lie (makeValid, reset, resetGame, resetPlayer, save, ...,
// setResolvedMapType, setUserChosenMapType). It holds
// ReflectTypeCustom<GameOptions>'s functions, written as explicit
// specialisations; getTypeInfo is written, the others not yet: the
// destructor (0x60b820), read (0x610340, 0x6103d0), write
// (0x6138b0, 0x613940), describe (0x60c9b0, 0x60c910) and create (0x60c870); the
// registration lies between read and write, as the order of the decorated
// names has it.
//
// Not reconstructed yet (the run does not reach them): the reading
// (0x610f30, whose checks name the members), the writing and the
// description of the options ("GameOptions: \n{\n", 0x60d420),
// makeValid (0x610230: 0x60f2f0, then 0x610210), and the other methods.

#include "game/settings/gameoptions.h"

#include <stdlib.h>

#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "engine/core/clamp.h"
#include "engine/core/guid.h"
#include "engine/core/indent.h"
#include "engine/core/mainthread.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/serialize/serializestream.h"
#include "game/dlc/dlccampaign.h"
#include "game/settings/settingsexchange.h"
#include "engine/strings/strings.h"
#include "game/ai/aiscripts.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/tribescenario.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/limitedcivpool.h"
#include "game/settings/gamemode.h"
#include "game/settings/mapinfo.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/gamespeed.h"
#include "game/settings/victorytype.h"
#include "mapsize.h"

// The civilizations' Find by a number is not instantiated here: the
// executable's callers in this file give the key's copy a stack cookie, as
// when the compiler does not see its body (game/dlc/civilization.h; its
// instance is 0x59c990, game/comm/commpregameclientstate.cpp).
extern template Civilization *CivilizationTree::Find<int>(const int &key);

// Whether a list of numbers holds a value (0x46ab30, engine/sound/sound.cpp,
// which no header declares).
bool contains(const std::vector<int> &values, const int &value);

// The version the options are written in.
extern const float CurrentGameOptionsVersion = 1006.0f;     // 0x9cc940

// The names of the visibilities and their table (0xaadf6c to 0xaadfc0 and
// 0xaf2be0). Their original file is not known: the initialisers (381 to
// 385) lie behind game/settings/victorytype.cpp's. The compiler makes each
// name in .data (true, the number, an empty String), so a name's
// initialiser only registers its destructor; the table is made as a
// temporary table of copies, copied in turn (the entries' copy constructor
// is 0x622b80, their destructor 0x604af0, game/settings/agetable.cpp, where
// the ages' table, which lies there, has the same one). The names are
// ours; the compiler emits the initialisers in an order of their names that
// ours do not keep.

// 0x41e930 (static initialiser 361)
// The four texts and the table the static initialisers 361 to 365 make (0xaade04
// to 0xaade50 and 0xaf2b48). No instruction reads the table. Its entries have
// the shape of the visibilities'; the name is ours, from the texts.
static LocalizedString s_gameTypeDefault(9742);       // "Default"
// 0x41e8e0 (static initialiser 362)
static LocalizedString s_gameTypeConquest(4321);      // "Conquest"
// 0x41e980 (static initialiser 363)
static LocalizedString s_gameTypeExploration(4322);   // "Exploration"
// 0x41e9d0 (static initialiser 364)
static LocalizedString s_gameTypeText4323(4323);
// 0x41e750 (static initialiser 365)
static std::array<VisibilityEntry, 4> s_gameTypes = std::array<VisibilityEntry, 4>{{
    {0, s_gameTypeDefault},
    {1, s_gameTypeConquest},
    {2, s_gameTypeExploration},
    {3, s_gameTypeText4323},
}};

// 0x421600 (static initialiser 381)
static LocalizedString s_visibilityNormal(9755);      // "Normal"
// 0x4215b0 (static initialiser 382)
static LocalizedString s_visibilityExplored(9756);    // "Explored"
// 0x421560 (static initialiser 383)
static LocalizedString s_visibilityAllVisible(9757);  // "All Visible"
// 0x421510 (static initialiser 384)
static LocalizedString s_visibilityNoFog(9758);       // "No Fog"
// 0x421380 (static initialiser 385)
std::array<VisibilityEntry, 4> g_visibilities = std::array<VisibilityEntry, 4>{{
    {0, s_visibilityNormal},
    {1, s_visibilityExplored},
    {2, s_visibilityAllVisible},
    {3, s_visibilityNoFog},
}};

// 0x622b80
// The entries' move constructor (the compiler's), which the tables'
// initialisers call for their temporaries' entries.
KEPT_OUT_OF_LINE_CALLED(VisibilityEntry::VisibilityEntry);

// 0x622c10
// A table's destructor (std::array's, the compiler's).
KEPT_OUT_OF_LINE_CALLED(std::array<VisibilityEntry, 4>::~array);

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The same with the result bound to a reference (serialize): the
// executable keeps two result slots in turn there, as a reference bound to
// each check's temporary gives (0.705 against 0.667 unbound). Every expression
// it is given returns a Result by value.
#define RESULT_CHECK_BOUND(expression)          \
    {                                           \
        const Result &checked = (expression);   \
        if (checked.failure)                    \
            return checked;                     \
        checked.inspected = true;               \
    }

// The reading of an array of eight chars (0x5e5cf0): the instance lies in
// game/filetypes/savegame/savegamefileheader.cpp's span, the first file to
// use it, which defines it.
Result SRead(const char *file, int line, const char *expression, Stream *stream, char (*text)[8]);

// The players' places in the scenario of an old stream (before 1002), one
// after the other (0x60beb0, written with the readers' instances below).
template <>
class StreamSerializer<ScenarioPlayerIndexNoGaia[8]> {
public:
    static Result Read(Stream *stream, ScenarioPlayerIndexNoGaia (*value)[8]);
};

// The instances of the exchanges serialize makes, as the order of their
// decorated names lays them out (the exchanges' Do follow the constructors,
// from 0x60b8e0). Each is the template's (engine/serialize/serializestream.h,
// game/settings/settingsexchange.h). Not written here: 0x60b040, std::vector
// <int>'s resize with a value (the library's), and 0x60b1b0, the copy
// constructor of a vector of pairs of Strings (describe's copy).

// 0x60a2b0
template
Result Exchange<bool>(const char *file, int line, const char *expression, SerializeStream *pS, bool *value);

// 0x60a360
template
Result Exchange<float>(const char *file, int line, const char *expression, SerializeStream *pS, float *value);

// 0x60a410
template
Result Exchange<std::array<GameOptionsPlayer, 8>>(const char *file, int line, const char *expression, SerializeStream *pS,
                                      std::array<GameOptionsPlayer, 8> *value);

// 0x60a4c0 (also the campaign progress's difficulty, 0x620780)
template
Result Exchange<ref_ptr<const Difficulty> >(const char *file, int line, const char *expression, SerializeStream *pS,
                                            ref_ptr<const Difficulty> *value);

// 0x60a570
template
Result Exchange<ref_ptr<const DlcOptions> >(const char *file, int line, const char *expression, SerializeStream *pS,
                                            ref_ptr<const DlcOptions> *value);

// 0x60a620 (also the profiles' data sets, the same code)
template
Result Exchange<ref_ptr<const GameDataSet> >(const char *file, int line, const char *expression, SerializeStream *pS,
                                             ref_ptr<const GameDataSet> *value);

// 0x60a6d0
template
Result Exchange<String>(const char *file, int line, const char *expression, SerializeStream *pS, String *value);

// 0x60a780
template
Result Exchange<unsigned long long>(const char *file, int line, const char *expression, SerializeStream *pS,
                                    unsigned long long *value);

// 0x60a830
template
Result ExchangeMarker<int>(const char *file, int line, const char *expression, SerializeStream *pS, int value);

// 0x60a8d0
template
Result ExchangeWithTypeConversion<unsigned char, bool>(const char *file, int line, const char *expression,
                                                      SerializeStream *pS, bool *value);

// 0x60a950
template
Result ExchangeWithTypeConversion<int, int>(const char *file, int line, const char *expression, SerializeStream *pS,
                                            int *value);

// 0x60a9d0
template
Result ReadWithTypeConversion<unsigned char, bool>(const char *file, int line, const char *expression,
                                                  SerializeStream *pS, bool *value);

// 0x60ab40
template
Result SRead<int[9]>(const char *file, int line, const char *expression, Stream *stream, int (*value)[9]);

// 0x60ac20
Result SRead(const char *file, int line, const char *expression, Stream *stream,
             ScenarioPlayerIndexNoGaia (*value)[8])
{
    Result result = PassOnReference(StreamSerializer<ScenarioPlayerIndexNoGaia[8]>::Read(stream, value));
    return result;
}

// 0x60ace0
Result SRead(const char *file, int line, const char *expression, Stream *stream, CivilizationChoice *value)
{
    Result result = PassOn(value->Read(stream));
    return result;
}

// 0x60adb0
Result SRead(const char *file, int line, const char *expression, Stream *stream, GameOptionsPlayer *value)
{
    Result result = PassOn(value->Read(stream));
    return result;
}

// 0x60ae80
// The writer's result returned directly (0.96; a named
// result copies it once more); the executable's exception states are
// numbered otherwise (layout only).
Result SWrite(const char *file, int line, const char *expression, Stream *stream, GameOptionsPlayer *value)
{
    return PassOn(value->Write(stream));
}

// 0x60af40
// SWriteWithTypeConversion<unsigned char, bool> (the exchange's
// writer as a copy of that template with its result named gives 0.448, the
// shared template's unnamed result 0.407, kept as the int's
// instances 0x543f50 and 0x6160b0 are exact with it).
// Same 0.41: the executable expands the byte's write (SWrite of an unsigned
// char: the stream's Write of a copy, the result passed on) where the
// template calls SWrite's instance; the value, the size and the stream's
// call are the same. Left as the shared template has it: a specialization
// here expanding it (an inline byte writer passing the result on) reaches
// 0.86, but lobbybrowsersettings.cpp instantiates the same
// template, and two bodies of one instance break the one-definition rule.
// The executable's value is normalised (test, setne) as a conversion to bool
// would be; none of the forms tried gave both that and the flags.
template
Result SWriteWithTypeConversion<unsigned char, bool>(const char *file, int line, const char *expression,
                                                    Stream *stream, const bool *value);

// 0x60b2c0
GameOptions::GameOptions(int kind, const ref_ptr<const DlcOptions> &dlcOptions, Settings *parent)
    : Settings(parent), mInternalVersion(1006.0f), mParentSettings(parent), mrefDlcOptions(dlcOptions),
      mNumPlayersExcludingGaia(-1), mMultiPlayerKind(kind)
{
    reset();
}

// 0x60b4b0
GameOptions::GameOptions()
    : Settings(NULL), mInternalVersion(1006.0f), mParentSettings(NULL), mNumPlayersExcludingGaia(-1), mMultiPlayerKind(2)
{
    reset();
}

// 0x60b6a0
// UniqueFile's inline constructors (uniquefile.h), kept out of line here for
// serialize: of a path and its CRC, then the empty one (0x60b720).
KEPT_OUT_OF_LINE_CALLED(UniqueFile::UniqueFile);

// 0x60b720
KEPT_OUT_OF_LINE_CALLED(UniqueFile::UniqueFile);

// 0x60b7e0
// UniqueFile's move assignment (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(UniqueFile::operator=);

// 0x60b820 (deleting)
// The reflection's type's, the compiler's (slot 0).
KEPT_OUT_OF_LINE_CALLED(ReflectTypeCustom<GameOptions>::~ReflectTypeCustom);

// The exchanges' Do, by the stream's direction. The String's (0x60bc50) is
// an explicit specialization defined in its class (serializestream.h); the
// executable keeps it out of line: claimed below (compare.py
// scores a claim against the instance it names, not
// bool's instance).

// 0x60b8e0, 0x60b9a0 and 0x60bd00 score 0.84, 0.72 and 0.89: as int's
// instance of the same template (0x56d2c0, serializestream.h), the
// executable keeps flags for its returned results in the frame; the test,
// the reads and the writes of a copy match.

// 0x60b8e0
template
Result StreamExchange<bool>::Do(SerializeStream *pS, bool *value);

// 0x60b9a0
template
Result StreamExchange<float>::Do(SerializeStream *pS, float *value);

// 0x60ba50
template
Result StreamExchangeBySerializer<std::array<GameOptionsPlayer, 8>>::Do(SerializeStream *pS, std::array<GameOptionsPlayer, 8> *value);

// The difficulty's number written in its place (int's SWrite, 0x543f50),
// through an inline writer whose returned result keeps its flag in the
// exchange's frame (exact, as StreamValue).
static inline Result writeDifficultyId(SerializeStream *pS, const int *id)
{
    return SWrite("", 0, "refDifficulty->getId()", pS, id);
}

// 0x60bac0
Result StreamExchange<ref_ptr<const Difficulty> >::Do(SerializeStream *pS, ref_ptr<const Difficulty> *value)
{
    if (pS->m_mode == 0)
        return ReadDifficulty(pS, value);
    return writeDifficultyId(pS, &value->pointer->m_id);
}

// 0x60bb70
template
Result StreamExchangeBySerializer<ref_ptr<const DlcOptions> >::Do(SerializeStream *pS,
                                                                ref_ptr<const DlcOptions> *value);

// 0x60bbe0
template
Result StreamExchangeBySerializer<ref_ptr<const GameDataSet> >::Do(SerializeStream *pS,
                                                                 ref_ptr<const GameDataSet> *value);

// 0x60bc50
// 0.81: the test and the two calls match; the executable keeps a flag for
// each returned result in the frame (as 0x60b8e0's family below; the body
// is serializestream.h's, layout only).
KEPT_OUT_OF_LINE(StreamExchange<String>::Do);

// 0x60bd00
template
Result StreamExchange<unsigned long long>::Do(SerializeStream *pS, unsigned long long *value);

// 0x60bdd0
// Whether two humans (humanity 2 or 3, one who left included) are on the
// same team (2 to 5): each human with a team is compared with the other
// players; the first one with a teammate ends it. No stack cookie on the
// lists of humanities in the executable (safebuffers, as at 0x60e450).
__declspec(safebuffers) bool GameOptions::HumansShareTeam()
{
    int teammates = 0;
    for (GameOptionsPlayer &player : mPlayerInfo) {
        bool human = false;
        for (int humanity : {2, 3}) {
            if (player.mHumanity == humanity) {
                human = true;
                break;
            }
        }
        if (!human)
            continue;
        int team = player.getTeam();
        if (team >= 2 && team <= 5) {
            for (GameOptionsPlayer &other : mPlayerInfo) {
                if (player.mWorldPlayerArrayIndexIncludingGaia.raw() == other.mWorldPlayerArrayIndexIncludingGaia.raw())
                    continue;
                bool otherHuman = false;
                for (int humanity : {2, 3}) {
                    if (other.mHumanity == humanity) {
                        otherHuman = true;
                        break;
                    }
                }
                if (otherHuman && other.getTeam() == team)
                    teammates++;
            }
        }
        if (teammates != 0)
            break;
    }
    return teammates != 0;
}

// 0x60beb0
// Each place in turn, as an int's bytes (the reader's instance is folded
// with unsigned int's, 0x432150); the first failure ends it.
Result StreamSerializer<ScenarioPlayerIndexNoGaia[8]>::Read(Stream *stream, ScenarioPlayerIndexNoGaia (*value)[8])
{
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SRead("", 0, "& ((*pA)[ i ])", stream, &(*value)[i]));
    return Result();
}

// 0x60c870
template <>
void *ReflectTypeCustom<GameOptions>::create()
{
    return new GameOptions();
}

// 0x60c900
void GameOptions::releaseParent(Settings *parent)
{
    mParentSettings = NULL;
}

// 0x60c910
template <>
String ReflectTypeCustom<GameOptions>::describe(int indent) const
{
    return String("%s (Custom)", m_name.cString());
}

// 0x60c9b0
template <>
String ReflectTypeCustom<GameOptions>::describe(void *pObject) const
{
    return Serializer<GameOptions>::describe(*static_cast<GameOptions *>(pObject));
}

// Slot 8, the value's text: the same code as slot 6's, which the linker
// folded it with (the virtual table holds 0x60c9b0 twice).
template <>
String ReflectTypeCustom<GameOptions>::describeValue(void *pObject) const
{
    return Serializer<GameOptions>::describe(*static_cast<GameOptions *>(pObject));
}

// 0x60d0a0
//
// The two numbers this compares the players' humanity with are a local pair,
// 2 and 4, run through by pointer as the executable does. The executable's
// frame has room for one more int than the pair needs (it keeps the hidden
// pointer of its TypedIndex return there), and it has no stack cookie: the
// array is declared with a third, never read element to give the same frame,
// and safebuffers keeps the compiler from adding the cookie the executable
// does not have.
__declspec(safebuffers) ScenarioPlayerIndexNoGaia GameOptions::getLocalPlayerIndex(ScenarioPlayerIndexNoGaia player) const
{
    unsigned int index = player.m_value;
    unsigned int local = 0;
    ScenarioPlayerIndexNoGaia target = mPlayerInfo[index].mScenarioPlayerIndex;
    if (index != 0) {
        int humanities[3] = {2, 4};
        const int *humanity = &mPlayerInfo[0].mHumanity;
        do {
            const int *mode = humanities;
            do {
                if (*humanity == *mode) {
                    if (humanity[-2] == target.m_value)
                        return ScenarioPlayerIndexNoGaia(local);
                    break;
                }
                mode++;
            } while (mode != humanities + 2);
            local++;
            humanity += 0x1a;
        } while (local < index);
    }
    return ScenarioPlayerIndexNoGaia(index);
}

// 0x60ee20
template <>
const std::type_info &ReflectTypeCustom<GameOptions>::getTypeInfo() const
{
    return typeid(GameOptions);
}

// 0x610340
template <>
Result ReflectTypeCustom<GameOptions>::read(const OmJson &json, void *pObject) const
{
    return Serializer<GameOptions>::read(json, *static_cast<GameOptions *>(pObject));
}

// 0x6103d0
template <>
Result ReflectTypeCustom<GameOptions>::read(Stream *pS, void *pObject) const
{
    return StreamSerializer<GameOptions>::Read(pS, static_cast<GameOptions *>(pObject));
}

// 0x60f030
void GameOptions::resetScenarioPlayers()
{
    for (int i = 0; i < 8; i++) {
        mPlayerInfo[i].setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(i));
        mPlayerInfo[i].setOverrideColor(-1);
    }
}

// 0x610450
// 0.894 with the test in the executable's sense,
// `!(version >= 2.04f)`: a version that is not a number takes the old
// serialized path, as there: the calls and arguments match; the executable
// places the read first. Written as `version >= 2.04` with the read first
// the order matches but the frame grows a slot and the stream's
// slots shift (0.681); not kept. Layout only.
// Ehstates.py puts the first divergence at a state store; the
// success returned as Result("", 0) does not change it (0.894): not kept.
Result GameOptions::readFromProfile(float version, Stream *pS)
{
    if (!(version >= 2.04f)) {
        SerializeStream serializeStream(pS, 0);
        RESULT_CHECK(serialize(version, &serializeStream, true));
    } else {
        RESULT_CHECK(read(pS, true));
    }
    return Result();
}

// 0x610650
Result GameOptions::read(Stream *pS, bool unused)
{
    float internalVersion = 0.0f;
    RESULT_CHECK(SRead("", 0, "&internalVersion", pS, &internalVersion));
    if (internalVersion > 1006.0f)
        return Result("", 0, "Invalid internal game options version!");
    mInternalVersion = internalVersion;
    SerializeStream serializeStream(pS, 0);
    return serialize(internalVersion, &serializeStream, true);
}

// 0x610850
void registerGameOptions()
{
    g_reflectRegistry->add(new ReflectTypeCustom<GameOptions>("GameOptions"));
}

// 0x610980
void GameOptions::reset()
{
    resetGame();
    mCustomRandomMapFile = UniqueFile();
    mTradingEnabled = true;
    mTeamBonusesDisabled = false;
    mCustomRandomMapScenarioFile = UniqueFile();
    mNumberOfStartingUnits = 0;
    mAnimalsEnabled = true;
    mPredatorsEnabled = true;
    for (unsigned int i = 0; i < 8; i++)
        resetPlayer(ScenarioPlayerIndexNoGaia(i));
    mVersion = 0;
    mFogOfWarEnabled = true;
    mCheatNotificationsEnabled = true;
    mColoredChatEnabled = true;
    mIsRanked = true;
    mAllowSpectators = false;
    unk_0x78 = false;
    unk_0x80 = true;
    mrefLimitedCivPool = new LimitedCivPool();
    mLobbyVisibilityId = 0;
    mModdedDatasetWorkshopId = 0;
    mModdedDatasetTitle.Clear(false);
    mGuid = Guid(Guid::create());
}

// 0x610bd0
void GameOptions::resetCivPool()
{
    mrefLimitedCivPool = new LimitedCivPool();
}

// 0x610c70
void GameOptions::resetGame()
{
    mGameMode = 0;
    setUserChosenMapType(13);
    setResolvedMapType(-3);
    mMapSize = 1;
    mrefDifficulty = g_difficulties[4];
    mNumPlayersExcludingGaia = 2;
    mResourceLevel = 0;
    mPopulationLimit = 200;
    mGameSpeed = getGameSpeed(1);
    mVisibility = 0;
    mStartingAge = 0;
    mCheatsEnabled = mMultiPlayerKind == 0;
    mEndingAge = 0;
    mTreatyLength = 0;
    mVictory.m_type = 9;
    mVictory.m_amount = 0;
    mRandomizePositions = false;
    mFullTechTreeEnabled = false;
    mTeamsLocked = mMultiPlayerKind == 1;
    mSpeedLocked = false;
    mRecordGameEnabled = mMultiPlayerKind == 1;
}

// 0x610d60
void GameOptions::resetPlayer(ScenarioPlayerIndexNoGaia index)
{
    mPlayerInfo[index.m_value].reset(index);
}

// 0x6135b0
void GameOptions::setResolvedMapType(int type)
{
    mResolvedMapType = type;
}

// 0x613630
// GameOptionsPlayer::setTeam (gameoptionsplayer.h), kept out of line here
// for serialize.
KEPT_OUT_OF_LINE(GameOptionsPlayer::setTeam);

// 0x613650
void GameOptions::setUserChosenMapType(int type)
{
    mUserChosenMapType = type;
}

// 0x613660
// The options of a multiplayer game this computer creates: its user the
// first player, the standard rules without cheats, eight players, the seven
// others open with a random choice (the civilization 15 behind it), then
// made valid. Same 0.90, layout only: the executable keeps the 15 and the
// civilization's counted pointer in locals of its own (with a stack cookie)
// where this build reuses the arguments' slots. The calls and stores match.
void GameOptions::setupCreatedGame(unsigned long long steamId, const String &name)
{
    mPlayerInfo[0].setHumanPlayer(steamId, name);
    mAnimalsEnabled = true;
    mPredatorsEnabled = true;
    mFogOfWarEnabled = true;
    mTradingEnabled = true;
    mTeamBonusesDisabled = false;
    setResolvedMapType(-3);
    clearResolvedTeams();
    mCheatsEnabled = false;
    setPlayerCount(ScenarioPlayerIndexNoGaia(8));
    for (int i = 1; i < 8; i++) {
        mPlayerInfo[i].setCivilization(
            CivilizationChoice(CivilizationMode::get(1), ref_ptr<const Civilization>(g_civilizations.Find(15))));
        mPlayerInfo[i].setOpen();
    }
    mNumPlayersExcludingGaia = 8;
    makeValid();
}

// 0x6137e0
void GameOptions::setScenarioEditorDefaults()
{
    setGameMode(3);
    setPlayerCount(ScenarioPlayerIndexNoGaia(2));
    makeValid();
}

// 0x613810
void GameOptions::setStandardGameRules()
{
    mAnimalsEnabled = true;
    mPredatorsEnabled = true;
    mFogOfWarEnabled = true;
    mCheatsEnabled = true;
    mTradingEnabled = true;
    mTeamBonusesDisabled = false;
    mNumberOfStartingUnits = 0;
    setResolvedMapType(-3);
    clearResolvedTeams();
    makeValid();
}

// 0x613850
void GameOptions::clearResolvedTeams()
{
    for (int i = 0; i < 8; i++)
        mPlayerInfo[i].mResolvedTeam = 0;
}

// 0x6138b0
template <>
Result ReflectTypeCustom<GameOptions>::write(OmJson &json, void *pObject) const
{
    return Serializer<GameOptions>::write(json, *static_cast<GameOptions *>(pObject));
}

// 0x613940
template <>
Result ReflectTypeCustom<GameOptions>::write(Stream *pS, void *pObject) const
{
    return StreamSerializer<GameOptions>::Write(pS, static_cast<GameOptions *>(pObject));
}

// 0x6139c0
// The version, then the options through a stream that counts what it
// writes.
Result GameOptions::write(Stream *pS)
{
    RESULT_CHECK(SWrite("", 0, "CurrentGameOptionsVersion", pS, &CurrentGameOptionsVersion));
    SerializeStream serializeStream(pS, 1);
    return serialize(1006.0f, &serializeStream, true);
}

// 0x60e380
int GameOptions::getMapSizeInTiles()
{
    return getMapSizeTiles(mMapSize, getMapType());
}

// 0x60e3a0
// The kind of map the map-style list shows: a custom one when the map is
// type 59, -1 when there is none, else the category of the map's settings.
// 0.971: the executable tests the game
// mode a second time after the map type; this build merges the two tests.
int GameOptions::getMapStyle() const
{
    if (mGameMode == 3)
        return -1;
    if (getMapType() == 0x3b)
        return 2;
    if (mGameMode == 3)
        return -1;
    const MapInfo *map = getMapInfo(getMapType());
    if (map == NULL)
        return -1;
    // The settings copied whole, then asked (as the executable does).
    MapSettings settings = map->m_settings;
    return settings.m_category;
}

// 0x60e400
// The type of the map: the chosen one while the resolved one is -3.
int GameOptions::getMapType() const
{
    int type = mResolvedMapType;
    if (type == -3)
        type = mUserChosenMapType;
    return type;
}

// 0x60e420
// The computer players (humanity 4).
int GameOptions::getNumComputerPlayers()
{
    int count = 0;
    for (GameOptionsPlayer &player : mPlayerInfo) {
        if (player.mHumanity == 4)
            count++;
    }
    return count;
}

// 0x60e450
// The players that play: humans (humanity 2), 3 and computers (4); not
// the closed, open or watching slots.
// The executable has no stack cookie on the list of humanities, which /sdl
// gives a local whose address is taken: safebuffers keeps it off, as
// at 0x60d0a0, 0x60e4c0 and 0x60bdd0.
__declspec(safebuffers) int GameOptions::getNumPlayingPlayers()
{
    int count = 0;
    for (GameOptionsPlayer &player : mPlayerInfo) {
        bool playing = false;
        for (int humanity : {2, 3, 4}) {
            if (player.mHumanity == humanity) {
                playing = true;
                break;
            }
        }
        if (playing)
            count++;
    }
    return count;
}

// 0x60e4c0
// The humans (humanity 2, and 3 for one who left). No stack cookie in the
// executable (safebuffers, as at 0x60e450).
__declspec(safebuffers) int GameOptions::getNumHumanPlayers()
{
    int count = 0;
    for (GameOptionsPlayer &player : mPlayerInfo) {
        bool human = false;
        for (int humanity : {2, 3}) {
            if (player.mHumanity == humanity) {
                human = true;
                break;
            }
        }
        if (human)
            count++;
    }
    return count;
}

// 0x60e530
int GameOptions::getPlayerColor(CommPlayerIndexExcludingGaia index)
{
    int color = mPlayerInfo[index.m_value].getOverrideColor();
    if (color != -1)
        return color;
    color = mPlayerInfo[index.m_value].mScenarioPlayerIndex.m_value;
    if (getScenario() != NULL)
        return getScenario()->getPlayerColor(color);
    return color;
}

// The scenario a server (the options' +0x430) serves, a counted copy
// (inline: the copy's construction is the caller's).
static __forceinline ref_ptr<TribeScenario> scenarioOf(RefCounted *server)
{
    return reinterpret_cast<ScenarioServer *>(server)->m_scenario;
}

// 0x60e580
// Exact: the scenario through scenarioOf, whose
// returned copy has the executable's flag word (lever ii).
bool GameOptions::areTeamsAllied(unsigned int players)
{
    if (isRandomMapMode())
        return true;
    if (mGameMode == 5 || mGameMode == 3 || mGameMode == 4) {
        if (mMultiPlayerKind == 1)
            return true;
        bool allied = scenarioOf(mrefScenarioServer.pointer).pointer->m_playersChooseTeams;
        if (allied && players > 3)
            return true;
    }
    return false;
}

// 0x60e660
void GameOptions::getRandomMapFiles(FilePath *scriptFile, FilePath *scenarioFile)
{
    if (getMapType() == 0x3b) {
        *scriptFile = mCustomRandomMapFile.m_filePath;
        *scenarioFile = mCustomRandomMapScenarioFile.m_filePath;
        return;
    }
    MapInfo *map = getMapInfo(getMapType());
    if (map != NULL) {
        *scriptFile = map->getScriptFile(mrefDlcOptions.pointer->m_dataSet.pointer);
        *scenarioFile = map->getScenarioFile(mrefDlcOptions.pointer->m_dataSet.pointer);
    }
}

// 0x60e7b0
// The mode's flags are read from the mode itself (the out-of-line getter of
// a mode, 0x60cfd0), not through isRandomMapMode.
std::vector<UniqueFile *> GameOptions::getRequiredFiles()
{
    std::vector<UniqueFile *> files;
    ref_ptr<const GameMode> mode = getGameMode(mGameMode);
    if (mode.pointer->m_id == 3) {
        files.push_back(&mCustomScenarioOrCampaignFile);
        return files;
    }
    if (mode.pointer->m_randomMap == 1 && getMapType() == 59) {
        files.push_back(&mCustomRandomMapFile);
        if (mCustomRandomMapScenarioFile.m_filePath.m_fileName.Length() != 0)
            files.push_back(&mCustomRandomMapScenarioFile);
    }
    return files;
}

// 0x60e950
// Exact: through scenarioOf, as areTeamsAllied.
TribeScenario *GameOptions::getScenario()
{
    ScenarioServer *server = static_cast<ScenarioServer *>(mrefScenarioServer.pointer);
    if (server == NULL)
        return NULL;
    return scenarioOf(server).pointer;
}

// 0x4d7540
int GameOptions::getUserChosenMapType() const
{
    return mUserChosenMapType;
}

// getGameMode (0x60cfd0, below) as the executable expands it: a counted
// copy made by a call it inlines (its temporary's flag in the frame).
static __forceinline ref_ptr<const GameMode> gameModeOf(int mode)
{
    return g_gameModes[mode];
}

// 0x6133c0
void GameOptions::setGameMode(int mode)
{
    mGameMode = mode;
    ref_ptr<const GameMode> gameMode = gameModeOf(mode);
    if (gameMode.pointer->m_usesScenario != 1)
        mrefScenarioServer = NULL;
}

// 0x5036f0
//
// The content the game may use: a copy of the counted pointer the
// constructor was given. Its address lies in front of the AI's code (0x503750
// follows it): the executable's only copy is the out-of-line one the compiler
// emitted in the unit that first called the getter, not one of this file's.
ref_ptr<const DlcOptions> GameOptions::getDlcOptions() const
{
    return mrefDlcOptions;
}

// The scenario server the options hold at +0x430 is a ScenarioServer
// (game/campaign/scenarioserver.h), whose scenario is a
// TribeScenario. 0x567410 is the scenario's own maker of the players' choices, the same form
// this file makes for a game without a scenario.

// 0x60d120
// The slot of the player of a Steam id, false when none of the eight has it.
bool GameOptions::findPlayerBySteamId(unsigned long long steamId, unsigned int *index)
{
    for (unsigned int i = 0; i < 8; i++) {
        if (mPlayerInfo[i].mSteamId == steamId) {
            *index = i;
            return true;
        }
    }
    return false;
}

// 0x60d160
Result GameOptions::readNew(ref_ptr<GameOptions> *options, Stream *pS, bool validate)
{
    ref_ptr<GameOptions> newOptions(new GameOptions());
    float version = 0.0f;
    RESULT_CHECK(SRead("", 0, "&version", pS, &version));
    SerializeStream serializeStream(pS, 0);
    RESULT_CHECK(newOptions.pointer->serialize(version, &serializeStream, validate));
    *options = newOptions;
    return Result();
}

// The details' copy describe loops over (inline: describe expands it).
static __forceinline std::vector<std::pair<String, String>> detailsCopy(const std::vector<std::pair<String, String>> &details)
{
    return details;
}

// 0x60d420
// The loop runs over a copy of the details (std::vector's copy
// constructor, 0x60b1b0). Same 0.964: each line a
// named String (/sdl zeroes it before its constructor, as the executable
// does), the copy returned by a forced-inline helper (its bit 3 in the
// return's flags, then cleared). Left: the executable numbers its
// exception states one higher from the details on (one more object
// before them; not found).
String GameOptions::describe()
{
    String text("GameOptions: \n{\n");
    std::vector<std::pair<String, String>> details;
    getDetails(&details);
    for (const std::pair<String, String> &detail : detailsCopy(details)) {
        String line("  %s: %s\n", detail.first, detail.second);
        text += line;
    }
    text += "}\n";
    return text;
}

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). The
// executable expands it at each use here but one (the map's name calls
// LocalizedString::GetText's copy, 0x5970a0): an inline function the
// compiler expanded six times. This build's compiler keeps a plain inline
// one out of line in getDetails, hence __forceinline (as baseworld.cpp's).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x60d5e0
// The names and values the open and save screens list for a saved game's
// options, in this order: the difficulty, the map's size, the scenario (mode
// 3) or the random map's files (a custom map) or the map's name, the
// population's limit, the visibility, the victory's own (0x628230), ranked,
// spectators, the ages, the treaty, the mode, the speed, the number of
// players that play (neither closed nor open: humanity 0 or 1), then each of
// them under "Player %d" with its own details (0x6145b0, one level in), the
// limited civilizations' pool and the packages owned. Each pair goes
// through addDetail (engine/core/mainthread.h), which takes its texts by
// value. Same 0.98: the executable keeps the mode's copy of its counted
// pointer as a temporary with a flag of its own (4); the calls, texts and
// tests are the executable's.
void GameOptions::getDetails(std::vector<std::pair<String, String>> *details)
{
    addDetail(*details, String("Difficulty"), String(localizedText(mrefDifficulty.pointer->m_name)));
    addDetail(*details, String("Map Size"), String(localizedText(getMapSizeName(mMapSize))));
    if (mGameMode == 3) {
        addDetail(*details, String("Scenario"), String(mCustomScenarioOrCampaignFile.getFilePath().getFileName()));
    } else if (isRandomMapMode()) {
        if (mGameMode != 3 && getMapType() == 59) {
            addDetail(*details, String("Random Map"), String(mCustomRandomMapFile.getFilePath().getFileName()));
            addDetail(*details, String("Scenario"), String(mCustomRandomMapScenarioFile.getFilePath().getFileName()));
        } else {
            MapInfo *map = getMapInfo(getMapType());
            if (map != NULL)
                addDetail(*details, String("Map Type"), String(map->m_name.GetText()));
        }
    }
    addDetail(*details, String("Pop Cap"), String("%d", mPopulationLimit));
    addDetail(*details, String("Visibility"), String(localizedText(g_visibilities[mVisibility].m_name)));
    mVictory.getDetails(details);
    addDetail(*details, String("Ranked"), String(mIsRanked ? "Yes" : "No"));
    addDetail(*details, String("Allow Spectators"), String(mAllowSpectators ? "Yes" : "No"));
    addDetail(*details, String("Starting Age"), String(localizedText(g_ages[mStartingAge].m_name)));
    addDetail(*details, String("Ending Age"), String(localizedText(g_ages[mEndingAge].m_name)));
    addDetail(*details, String("Treaty Length"), String("%d", mTreatyLength));
    addDetail(*details, String("Mode"), String(localizedText(gameModeOf(mGameMode).pointer->m_name)));
    addDetail(*details, String("Speed"), String("%.2f", mGameSpeed));
    int players = 0;
    for (int i = 0; i < 8; i++) {
        if (mPlayerInfo[i].mHumanity != 1 && mPlayerInfo[i].mHumanity != 0)
            players++;
    }
    addDetail(*details, String("Number of Players"), String("%d", players));
    for (int i = 0; i < 8; i++) {
        if (mPlayerInfo[i].mHumanity != 1 && mPlayerInfo[i].mHumanity != 0) {
            addDetail(*details, String("Player %d", mPlayerInfo[i].mWorldPlayerArrayIndexIncludingGaia.raw()), String());
            mPlayerInfo[i].getDetails(details, 1);
        }
    }
    String civPool("%s", mrefLimitedCivPool.pointer != NULL ? mrefLimitedCivPool.pointer->civilizationsDescription() : String("None"));
    civPool = Indent(civPool, 1);
    addDetail(*details, String("Limited Civ Pool"), String(civPool));
    String ownership("\n%s", DlcPackage::getOwnershipDescription(4));
    addDetail(*details, String("Dlc Ownership"), String(ownership));
}

// 0x60e9f0
//
// The choices of the teams' and colours' buttons. A single player game that
// plays a scenario of its own takes the scenario's choices; any other game
// (a multiplayer one, or one without a scenario) makes a face for each of the
// eight players: its number, the colour the scenario gives the player's place
// when it has one (else the player's number), and the list of every player.
// The scenario's colours are read on this path too, for a multiplayer game
// that plays a scenario, but its type and civilization are not: the faces are
// this game's own (type 1, no civilization).
//
// The counted pointer to the scenario is copied into a temporary of the
// expression that makes the form, not into a local of its own: the
// executable's zeroing of the form (the memset /sdl emits for a class) comes
// before the copy (0x60eb11, 0x60eb25). The copy is returned by an inline
// getter (scenarioOf), whose returned temporary has its own bit in the
// exception state the compiler keeps at -0x80 (2 before the call, cleared
// after it). Exact (0.79 without the getter and the faces'
// member by member copy, gameoptions.h).
PlayerChoices GameOptions::getPlayerChoices()
{
    if (mMultiPlayerKind != 1 && mrefScenarioServer.pointer != NULL) {
        return scenarioOf(mrefScenarioServer.pointer).pointer->getPlayerChoices();
    }

    std::vector<int> colors;
    for (unsigned int i = 0; i < 8; i++)
        colors.push_back(i);
    if (mrefScenarioServer.pointer != NULL) {
        PlayerChoices scenarioChoices = scenarioOf(mrefScenarioServer.pointer).pointer->getPlayerChoices();
        for (unsigned int i = 0; i < scenarioChoices.m_faces.size(); i++) {
            int color = scenarioChoices.m_faces[i].m_color;
            if (color < 8 && color != -1)
                colors[i] = color;
        }
    }

    PlayerChoices choices;
    for (unsigned int i = 0; i < 8; i++) {
        choices.m_facesForTwoAndZero.push_back(i);
        choices.m_facesForFour.push_back(i);
        choices.m_faces.push_back(PlayerChoiceFace(i, colors[i], 1, -1));
    }
    return choices;
}

// 0x60b880
int GameOptions::victoryTypeOfScenario(int scenarioVictory) const
{
    switch (scenarioVictory) {
    case 0:
        return 9;
    case 1:
        return 1;
    case 2:
        return 8;
    case 3:
        return 7;
    case 5:
        return 12;
    default:
        return 0;
    }
}

// 0x60c040
Result StreamSerializer<std::array<GameOptionsPlayer, 8>>::Read(Stream *stream, std::array<GameOptionsPlayer, 8> *value)
{
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SRead("", 0, "& ((*pA)[ i ])", stream, &(*value)[i]));
    return Result();
}

// 0x60c1d0
// A difficulty read back by its number ("& id"), the Hardest's 0; a number
// no level has is a failure (the table is not bounds-checked). The number
// is read through 0x543bb0, ReadWithTypeConversion<int, int>, as the
// executable does (the read of a type kept as an int that other types
// share; game/campaign/campaign.cpp says more): 0.952 (0.90 through int's
// SRead).
Result ReadDifficulty(SerializeStream *pS, ref_ptr<const Difficulty> *value)
{
    int id;
    RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& id", static_cast<Stream *>(pS), &id));
    *value = g_difficulties[id];
    if (value->pointer == NULL)
        return Result("", 0, "Invalid Difficulty Id");
    return Result();
}

// 0x60c390
Result StreamSerializer<std::array<GameOptionsPlayer, 8>>::Write(Stream *stream, std::array<GameOptionsPlayer, 8> *value)
{
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SWrite("", 0, "a[ i ]", stream, &(*value)[i]));
    return Result();
}

// The options' content, a counted copy (inline: its flag word is the
// caller's, lever ii).
static __forceinline ref_ptr<const DlcOptions> dlcOptionsOf(const ref_ptr<const DlcOptions> &options)
{
    return options;
}

// 0x60c520
//
// A copy of the options is made for each map and goes unused: the
// executable builds it (0x57c210, the copy constructor) and destroys it
// around each map's test. 0.995 with the content's copy through
// dlcOptionsOf, its flag word (lever ii), the multiplayer test made once
// before the loop, as the executable does,
// and the map's number passed as a temporary (+x): the executable
// zeroes the copy's 0x438 bytes before constructing it and expands its
// destructor; the tests and the list match.
std::vector<int> GameOptions::getMapTypesOfStyle(int style)
{
    std::vector<int> types;
    std::vector<ref_ptr<MapInfo>> maps = dlcOptionsOf(mrefDlcOptions).pointer->getMaps();
    bool multiplayer = mMultiPlayerKind == 1;
    for (const ref_ptr<MapInfo> &map : maps) {
        GameOptions options(*this);
        if (map.pointer->isChoosable(style, mGameMode, multiplayer))
            types.push_back(+map.pointer->m_id);
    }
    return types;
}

// 0x60ca30
// The players' civilizations as an old stream holds them. Before 2.0: the
// eight civilizations' numbers, which are read and dropped, and whether
// each player's is random (each array with a ninth element up to 1.17),
// which sets the mode of the player's choice (random or a specific one).
// From 2.0 to before 1002: each player's choice in turn, read into one that
// starts as a random Briton. Newer streams hold the choices with the
// players' own values. Same 0.81, layout only (two attempts): the reads, their
// texts, sizes and order, the version tests, the choices' modes and the
// players' setCivilization are the executable's; its frame keeps the arrays,
// the result and the copy of the choice in other slots (it reserves 4 bytes
// less) and holds `this` and the return in locals of their own. With
// lever s, the extra elements as `char x[1]` change nothing, as /GS then
// puts the two 8-char arrays under the cookie (as now) where the executable
// has them below the results (-0x3c, -0x44) and the extra byte at -0x11;
// unsigned char arrays are placed the same. 0.821 with the
// civilizations' Find not instantiated in this file (above).
// 0.836 with the old random flags' loop a `while` (lever of
// RGE_Action_List::load).
Result GameOptions::exchangeCivAndRandomCivArrays(float version, SerializeStream *pS)
{
    if (version < 2.0f) {
        char oldCivArray[8] = {1, 1, 1, 1, 1, 1, 1, 1};
        RESULT_CHECK(SRead("", 0, "&oldCivArray", pS, &oldCivArray));
        if (version <= 1.17f) {
            char oldExtraCivElement = 0;
            RESULT_CHECK(SRead("", 0, "&oldExtraCivElement", pS, &oldExtraCivElement));
        }
        char oldHasRandomCivArray[8] = {1, 1, 1, 1, 1, 1, 1, 1};
        RESULT_CHECK(SRead("", 0, "&oldHasRandomCivArray", pS, &oldHasRandomCivArray));
        if (version <= 1.17f) {
            char oldExtraRandomCivElement = 1;
            RESULT_CHECK(SRead("", 0, "&oldExtraRandomCivElement", pS, &oldExtraRandomCivElement));
        }
        unsigned int i = 0;
        while (i < 8) {
            char oldHasRandomCiv = oldHasRandomCivArray[i];
            CivilizationChoice civChoice = mPlayerInfo[i].mCivilizationChoice;
            civChoice.setMode((oldHasRandomCiv ? CivilizationMode::get(1) : CivilizationMode::get(0)).pointer);
            mPlayerInfo[i].setCivilization(civChoice);
            i++;
        }
    } else if (version < 1002.0f) {
        for (unsigned int i = 0; i < 8; i++) {
            CivilizationChoice civChoice(CivilizationMode::get(1), ref_ptr<const Civilization>(g_civilizations.Find(1)));
            RESULT_CHECK(SRead("", 0, "&civChoice", pS, &civChoice));
            mPlayerInfo[i].setCivilization(civChoice);
        }
    }
    return Result();
}

// 0x60cfd0
// A mode by its number, as a counted pointer of its own.
ref_ptr<const GameMode> getGameMode(int mode)
{
    return g_gameModes[mode];
}

// 0x60d040
// A kind of victory by its number, as a counted pointer of its own.
static ref_ptr<VictoryType> getVictoryType(int type)
{
    return g_victoryTypes[type];
}

// 0x60eec0
void GameOptions::resetOtherPlayers()
{
    for (unsigned int i = 1; i < 8; i++) {
        GameOptionsPlayer &player = mPlayerInfo[i];
        player.setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(i));
        player.setTeam(1);
        CivilizationChoice choice(CivilizationMode::get(1), g_civilizations.Find(0xf));
        player.setCivilization(choice);
    }
}

// 0x60ee30
ref_ptr<DlcCampaignScenario> GameOptions::getScenarioRules()
{
    if (mrefScenarioServer.pointer != NULL)
        return static_cast<ScenarioServer *>(mrefScenarioServer.pointer)->getDlcCampaignScenario();
    return ref_ptr<DlcCampaignScenario>();
}

// 0x60f070
// 0.989: the mode taken through getGameMode's
// expansion (gameModeOf), whose returned temporary gives the executable's
// flag word.
bool GameOptions::isRandomMapMode() const
{
    return gameModeOf(mGameMode).pointer->m_randomMap == 1;
}

// 0x60f110
bool GameOptions::isMapFromScenario()
{
    if (mGameMode == 3)
        return false;
    int type = getMapType();
    if ((unsigned int)(type - 49) <= 9 || (unsigned int)(type - 88) <= 7 || (unsigned int)(type - 107) <= 4)
        return true;
    type = getMapType();
    if (type == 65 || (unsigned int)(type - 96) <= 10 || (unsigned int)(type - 117) <= 4)
        return true;
    if (getMapType() == 59 && mCustomRandomMapScenarioFile.m_filePath.m_fileName.Length() != 0)
        return true;
    return false;
}

// 0x60f170
void GameOptions::makeAiScriptsValid()
{
    std::vector<AiScript> scripts = getAiScripts(mrefDlcOptions.pointer->m_dataSet.pointer);
    for (GameOptionsPlayer &player : mPlayerInfo) {
        if (player.mHumanity != 4)
            continue;
        if (std::find_if(scripts.begin(), scripts.end(), [&](const AiScript &script) {
                return script.m_fileName == player.mAiScriptBaseName;
            }) == scripts.end())
            player.mAiScriptBaseName = getDefaultAiScript();
    }
}

// getVictoryType (0x60d040, above) as the executable expands it in
// makeDataValid's second choice (it calls it for the first).
static __forceinline ref_ptr<VictoryType> victoryTypeOf(int type)
{
    return g_victoryTypes[type];
}

// 0x60f2f0
//
// The mode's counted pointer at the start is a temporary of the expression
// that takes the mode (its bit in the exception state is set and cleared at
// once); the mode is used through the plain pointer after it.
//
// 0.923 with the scenario of mode 3 through scenarioOf (lever ii;
// the victory's two reads through it fall to 0.880, not kept), the victory types' test `size() > 0` (lever de),
// the victory types chosen multiplayer first (ifflip),
// the mode and the second kind of victory
// through getGameMode's and getVictoryType's expansions, gameModeOf and
// victoryTypeOf, the kind's number passed to contains as a temporary (+x),
// a switch on the mode, the executable's subtraction
// ladder (lever an; one call with the mode's number chosen first, 0.909). The tests, the calls, the stores and their order match.
// What differs is the bookkeeping of the counted pointers' temporaries: the
// executable gives each one a bit of a single state word (0x2, 0x1, 0x10,
// 0x20, 0x80, 0x100) and stores a null before each copy it makes of a data
// set, a mode or a kind of victory (as though those copies converted from
// another ref_ptr type), where this build keeps fewer bits and no nulls.
void GameOptions::makeDataValid()
{
    ref_ptr<const GameDataSet> dataSet = mrefDlcOptions.pointer->m_dataSet;
    if (mMultiPlayerKind == 0 && dataSet.pointer->hasCompatiblePackage(2))
        mAllowSpectators = true;
    if (unk_0x80) {
        switch (mGameMode) {
        case 10:
            if (!dataSet.pointer->hasGameMode(0))
                mGameMode = 0;
            break;
        case 11:
            if (!dataSet.pointer->hasGameMode(2))
                mGameMode = 0;
            break;
        }
    }

    // The scenario server stays with a mode that plays a scenario, and in
    // the mode 3 only while it serves the options' own file.
    const GameMode *mode = gameModeOf(mGameMode).pointer;
    if (mrefScenarioServer.pointer != NULL) {
        if (mode->m_usesScenario == 1) {
            if (mode->m_id == 3
                && !(static_cast<ScenarioServer *>(mrefScenarioServer.pointer)->m_file == mCustomScenarioOrCampaignFile))
                mrefScenarioServer = NULL;
        } else {
            mrefScenarioServer = NULL;
        }
    }

    int startingAge = Clamp(mStartingAge, 0, 6);
    setAges(startingAge, Clamp(mEndingAge, 0, 5));

    // A custom random map without a file, and a map the style does not
    // offer, give way to the map 13.
    if (getMapType() == 0x3b && mCustomRandomMapFile.m_filePath.m_fileName.Length() == 0)
        setMapType(13);
    int mapType = getMapType();
    if (unk_0x80 && mapType != 0x3b) {
        std::vector<int> types = getMapTypesOfStyle(getMapStyle());
        if (!contains(types, mapType))
            setMapType(13);
    }

    // The victory is the scenario's when there is one, and one the mode
    // offers.
    ref_ptr<const GameMode> gameMode = getGameMode(mGameMode);
    const std::vector<int> &victoryTypes =
        mMultiPlayerKind == 1 ? gameMode.pointer->m_multiplayerVictoryTypes : gameMode.pointer->m_victoryTypes;
    ScenarioServer *server = static_cast<ScenarioServer *>(mrefScenarioServer.pointer);
    bool hasScenario = server != NULL && server->getScenario().pointer != NULL;
    if (hasScenario) {
        mVictory = VictoryCondition(
            victoryTypeOfScenario(ref_ptr<TribeScenario>(server->m_scenario).pointer->getVictoryType()),
            ref_ptr<TribeScenario>(server->m_scenario).pointer->getVictoryScore());
    }
    ref_ptr<VictoryType> victory = getVictoryType(mVictory.m_type);
    if (victoryTypes.size() > 0 && !contains(victoryTypes, +mVictory.m_type)) {
        victory = victoryTypeOf(victoryTypes[0]);
        mVictory.m_type = victory.pointer->m_id;
    }

    // The scenario mode locks the teams of a scenario that locks them or
    // has fewer than three players; a victory that does not keep teams
    // unlocks them.
    ref_ptr<TribeScenario> scenario;
    if (mGameMode == 3 && mrefScenarioServer.pointer != NULL) {
        scenario = scenarioOf(mrefScenarioServer.pointer);
        if (scenario.pointer != NULL
            && (scenario.pointer->m_teamsLocked || scenario.pointer->getActivePlayerCount().m_value < 3))
            mTeamsLocked = true;
    }
    if (victory.pointer->m_allowsLockedTeams == 0)
        mTeamsLocked = false;

    // The amount is one the kind of victory offers, else its first.
    VictoryAmountType *amounts = victory.pointer->m_amounts.pointer;
    if (amounts != NULL) {
        std::vector<VictoryChoice>::const_iterator choice = amounts->m_choices.begin();
        for (; choice != amounts->m_choices.end(); ++choice) {
            if (choice->m_value == mVictory.m_amount)
                break;
        }
        if (choice == amounts->m_choices.end())
            mVictory.m_amount = amounts->m_choices.begin()->m_value;
    }

    for (GameOptionsPlayer &player : mPlayerInfo)
        player.makeValid(mAllowSpectators);

    // Two map types stand for two others.
    int type = getMapType();
    if (type == 0x3d)
        setMapType(0x4d);
    else if (type == 0x40)
        setMapType(0x50);
}

// 0x60f850
String GameOptions::getSaveGameName()
{
    if (!ContainsInvalidCharacters(mGameTitle))
        return mGameTitle + "-" + mGuid.toString();
    return "Default-" + mGuid.toString();
}

// 0x60f920
//
// 0.737 with index loops over the players (lever v; the
// players re-read at each use instead of a reference, lever m, 0.724): the
// same loops, tests, calls and stores in the same order (checked against the
// instructions); this build keeps other values in registers and lays the
// frame out differently (the executable reloads the options and the player
// from the frame in each loop), and the counted pointer of the scenario at
// the start has a bit of its own in the exception state.
// That pointer through scenarioOf (lever ii) gives 0.735, not kept.
// The first divergence: that bit is a destruction flag word
// cleared on entry (before the tests) and set to 1 before the count's call,
// as for a temporary made under a condition. Tried: the count's call inside
// the `if`'s condition (`&& (count = ...) != 0`: the flag word appears,
// 0.739) and the store as a conditional expression (0.734); neither kept.
// The rest is the frame (the options and the player reloaded from it).
void GameOptions::makePlayerSlotsValid()
{
    if (mrefScenarioServer.pointer != NULL && mMultiPlayerKind == 0) {
        mNumPlayersExcludingGaia =
            ref_ptr<TribeScenario>(static_cast<ScenarioServer *>(mrefScenarioServer.pointer)->m_scenario)
                .pointer->getActivePlayerCount()
                .m_value;
    }
    PlayerChoices choices = getPlayerChoices();

    if (mMultiPlayerKind == 0) {
        // The first player is a person: a human, a computer or a spectator.
        bool person = false;
        for (int humanity : {2, 4, 6}) {
            if (mPlayerInfo[0].mHumanity == humanity) {
                person = true;
                break;
            }
        }
        if (!person)
            mPlayerInfo[0].setHumanPlayer(0, String("SinglePlayer"));
        // A civilization the content does not offer is chosen at random.
        for (unsigned int k = 0; k < 8; k++) {
        GameOptionsPlayer &player = mPlayerInfo[k];
            CivilizationChoice choice = player.mCivilizationChoice;
            if (!mrefDlcOptions.pointer->m_dataSet.pointer->hasCivilization(choice.getCivilization(), 3)) {
                choice.setFromOldId(32);
                player.setCivilization(choice);
            }
        }
        for (unsigned int i = 1; i < (unsigned int)mNumPlayersExcludingGaia; i++) {
            if (mPlayerInfo[i].mHumanity != 4)
                mPlayerInfo[i].setComputer(getDefaultAiScript());
        }
        for (unsigned int i = mNumPlayersExcludingGaia; i < 8; i++)
            mPlayerInfo[i].setClosed();
    }

    // How many players each place has (the second count only the humans').
    std::vector<int> taken(choices.m_faces.size(), 0);
    std::vector<int> takenByHumans(choices.m_faces.size(), 0);

    // The humans keep a place of their kind they are in; the others take
    // the least taken one.
    std::vector<int> waiting;
    for (unsigned int i = 0; i < 8; i++) {
        GameOptionsPlayer &player = mPlayerInfo[i];
        bool human = false;
        for (int humanity : {2, 0}) {
            if (player.mHumanity == humanity) {
                human = true;
                break;
            }
        }
        if (!human)
            continue;
        unsigned int place = player.mScenarioPlayerIndex.m_value;
        unsigned int j = 0;
        for (; j < choices.m_facesForTwoAndZero.size(); j++) {
            int face = choices.m_facesForTwoAndZero[j];
            if (face == (int)place) {
                if (unk_0x78)
                    player.setScenarioPlace(choices.m_faces[face]);
                else
                    player.setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(choices.m_faces[face].m_number));
                taken[face]++;
                takenByHumans[face]++;
                break;
            }
        }
        if (j == choices.m_facesForTwoAndZero.size())
            waiting.push_back(i);
    }
    for (unsigned int i = 0; i < waiting.size(); i++) {
        int best = 8;
        unsigned int least = 8;
        for (unsigned int j = 0; j < choices.m_facesForTwoAndZero.size(); j++) {
            int face = choices.m_facesForTwoAndZero[j];
            if ((unsigned int)taken[face] < least) {
                least = taken[face];
                best = face;
            }
        }
        mPlayerInfo[waiting[i]].setScenarioPlace(choices.m_faces[best]);
        taken[best]++;
        takenByHumans[best]++;
    }

    // The computers keep a place no one has taken; the others take the
    // first free one, or close.
    std::vector<int> computersWaiting;
    for (unsigned int i = 0; i < 8; i++) {
        GameOptionsPlayer &player = mPlayerInfo[i];
        if (player.mHumanity != 4)
            continue;
        unsigned int j = 0;
        for (; j < choices.m_facesForFour.size(); j++) {
            int face = choices.m_facesForFour[j];
            if (player.mScenarioPlayerIndex.m_value == (unsigned int)face && takenByHumans[face] == 0
                && taken[face] == 0) {
                if (unk_0x78)
                    player.setScenarioPlace(choices.m_faces[face]);
                else
                    player.setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(choices.m_faces[face].m_number));
                taken[face]++;
                break;
            }
        }
        if (j == choices.m_facesForFour.size())
            computersWaiting.push_back(i);
    }
    for (unsigned int i = 0; i < computersWaiting.size(); i++) {
        GameOptionsPlayer &player = mPlayerInfo[computersWaiting[i]];
        unsigned int least = 8;
        int best = 0xff;
        for (unsigned int j = 0; j < choices.m_facesForFour.size(); j++) {
            int face = choices.m_facesForFour[j];
            if (taken[face] == 0 && (unsigned int)taken[face] < least) {
                best = face;
                least = taken[face];
            }
        }
        if (best == 0xff) {
            player.setClosed();
        } else {
            taken[best]++;
            if (unk_0x78)
                player.setScenarioPlace(choices.m_faces[best]);
            else
                player.setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(choices.m_faces[best].m_number));
        }
    }

    // The humans and computers are numbered in the world by their places,
    // from 1 (Gaia is 0); the players of one place share its number.
    WorldPlayerIndexIncludingGaia worlds[8] = {g_nullWorldPlayerIndex, g_nullWorldPlayerIndex, g_nullWorldPlayerIndex, g_nullWorldPlayerIndex,
                                               g_nullWorldPlayerIndex, g_nullWorldPlayerIndex, g_nullWorldPlayerIndex, g_nullWorldPlayerIndex};
    unsigned int next = 1;
    for (unsigned int k = 0; k < 8; k++) {
        GameOptionsPlayer &player = mPlayerInfo[k];
        bool playing = false;
        for (int humanity : {2, 4}) {
            if (player.mHumanity == humanity) {
                playing = true;
                break;
            }
        }
        if (!playing) {
            player.mWorldPlayerArrayIndexIncludingGaia = g_nullWorldPlayerIndex;
            continue;
        }
        WorldPlayerIndexIncludingGaia world = worlds[player.mScenarioPlayerIndex.m_value];
        if (g_nullWorldPlayerIndex.m_value == world.m_value) {
            worlds[player.mScenarioPlayerIndex.m_value] = WorldPlayerIndexIncludingGaia(next);
            world = WorldPlayerIndexIncludingGaia(next);
            next++;
        }
        player.mWorldPlayerArrayIndexIncludingGaia = world;
    }

    // The players: the people, the humanity 3 and the empty slots (0).
    int count = 0;
    for (unsigned int k = 0; k < 8; k++) {
        GameOptionsPlayer &player = mPlayerInfo[k];
        bool counted = false;
        for (int humanity : {2, 4, 6}) {
            if (player.mHumanity == humanity) {
                counted = true;
                break;
            }
        }
        if (!counted) {
            for (int humanity : {2, 3}) {
                if (player.mHumanity == humanity) {
                    counted = true;
                    break;
                }
            }
        }
        if (counted || player.mHumanity == 0)
            count++;
    }
    mNumPlayersExcludingGaia = count;
}

// 0x610210
void GameOptions::makePlayersValid()
{
    makePlayerSlotsValid();
    makeAiScriptsValid();
}

// 0x610220
void GameOptions::makePlayersValidForRead()
{
    makePlayerSlotsValid();
}

// 0x610230
void GameOptions::makeValid()
{
    makeDataValid();
    makePlayersValid();
}

// 0x610240
void GameOptions::makeValidForRead()
{
    makeDataValid();
    makePlayersValidForRead();
}

// 0x610250
// The copy is the player's own assignment, expanded.
void GameOptions::movePlayer(CommPlayerIndexExcludingGaia to, CommPlayerIndexExcludingGaia from)
{
    mPlayerInfo[to.m_value] = mPlayerInfo[from.m_value];
    resetPlayer(ScenarioPlayerIndexNoGaia(from.m_value));
}

// 0x610d80
void GameOptions::clearAiPlayerNames()
{
    for (int i = 0; i < 8; i++)
        mPlayerInfo[i].mAiPlayerName = static_cast<const String &>(String());
}

// 0x610e10
// Exact with the count a one-element array (lever ag) and
// getLocalPlayerIndex's argument the typed index by
// value the executable builds on the stack).
void GameOptions::copyFollowedCivilizations()
{
    unsigned int count[1] = {static_cast<unsigned int>(mNumPlayersExcludingGaia)};
    for (unsigned int i = 0; i < count[0]; i++) {
        ScenarioPlayerIndexNoGaia followed = getLocalPlayerIndex(ScenarioPlayerIndexNoGaia(i));
        if (i != followed.m_value)
            mPlayerInfo[i].setCivilization(mPlayerInfo[followed.m_value].mCivilizationChoice);
    }
}

// 0x610ed0
// Slot 2, inline in the header (Settings's save), kept out of line for the
// virtual table; PlayerProfile's shares it.
KEPT_OUT_OF_LINE(GameOptions::save);

// 0x610f30
// Every version of the options, read or written by the stream's direction.
// The stream began with the data set (2.0 to 1000), then with the content
// the game may use; one of before 1002 holds the eight players' values one
// array after the other, which are only read; one of before 1001 names the
// custom map and scenario by their file names. The values an old stream held
// and the options no longer have go through locals and are dropped. A new
// limited pool is made from the pool's day even when the options are written.
// 0.711 with the pool's index a one-element
// array, lever ag): the calls and their order follow the executable's; its frame keeps
// two result slots in turn (the checks bind their results to references,
// RESULT_CHECK_BOUND; bound in the whole file
// the other functions drop) and other places for the locals, and numbers its
// exception states otherwise. The executable also calls ref_ptr's
// destructor out of line (0x430cb0), so its first failure return skips it
// and joins the common tail, where this build expands the release at each
// return (the compiler's inlining). The executable
// zeroes each check's result slot (movups/movq at [ebp-0x4c]) before the
// call fills it, which is /sdl on a named local (lever eo): a check macro
// binding `Result checked = (expression);` gives those stores but then
// keeps 15 of the Exchange/SRead instances out of line and moves every
// slot (0.658, with `return checked` or PassOnReference alike);
// not kept. Options read are made valid without their
// computer players' scripts (makeValidForRead, 0x610240).
// A stream before 1002 sets the players' colours
// in the reading loop and their scenario indices in a loop of their own
// after it, as the executable does (so a failed read leaves no player's
// index set). The executable calls
// setTeam's copy (0x613630) there and UniqueFile's move assignment
// (0x60b7e0) and destructor (0x55bd90) for the old files out of line, where
// this build expands them; setTeam through a constant pointer to the
// member is expanded all the same (the inlining budget).
// 0.718 with the old extra player's game and data versions
// (constant-initialised, read and dropped) declared at the function's top.
// The first divergence is the prologue's zeroing of the
// locals (the executable clears two words and copies a third where this
// build clears five and the old game version's byte), then each check's
// result slot zeroed before the call (lever eo above): both known, not
// tried again.
Result GameOptions::serialize(float version, SerializeStream *pS, bool validate)
{
    unsigned char oldExtraPlayerGameVersion = 0;
    int oldExtraPlayerDataVersion = 0;
    int customRandomMapFileCrc = 0;
    ref_ptr<const GameDataSet> refGameDataSet;
    if (version >= 1000.0f) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mrefDlcOptions", pS, &mrefDlcOptions));
    } else if (version >= 2.0f) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&refGameDataSet", pS, &refGameDataSet));
        if (mParentSettings != NULL && refGameDataSet.pointer != mrefDlcOptions.pointer->m_dataSet.pointer) {
            // TODO(decomp): the failure is made and dropped; the executable
            // does not return it.
            Result("", 0, "Attempt to serialize the wrong data set for a specic PERSON'S explicit dataset options");
        }
        mrefDlcOptions = new DlcOptions(refGameDataSet, const_cast<GameDataSet *>(refGameDataSet.pointer)->GetPackages(3));
    }
    RESULT_CHECK_BOUND(Exchange("", 0, "&mrefDifficulty", pS, &mrefDifficulty));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mMapSize", pS, &mMapSize));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mUserChosenMapType", pS, &mUserChosenMapType));
    if (version >= 1006.0f)
        RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mResolvedMapType", pS, &mResolvedMapType));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mVisibility", pS, &mVisibility));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mVictory.getType()", pS, &mVictory.getType()));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mResourceLevel", pS, &mResourceLevel));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mStartingAge", pS, &mStartingAge));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mEndingAge", pS, &mEndingAge));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mGameMode", pS, &mGameMode));
    const int expectedMarkerValue = 155555;
    RESULT_CHECK_BOUND(ExchangeMarker("", 0, "expectedMarkerValue", pS, expectedMarkerValue));
    const int markerValue = expectedMarkerValue;
    String customRandomMapFileName;
    String customScenarioFileName;
    if (version < 1001.0f) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&customRandomMapFileName", pS, &customRandomMapFileName));
        RESULT_CHECK_BOUND(Exchange("", 0, "&customScenarioFileName", pS, &customScenarioFileName));
    }
    RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mGameSpeed", pS, &mGameSpeed));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mTreatyLength", pS, &mTreatyLength));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mPopulationLimit", pS, &mPopulationLimit));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mNumPlayersExcludingGaia", pS, &mNumPlayersExcludingGaia));
    int unusedPlayerColor = 0;
    RESULT_CHECK_BOUND(Exchange("", 0, "&unusedPlayerColor", pS, &unusedPlayerColor));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mVictory.getAmount()", pS, &mVictory.getAmount()));
    RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mTradingEnabled", pS, &mTradingEnabled));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mTeamBonusesDisabled", pS, &mTeamBonusesDisabled));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mRandomizePositions", pS, &mRandomizePositions));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mFullTechTreeEnabled", pS, &mFullTechTreeEnabled));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mNumberOfStartingUnits", pS, &mNumberOfStartingUnits));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mTeamsLocked", pS, &mTeamsLocked));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mSpeedLocked", pS, &mSpeedLocked));
    bool isMultiPlayer = mMultiPlayerKind == 1;
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&isMultiPlayer", pS, &isMultiPlayer));
    mMultiPlayerKind = isMultiPlayer;
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mCheatsEnabled", pS, &mCheatsEnabled));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mRecordGameEnabled", pS, &mRecordGameEnabled));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mAnimalsEnabled", pS, &mAnimalsEnabled));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mPredatorsEnabled", pS, &mPredatorsEnabled));
    RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
    if (version <= 1.16f) {
        unsigned int scenarioPlayers[8];
        for (unsigned int i = 0; i < 8; i++) {
            unsigned int scenarioPlayer;
            RESULT_CHECK_BOUND(SRead("", 0, "&scenarioPlayer", pS, &scenarioPlayer));
            scenarioPlayers[i] = scenarioPlayer;
        }
        int oldExtraScenarioPlayer = 0;
        RESULT_CHECK_BOUND(Exchange("", 0, "&oldExtraScenarioPlayer", pS, &oldExtraScenarioPlayer));
        RESULT_CHECK_BOUND(exchangeCivAndRandomCivArrays(version, pS));
        for (unsigned int i = 0; i < 8; i++) {
            char oneBasedColor;
            RESULT_CHECK_BOUND(SRead("", 0, "&oneBasedColor", pS, &oneBasedColor));
            mPlayerInfo[i].setOverrideColor(oneBasedColor - 1);
        }
        char oldGaiaColor;
        RESULT_CHECK_BOUND(SRead("", 0, "&oldGaiaColor", pS, &oldGaiaColor));
        for (unsigned int i = 0; i < 8; i++)
            mPlayerInfo[i].setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia(scenarioPlayers[i]));
        int tempTeamArray[9];
        RESULT_CHECK_BOUND(SRead("", 0, "&tempTeamArray", pS, &tempTeamArray));
        for (unsigned int i = 0; i < 8; i++)
            mPlayerInfo[i].setTeam(tempTeamArray[i]);
        for (unsigned int i = 0; i < 8; i++) {
            char computerNameIndex;
            RESULT_CHECK_BOUND(SRead("", 0, "&computerNameIndex", pS, &computerNameIndex));
            mPlayerInfo[i].mAiCivNameIndex = computerNameIndex;
        }
        unsigned char oldExtraComputerNameIndex = 0;
        RESULT_CHECK_BOUND(Exchange("", 0, "&oldExtraComputerNameIndex", pS, &oldExtraComputerNameIndex));
        RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
        for (unsigned int i = 0; i < 8; i++) {
            char multiplayerGameVersion;
            RESULT_CHECK_BOUND(SRead("", 0, "&multiplayerGameVersion", pS, &multiplayerGameVersion));
            mPlayerInfo[i].mMultiPlayerGameVersion = multiplayerGameVersion;
        }
        RESULT_CHECK_BOUND(Exchange("", 0, "&oldExtraPlayerGameVersion", pS, &oldExtraPlayerGameVersion));
        if (version >= 1.16f) {
            for (unsigned int i = 0; i < 8; i++) {
                int datFileCrc;
                RESULT_CHECK_BOUND(SRead("", 0, "&datFileCrc", pS, &datFileCrc));
                mPlayerInfo[i].mDatFileCrc = datFileCrc;
            }
            RESULT_CHECK_BOUND(Exchange("", 0, "&oldExtraPlayerDataVersion", pS, &oldExtraPlayerDataVersion));
        }
    } else if (version < 1002.0f) {
        ScenarioPlayerIndexNoGaia playerScenarioPlayerIndices[8];
        RESULT_CHECK_BOUND(SRead("", 0, "&playerScenarioPlayerIndices", pS, &playerScenarioPlayerIndices));
        RESULT_CHECK_BOUND(exchangeCivAndRandomCivArrays(version, pS));
        for (unsigned int i = 0; i < 8; i++) {
            char oneBaseColorTableIndex;
            RESULT_CHECK_BOUND(SRead("", 0, "& oneBaseColorTableIndex", pS, &oneBaseColorTableIndex));
            mPlayerInfo[i].setOverrideColor(oneBaseColorTableIndex - 1);
        }
        for (unsigned int i = 0; i < 8; i++)
            mPlayerInfo[i].setScenarioPlayerIndex(playerScenarioPlayerIndices[i]);
        for (unsigned int i = 0; i < 8; i++) {
            unsigned char team;
            RESULT_CHECK_BOUND(SRead("", 0, "&team", pS, &team));
            // The executable calls setTeam's copy kept out of line (0x613630).
            mPlayerInfo[i].setTeam(team);
        }
        for (unsigned int i = 0; i < 8; i++) {
            char computerNameIndex;
            RESULT_CHECK_BOUND(SRead("", 0, "&computerNameIndex", pS, &computerNameIndex));
            mPlayerInfo[i].mAiCivNameIndex = computerNameIndex;
        }
        RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
        for (unsigned int i = 0; i < 8; i++) {
            char multiplayerGameVersion;
            RESULT_CHECK_BOUND(SRead("", 0, "&multiplayerGameVersion", pS, &multiplayerGameVersion));
            mPlayerInfo[i].mMultiPlayerGameVersion = multiplayerGameVersion;
        }
        for (unsigned int i = 0; i < 8; i++) {
            int datFileCrc;
            RESULT_CHECK_BOUND(SRead("", 0, "&datFileCrc", pS, &datFileCrc));
            mPlayerInfo[i].mDatFileCrc = datFileCrc;
        }
        if (version >= 2.04f) {
            for (unsigned int i = 0; i < 8; i++) {
                String computerAiFileName;
                RESULT_CHECK_BOUND(SRead("", 0, "&computerAiFileName", pS, &computerAiFileName));
                mPlayerInfo[i].mAiScriptBaseName = computerAiFileName;
            }
        }
    } else {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mPlayerInfo", pS, &mPlayerInfo));
    }
    int dummyNumberOfMapTiles = 0;
    RESULT_CHECK_BOUND(Exchange("", 0, "&dummyNumberOfMapTiles", pS, &dummyNumberOfMapTiles));
    RESULT_CHECK_BOUND(Exchange("", 0, "&mVersion", pS, &mVersion));
    unsigned char dummyIsRestoreGame = 0;
    RESULT_CHECK_BOUND(Exchange("", 0, "&dummyIsRestoreGame", pS, &dummyIsRestoreGame));
    int customScenarioFileCrc = 0;
    if (version < 1001.0f)
        RESULT_CHECK_BOUND(Exchange("", 0, "&customScenarioFileCrc", pS, &customScenarioFileCrc));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mFogOfWarEnabled", pS, &mFogOfWarEnabled));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mCheatNotificationsEnabled", pS,
                                                           &mCheatNotificationsEnabled));
    RESULT_CHECK_BOUND(ExchangeWithTypeConversion<unsigned char>("", 0, "&mColoredChatEnabled", pS, &mColoredChatEnabled));
    RESULT_CHECK_BOUND(ExchangeMarker("", 0, "markerValue", pS, markerValue));
    if (version >= 1.22) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mIsRanked", pS, &mIsRanked));
        RESULT_CHECK_BOUND(Exchange("", 0, "&mAllowSpectators", pS, &mAllowSpectators));
        RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&mLobbyVisibilityId", pS, &mLobbyVisibilityId));
    }
    if (version >= 2.01f && version < 1001.0f)
        RESULT_CHECK_BOUND(ExchangeWithTypeConversion<int>("", 0, "&customRandomMapFileCrc", pS, &customRandomMapFileCrc));
    if (version < 1001.0f) {
        // The files of an old stream, made from the names and the CRCs read
        // above: the random map in storage point 26, the scenario in 23.
        mCustomRandomMapFile = UniqueFile(FilePath((StoragePoint)26, customRandomMapFileName), customRandomMapFileCrc);
        mCustomScenarioOrCampaignFile =
            UniqueFile(FilePath((StoragePoint)23, customScenarioFileName), customScenarioFileCrc);
        mCustomRandomMapScenarioFile = UniqueFile();
    } else {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mCustomScenarioOrCampaignFile", pS, &mCustomScenarioOrCampaignFile));
        RESULT_CHECK_BOUND(Exchange("", 0, "&mCustomRandomMapFile", pS, &mCustomRandomMapFile));
        RESULT_CHECK_BOUND(Exchange("", 0, "&mCustomRandomMapScenarioFile", pS, &mCustomRandomMapScenarioFile));
    }
    if (version >= 1003.0f) {
        int poolIndex[1] = {mrefLimitedCivPool.pointer->m_cycleDay};
        RESULT_CHECK_BOUND(Exchange("", 0, "&poolIndex", pS, poolIndex));
        mrefLimitedCivPool = new LimitedCivPool(poolIndex[0]);
    }
    if (version >= 1004.0f) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mGuid", pS, &mGuid));
        RESULT_CHECK_BOUND(Exchange("", 0, "&mGameTitle", pS, &mGameTitle));
    }
    if (version >= 1005.0f) {
        RESULT_CHECK_BOUND(Exchange("", 0, "&mModdedDatasetTitle", pS, &mModdedDatasetTitle));
        RESULT_CHECK_BOUND(Exchange("", 0, "&mModdedDatasetWorkshopId", pS, &mModdedDatasetWorkshopId));
    }
    // Options read are made valid with +0x80 off for the time.
    if (validate && pS->m_mode == 0) {
        bool saved = unk_0x80;
        unk_0x80 = false;
        makeValidForRead();
        unk_0x80 = saved;
    }
    return Result("", 0);
}

// 0x613360
void GameOptions::setAges(int startingAge, int endingAge)
{
    mStartingAge = startingAge;
    int last = endingAge == 0 ? 5 : endingAge;
    if (last < startingAge) {
        if (endingAge == 0) {
            if (startingAge == 6)
                startingAge = 0;
        } else if (startingAge == 6) {
            startingAge = 5;
        }
        mEndingAge = startingAge;
    } else {
        mEndingAge = endingAge;
    }
}

// 0x613480
void GameOptions::setMapType(int type)
{
    if (mResolvedMapType == -3)
        mUserChosenMapType = type;
    else
        mResolvedMapType = type;
}

// 0x6134b0
// Exact: this build would give the function a stack cookie
// for the four values' array, which the executable does not have
// (safebuffers keeps it off, as at 0x60e450); the tests, the calls and the stores match. The second test of 4 is
// the executable's, redundant as it is. The count is a typed index passed by
// value, in memory (0.867 as an unsigned int).
__declspec(safebuffers) void GameOptions::setPlayerCount(ScenarioPlayerIndexNoGaia count)
{
    mNumPlayersExcludingGaia = count.m_value;
    for (unsigned int i = 0; i < count.m_value; i++) {
        GameOptionsPlayer &player = mPlayerInfo[i];
        bool kept = false;
        for (int humanity : {2, 0, 4, 6}) {
            if (player.mHumanity == humanity) {
                kept = true;
                break;
            }
        }
        if (!kept && player.mHumanity != 4)
            player.setComputer(getDefaultAiScript());
    }
    for (unsigned int i = count.m_value; i < 8; i++)
        mPlayerInfo[i].setClosed();
}

// 0x6135c0
// 0.721: the executable builds the assignment in an exception frame with a
// counted temporary it never fills (the server is probably converted from
// its own class's counted pointer, which this ref_ptr cannot express); the
// counts and the store match.
// The frame holds an empty counted pointer (the word at -0x10
// cleared, the state set back to -1 at once) and the server's pointer is
// read again after the release. An unused ref_ptr local gives 0.962 and the
// assignment written out field by field beside it 0.975; neither is a source
// form the original would have, so not kept. A temporary statement or a
// block-scoped local gives nothing. Layout only (rule 2).
void GameOptions::setScenarioServer(const ref_ptr<RefCounted> &server)
{
    mrefScenarioServer = server;
}
