// gameoptions.h: the options of a game (map, players, rules...). Partly
// reconstructed: the layout, the constructor, the reset to the defaults, the
// reflection's registration, the choices of the teams and colours (0x60e9f0,
// with the form's type) and the content the game may use (0x5036f0), and
// what the game's options (game/game.cpp) and the player's profiles
// (game/settings/playerprofile.h) use.
//
// Original path: not known; game/settings/gameoptions.h is provisional (the
// Definitive Edition has Game/Settings/GameOptions.cpp). The class name is
// from RTTI (GameOptions, derived from Settings and RefCounted). GameOptions
// reads, writes and describes itself: the reflection knows it as a
// ReflectTypeCustom<GameOptions>, whose functions lie in gameoptions.cpp.
// The member names m... are the texts of the checks of its reading
// (0x610f30: "&mMapSize", "&mVictory.getType()", ...); mVisibility and
// mPopulationLimit are mVisibility and mPopulationLimit there, kept under these
// names while game/game.cpp uses them. Every other name is ours.

#pragma once

#include <stddef.h>

#include <array>
#include <utility>
#include <vector>

#include <windows.h>

#include "engine/core/guid.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/dlc/gameversionmanager.h"
#include "game/dlc/limitedcivpool.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptionsplayer.h"

// Not reconstructed yet.

class DlcCampaignScenario;

class DlcPackageUnit;
class DlcPackageTerrain;
class MapInfo;
class TribeScenario;

// The comm players' index (game/comm/commhandler/commplayer.h declares it
// too): the colour of a player is asked by it.
class CommPlayerIndexExcludingGaiaPhantomType;
typedef TypedIndex<CommPlayerIndexExcludingGaiaPhantomType, unsigned int, 8, 0xffffffff>
    CommPlayerIndexExcludingGaia;

// What a game may use of the content: a data set and the packages of it the
// player has (DlcOptions, by RTTI; game/dlc/, its deleting destructor is
// 0x5d0f40). 0x18 bytes. The constructor is inline: the callers here expand
// it.
class SerializeStream;
class Stream;

// The version content options are written in (0x9c96e0, 1000).
extern const int DlcOptionsCurrentVersion;

// The version the options are written in (0x9cc940).
extern const float CurrentGameOptionsVersion;

// 0x60cfd0 (game/settings/gameoptions.cpp): a game mode by its number, as a
// counted pointer of its own (the game setup screen's status calls it too).
class GameMode;
ref_ptr<const GameMode> getGameMode(int mode);

class DlcOptions : public RefCounted {
public:
    DlcOptions(const ref_ptr<const GameDataSet> &dataSet, const std::vector<ref_ptr<DlcPackage>> &packages)
        : m_dataSet(dataSet), m_packages(packages)
    {
    }

    // 0x5d1450 (game/dlc/dlcoptions.cpp): the names of its packages, for a
    // message (DlcPackage::describePackages).
    String getPackageNames() const;
    // 0x5d12a0 (game/dlc/dlcoptions.cpp): the options of a list of packages,
    // of their one data set: a failure for no packages, or for packages of
    // more than one data set.
    static Result createFromPackages(const std::vector<ref_ptr<DlcPackage>> &packages, ref_ptr<DlcOptions> *options);
    // 0x5d1870 (game/dlc/dlcoptions.cpp): the units its packages bring, in
    // the packages' order, then sorted by their unit's id.
    std::vector<ref_ptr<DlcPackageUnit>> getUnits() const;
    // 0x5d1740: the terrains its packages bring (the scenario editor's list
    // of terrains). Not reconstructed yet.
    std::vector<ref_ptr<DlcPackageTerrain>> getTerrains() const;

    // 0x5d1600 (game/dlc/dlcoptions.cpp): the maps of its packages, in the
    // packages' order.
    std::vector<ref_ptr<MapInfo>> getMaps() const;
    // 0x5d14b0 (game/dlc/dlcoptions.cpp): the maps of its packages that are
    // installed on this computer (subscription state 3).
    std::vector<ref_ptr<MapInfo>> getInstalledMaps() const;
    // 0x5d19a0: whether one of its packages offers a game mode.
    bool hasGameMode(int mode) const;
    // 0x5d19e0 (game/dlc/dlcoptions.cpp): a data set below a subscription
    // state replaced by the current one, and only its packages kept.
    void makeValid(int state);
    // 0x5d1e50 (game/dlc/dlcoptions.cpp): written to a stream: its version
    // (DlcOptionsCurrentVersion), the data set by its number, the packages.
    Result Write(Stream *stream);
    // 0x5d1b00: read from a stream. Versions 0 and 1 name the data set by
    // their number; 1000 has it written by its number. Then the packages,
    // of which the data set's are kept.
    Result Read(Stream *stream);

    ref_ptr<const GameDataSet> m_dataSet;           // +0x8
    std::vector<ref_ptr<DlcPackage>> m_packages;    // +0xc
};

// The choices the teams' and colours' buttons of the game setup screen show
// and take (0x60e9f0). The Definitive Edition's TribeScenario returns the
// same four lists ("the lists of the active players by type"): every active
// player's face, the players of the type 0, the players of the other types,
// and every player's number again.

// One face of a team's or a colour's button: a player, the colour of the
// players' palette it is drawn in, and the scenario's type and civilization
// of the player (-1 and -1 for a game without a scenario of its own). 0x10
// bytes. Its copy is member by member (inline): the executable's vectors of
// faces store each member of a copy from its known value, where the
// compiler's own copy of the four ints is one SSE load and store (copied
// member by member: GameOptions 0x60e9f0 exact, TribeScenario 0x567410 0.99).
struct PlayerChoiceFace {
    PlayerChoiceFace() {}
    PlayerChoiceFace(unsigned int number, int color, int type, int civilization)
        : m_number(number), m_color(color), m_type(type), m_civilization(civilization)
    {
    }
    PlayerChoiceFace(const PlayerChoiceFace &other)
        : m_number(other.m_number), m_color(other.m_color), m_type(other.m_type),
          m_civilization(other.m_civilization)
    {
    }

    unsigned int m_number;      // +0x0, the player's number, 0 for the first
    int m_color;                // +0x4, a color table index of the players, -1 for none
    int m_type;                 // +0x8, the scenario's player type (1 without a scenario)
    int m_civilization;         // +0xc, the scenario's civilization of the player, -1 for none
};

// 0x30 bytes. A class, not a struct: /sdl then zeroes it before its members
// are constructed, which the executable's two memset(0x30) of the local form
// show.
class PlayerChoices {
public:
    std::vector<PlayerChoiceFace> m_faces;  // +0x0, every player's
    std::vector<int> m_facesOfType0;        // +0xc, the players of the scenario's type 0
    // +0x18 and +0x24: named after the players' mHumanity that the game setup
    // screen's refresh uses them for (2 and 0, and 4). Before the type moved
    // here they were that file's names.
    std::vector<int> m_facesForTwoAndZero;  // +0x18, the players of the other types
    std::vector<int> m_facesForFour;        // +0x24, every player's again
};

// The visibilities and the ages by their numbers, each with its name: tables
// the static initialisers 385 (0x421380, four visibilities, copied by
// 0x622b80) and 348 (0x41d9a0, seven ages, copied by 0x604a10) make
// (defined in game/settings/gameoptions.cpp). The names of the types are
// ours. 0x18 and 0x1c bytes. Each is made by an inline constructor that
// copies the name: the tables' initialisers keep `this` for the exception
// state, which an aggregate's do not.
struct VisibilityEntry {
    VisibilityEntry(int id, const LocalizedString &name) : m_id(id), m_name(name) {}

    int m_id;                   // +0x0
    LocalizedString m_name;     // +0x4
};
struct AgeEntry {
    AgeEntry(int id, const LocalizedString &name, bool last) : m_id(id), m_name(name), unk_0x18(last) {}

    int m_id;                   // +0x0
    LocalizedString m_name;     // +0x4
    bool unk_0x18;              // +0x18, true for the last age only (post-Imperial)
};
extern std::array<VisibilityEntry, 4> g_visibilities;   // 0xaf2be0
extern std::array<AgeEntry, 7> g_ages;                  // 0xaf2748

// Defined in game/settings/gameoptions.cpp.

// The victory condition, "mVictory" in the texts: its kind and an amount,
// "&mVictory.getType()" and "&mVictory.getAmount()" (class name not known,
// the name is ours; 8 bytes). Inline.
class VictoryCondition {
public:
    VictoryCondition() : m_type(0), m_amount(0) {}
    VictoryCondition(int type, int amount) : m_type(type), m_amount(amount) {}

    int &getType() { return m_type; }
    int &getAmount() { return m_amount; }
    // 0x628230 (game/settings/victorytype.cpp): its details for the open
    // and save screens' lists (the kind's name, and the amount of a kind
    // that takes one).
    void getDetails(std::vector<std::pair<String, String>> *details);

    int m_type;             // +0x0
    int m_amount;           // +0x4
};

// 0x438 bytes. The deleting destructor is 0x57d430.
class GameOptions : public Settings {
public:
    // 0x60b2c0: the options of a kind of game (0 for single player, 1 for
    // multiplayer: a player profile makes one of each for each data set),
    // with the content it may use and the settings it belongs to; then
    // reset.
    GameOptions(int kind, const ref_ptr<const DlcOptions> &dlcOptions, Settings *parent);
    // 0x60b4b0: options of the kind 2, with no content and no parent, then
    // reset: what the reflection makes to read a stream's options into.
    GameOptions();
    // Slot 2: Settings's (0x610ed0 is the copy in the virtual table, which
    // PlayerProfile's shares).
    Result save() override { return Settings::save(); }
    // Slot 3, 0x610230: makeDataValid, then the players' (0x610210).
    void makeValid() override;

    // 0x610980: the defaults of everything: the game's options, the files of
    // the random map, every player, the flags, a new limited pool of
    // civilizations, no modded data set and a new identifier.
    void reset();
    // 0x610c70: the defaults of the game itself: the mode, the map, the
    // difficulty (the fifth level), two players, the speed of number 1, a
    // population of 200; cheats in a single player game, a recorded game
    // and locked teams in a multiplayer one.
    void resetGame();
    // 0x610d60: a player as it starts, with the index of its place.
    void resetPlayer(ScenarioPlayerIndexNoGaia index);
    // 0x610bd0: a new limited pool of civilizations (+0x4c).
    void resetCivPool();
    // 0x610250: a player's slot given another's player, which starts over
    // in its own slot (CommPlayer's move, 0x596e30, passes the comm
    // players' indexes).
    void movePlayer(CommPlayerIndexExcludingGaia to, CommPlayerIndexExcludingGaia from);
    // 0x60d0a0: the player whose civilization a player's follows: the first
    // earlier player that this computer plays (mHumanity 2 or 4) in the same
    // place of the scenario, or the player itself. The executable returns it
    // in memory, so it is a TypedIndex, not an int (the player slot's index
    // is what it holds).
    ScenarioPlayerIndexNoGaia getLocalPlayerIndex(ScenarioPlayerIndexNoGaia player) const;
    // 0x60e530: the colour of a player: its own when it overrides the
    // scenario's (not -1), else its place's, through the scenario's colour
    // of the place when the options have a scenario.
    int getPlayerColor(CommPlayerIndexExcludingGaia index);
    // 0x60e950: the scenario of the options' server, null for none.
    TribeScenario *getScenario();
    // 0x6135b0, 0x613650: setters of the two kinds of map.
    void setResolvedMapType(int type);
    void setUserChosenMapType(int type);
    // 0x613660: the options of a multiplayer game this computer creates
    // (CommStateCreateGame's slot 2): the user of a Steam id and a name the
    // first player, the standard rules without cheats, eight players, the
    // others open with a random civilization; then made valid. The name is
    // ours, to sort where it lies.
    void setupCreatedGame(unsigned long long steamId, const String &name);
    // 0x610f30: every value of the options, read from or written to the
    // stream by its direction, as the stream's version holds them; options
    // read are made valid when asked. 0x6139c0: the version (1006) and the
    // options, written. 0x60ca30: the civilizations' arrays of an old stream
    // (not reconstructed yet).
    Result serialize(float version, SerializeStream *pS, bool validate);
    // 0x60d5e0: the options' details added to a saved game's (a name and
    // a value each; the open and save screens' details' lists).
    void getDetails(std::vector<std::pair<String, String>> *details);
    // 0x60d420: the options described as a text ("GameOptions: \n{\n", then
    // "  name: value\n" for each of the details, then "}\n"): what a
    // counted pointer to the options describes itself as.
    String describe();
    Result write(Stream *pS);
    // 0x610650: the options read from a stream: the version (at most 1006,
    // kept as the options' own), then every value as that version holds
    // them, made valid. The flag is not read; the reflection passes true.
    Result read(Stream *pS, bool unused);
    // 0x610450: the options as a profile of a version holds them: from 2.04
    // through read, before that every value at the profile's own version.
    Result readFromProfile(float version, Stream *pS);
    // 0x60f030: the players' places in the scenario back to their own index,
    // and no colours over the scenario's.
    void resetScenarioPlayers();
    // 0x60d160: new options read from a stream (the version, "&version",
    // then every value as that version holds them, made valid when asked),
    // held by `options` once read; a failure leaves `options` as it was.
    static Result readNew(ref_ptr<GameOptions> *options, Stream *pS, bool validate);
    Result exchangeCivAndRandomCivArrays(float version, SerializeStream *pS);
    // 0x613360: the starting and ending ages, the ending age raised to the
    // starting one; an ending age of 0 (none) keeps "post-Imperial" (6) as
    // the starting age for no ending one.
    void setAges(int startingAge, int endingAge);
    // 0x613480: the map's type: the chosen one while the resolved one is -3,
    // else the resolved one.
    void setMapType(int type);
    // 0x60eec0: a multiplayer game's host makes the seven other players
    // each take its own place of the scenario, no team, and a random
    // civilization (the mode 1, with the civilization 15 behind it).
    void resetOtherPlayers();
    // 0x60ee30: the rules of the scenario the game plays (its scenario
    // server's 0x55bf40), none without one.
    ref_ptr<DlcCampaignScenario> getScenarioRules();
    // Whether the game's mode plays a scenario: 5, 3 or 4, tested in that
    // order (the world's new game sets each player's population limit from
    // the options otherwise). Inline; the executable keeps an out-of-line
    // copy (0x52f180) that the tactical AI and two of the world's new
    // game's tests call.
    bool isScenarioMode() const { return mGameMode == 5 || mGameMode == 3 || mGameMode == 4; }
    // 0x60f070: whether the game's mode is played on a random map.
    bool isRandomMapMode() const;
    // 0x60e580: whether the players of a team are made allies in a new world
    // of a number of players: always in a random map's mode; in the modes
    // 3, 4 and 5 in a multiplayer game, or when the scenario says so and
    // there are more than three players.
    bool areTeamsAllied(unsigned int players);
    // 0x60f110: whether the map is made of a scenario of its own: not in
    // mode 3; the map types 49-58, 88-95, 107-111, 65, 96-106 and 117-121,
    // or a custom map (59) with a scenario file.
    bool isMapFromScenario();
    // 0x6134b0: the number of players; each of them that is not a human,
    // open, a computer or a spectator becomes a computer with the default
    // script, and the places past them are closed.
    void setPlayerCount(ScenarioPlayerIndexNoGaia count);
    // 0x6135c0: the scenario server of the options (+0x430).
    void setScenarioServer(const ref_ptr<RefCounted> &server);
    // 0x60f2f0: the options made consistent with the content and the mode:
    // spectators, the mode, the scenario server, the ages, the map's type,
    // the victory and its amount, the locked teams, every player.
    void makeDataValid();
    // 0x60f850: the name a multiplayer game is saved under: the game's
    // title, "-" and the game's identifier; "Default-" and the identifier
    // when the title has a character a file's name cannot have
    // (CommHandler's 0x587d40). The name is ours.
    String getSaveGameName();
    // 0x610210: the players' half of makeValid (makePlayerSlotsValid, then
    // 0x60f170).
    void makePlayersValid();
    // 0x610240: options read made valid: makeDataValid, then the players'
    // slots only (0x610220), not their computers' scripts. The names are
    // ours, to sort where they lie.
    void makeValidForRead();
    void makePlayersValidForRead();
    // 0x60c900: the options let go of the settings they belong to (+0x84),
    // as a profile does of its four before it goes; the argument is not
    // read.
    void releaseParent(Settings *parent);
    // 0x60f920: the players' slots: a single player game's first player a
    // human, every civilization one the content offers, computers up to
    // the number of players and closed slots behind them; then each person
    // and each computer put in a place of the teams' and colours' choices
    // (their own when it is free, else the least taken), the places in the
    // world numbered, and the players counted.
    void makePlayerSlotsValid();
    // 0x60f170: every computer player's script one of the data set's (the
    // first of them when its own is not).
    void makeAiScriptsValid();
    // 0x60c520: the types of the maps of a style that the game's mode can
    // play on the content the game may use.
    std::vector<int> getMapTypesOfStyle(int style);
    // 0x60b880: the kind of victory of a scenario's victory condition.
    int victoryTypeOfScenario(int scenarioVictory) const;
    // 0x610d80: every player's computer name emptied.
    void clearAiPlayerNames();
    // 0x610e10: each player that plays another's civilization (its local
    // player index, getLocalPlayerIndex) given that player's choice.
    void copyFollowedCivilizations();
    // 0x6137e0: the options of the scenario editor's new map: the mode 3,
    // two players, then made valid.
    void setScenarioEditorDefaults();
    // 0x613810: the rules of a standard game against the computer (the main
    // menu's): animals, predators, cheats and the fog of war on, trading on
    // and the teams' bonuses kept, no extra starting units, the map's type
    // to be resolved again (-3) and no player's team resolved; then made
    // valid.
    void setStandardGameRules();
    // 0x613850: every player's resolved team back to none (0).
    void clearResolvedTeams();
    // 0x60e400: the type of the map (the chosen one while the resolved one
    // is -3). 0x60e3a0: the kind of map the map-style list shows (2 for a
    // custom map, -1 for none, else the map's category).
    int getMapType() const;
    // 0x4d7540: the map type the player chose (the linker's one copy of
    // identical getters: AIModule's slot 1 is the same code).
    int getUserChosenMapType() const;
    int getMapStyle() const;
    // 0x60e450: the players that play (humanity 2, 3 or 4).
    int getNumPlayingPlayers();
    // 0x60e420: the computer players (humanity 4); 0x60e4c0: the humans
    // (2, and 3 for one who left).
    int getNumComputerPlayers();
    int getNumHumanPlayers();
    // 0x60bdd0: whether two humans are on the same team (2 to 5). The name
    // is ours, capitalised to sort where it lies.
    bool HumansShareTeam();
    // 0x60d120: the slot of the player of a Steam id (false for none).
    bool findPlayerBySteamId(unsigned long long steamId, unsigned int *index);
    // 0x60e660: the files the random map is made from: a custom map's own
    // two (type 59), else the map's script and real world scenario in the
    // folder of the options' data set (none for a map type without its
    // information).
    void getRandomMapFiles(FilePath *scriptFile, FilePath *scenarioFile);
    // 0x60e7b0: the files a player must have to join: a scenario game's
    // (mode 3) scenario or campaign, else a random map game's custom map
    // (type 59) and its scenario when it names one; none otherwise.
    std::vector<UniqueFile *> getRequiredFiles();
    // 0x60e380: the width (and height) of the map in tiles, of its size and
    // type (mapsize.cpp's 0x7d4280).
    int getMapSizeInTiles();
    // 0x6133c0: the game's mode, and the scenario or campaign of a custom
    // mode dropped when the new mode does not play one.
    void setGameMode(int mode);
    // 0x60e9f0: the choices of the teams and colours. A single player game
    // that plays a scenario of its own takes the scenario's (0x567410); any
    // other game makes one face for each of the eight players, with the
    // colours the scenario gives their places when it has some.
    PlayerChoices getPlayerChoices();
    // 0x5036f0: the content this game may use (the constructor's argument).
    // The executable's only copy of this getter lies in another unit's code
    // (in front of the AI's 0x503750: the compiler kept that copy out of
    // line); written here as the method it is, so that its callers call it.
    ref_ptr<const DlcOptions> getDlcOptions() const;
    // The difficulty, inlined where it is used (the AI's 0x4f5960).
    ref_ptr<const Difficulty> getDifficulty() const { return mrefDifficulty; }

    UniqueFile mCustomScenarioOrCampaignFile;   // +0xc
    UniqueFile mCustomRandomMapFile;            // +0x20
    UniqueFile mCustomRandomMapScenarioFile;    // +0x34
    bool mIsRanked;                             // +0x48
    bool mAllowSpectators;                      // +0x49
    ref_ptr<LimitedCivPool> mrefLimitedCivPool;           // +0x4c
    VictoryCondition mVictory;                  // +0x50
    Guid mGuid;                                 // +0x58
    String mGameTitle;                          // +0x68
    int unk_0x74;                               // +0x74
    bool unk_0x78;                              // +0x78
    float mInternalVersion;                             // +0x7c, 1006 from the constructor
    bool unk_0x80;                              // +0x80
    Settings *mParentSettings;                         // +0x84, the settings it belongs to again
    ref_ptr<const DlcOptions> mrefDlcOptions;   // +0x88
    ref_ptr<const Difficulty> mrefDifficulty;   // +0x8c
    int mMapSize;                               // +0x90
    int mResolvedMapType;                       // +0x94
    int mUserChosenMapType;                     // +0x98
    int mVisibility;                               // +0x9c, mVisibility; Game's slot 19 asks whether it is 2 or 3
    int mResourceLevel;                         // +0xa0
    int mStartingAge;                           // +0xa4
    int mEndingAge;                             // +0xa8
    int mGameMode;                              // +0xac
    std::array<GameOptionsPlayer, 8> mPlayerInfo; // +0xb0
    int mNumPlayersExcludingGaia;               // +0x3f0
    float mGameSpeed;                           // +0x3f4
    int mTreatyLength;                          // +0x3f8
    int mPopulationLimit;                              // +0x3fc, mPopulationLimit (Game's option LIMIT sets it)
    bool mTradingEnabled;                       // +0x400
    bool mTeamBonusesDisabled;                  // +0x401
    bool mRandomizePositions;                   // +0x402
    bool mFullTechTreeEnabled;                  // +0x403
    unsigned char mNumberOfStartingUnits;       // +0x404
    bool mTeamsLocked;                          // +0x405
    bool mSpeedLocked;                          // +0x406
    int mMultiPlayerKind;                              // +0x408, the kind of game (2 by default; serialised as the boolean "isMultiPlayer", == 1)
    bool mRecordGameEnabled;                    // +0x40c
    bool mAnimalsEnabled;                       // +0x40d
    bool mPredatorsEnabled;                     // +0x40e
    bool mCheatsEnabled;                        // +0x40f
    float mVersion;                             // +0x410
    bool mColoredChatEnabled;                   // +0x414
    bool mFogOfWarEnabled;                      // +0x415
    bool mCheatNotificationsEnabled;            // +0x416
    int mLobbyVisibilityId;                     // +0x418
    String mModdedDatasetTitle;                 // +0x41c
    unsigned long long mModdedDatasetWorkshopId; // +0x428
    // +0x430, a counted pointer (the Definitive Edition's options end with a
    // ref_ptr<ScenarioServer>, whose functions they call).
    ref_ptr<RefCounted> mrefScenarioServer;
};

// The options read from and written to a stream as an object, as the
// reflection's ReflectTypeCustom<GameOptions> does (its slots 3 and 5,
// 0x6103d0 and 0x613940). Inline: the slots expand them.
template <class T>
class StreamSerializer;
template <>
class StreamSerializer<GameOptions> {
public:
    static Result Read(Stream *pS, GameOptions *value) { return value->read(pS, true); }
    static Result Write(Stream *pS, GameOptions *value) { return value->write(pS); }
};

// The options in JSON and as a text (the reflection's Serializer,
// engine/reflect/reflect.h): JSON is not implemented, the text is the
// options' description (0x60d420). Inline: ReflectTypeCustom<GameOptions>'s
// slots 2, 4 and 6 (0x610340, 0x6138b0, 0x60c9b0) and the describer of a
// counted pointer to the options (0x5a2130) expand them.
class OmJson;
template <class T>
class Serializer;
template <>
class Serializer<GameOptions> {
public:
    static Result read(const OmJson &json, GameOptions &value) { return Result(0, "", 0, "Not implemented binary read"); }
    static Result write(OmJson &json, const GameOptions &value) { return Result(0, "", 0, "Not implemented binary write"); }
    static String describe(const GameOptions &value) { return const_cast<GameOptions &>(value).describe(); }
};

// Registers the type with the reflection (0x610850).
void registerGameOptions();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcOptions, m_dataSet) == 0x8, "");
static_assert(offsetof(DlcOptions, m_packages) == 0xc, "");
static_assert(sizeof(DlcOptions) == 0x18, "");
static_assert(sizeof(VictoryCondition) == 0x8, "");
static_assert(sizeof(VisibilityEntry) == 0x18, "");
static_assert(sizeof(AgeEntry) == 0x1c, "");
static_assert(sizeof(PlayerChoiceFace) == 0x10, "");
static_assert(offsetof(PlayerChoices, m_facesOfType0) == 0xc, "");
static_assert(offsetof(PlayerChoices, m_facesForTwoAndZero) == 0x18, "");
static_assert(offsetof(PlayerChoices, m_facesForFour) == 0x24, "");
static_assert(sizeof(PlayerChoices) == 0x30, "");
static_assert(offsetof(GameOptions, mCustomScenarioOrCampaignFile) == 0xc, "");
static_assert(offsetof(GameOptions, mCustomRandomMapFile) == 0x20, "");
static_assert(offsetof(GameOptions, mCustomRandomMapScenarioFile) == 0x34, "");
static_assert(offsetof(GameOptions, mIsRanked) == 0x48, "");
static_assert(offsetof(GameOptions, mrefLimitedCivPool) == 0x4c, "");
static_assert(offsetof(GameOptions, mVictory) == 0x50, "");
static_assert(offsetof(GameOptions, mGuid) == 0x58, "");
static_assert(offsetof(GameOptions, mGameTitle) == 0x68, "");
static_assert(offsetof(GameOptions, mInternalVersion) == 0x7c, "");
static_assert(offsetof(GameOptions, mParentSettings) == 0x84, "");
static_assert(offsetof(GameOptions, mrefDlcOptions) == 0x88, "");
static_assert(offsetof(GameOptions, mrefDifficulty) == 0x8c, "");
static_assert(offsetof(GameOptions, mVisibility) == 0x9c, "");
static_assert(offsetof(GameOptions, mGameMode) == 0xac, "");
static_assert(offsetof(GameOptions, mPlayerInfo) == 0xb0, "");
static_assert(offsetof(GameOptions, mNumPlayersExcludingGaia) == 0x3f0, "");
static_assert(offsetof(GameOptions, mPopulationLimit) == 0x3fc, "");
static_assert(offsetof(GameOptions, mTradingEnabled) == 0x400, "");
static_assert(offsetof(GameOptions, mSpeedLocked) == 0x406, "");
static_assert(offsetof(GameOptions, mMultiPlayerKind) == 0x408, "");
static_assert(offsetof(GameOptions, mCheatsEnabled) == 0x40f, "");
static_assert(offsetof(GameOptions, mVersion) == 0x410, "");
static_assert(offsetof(GameOptions, mCheatNotificationsEnabled) == 0x416, "");
static_assert(offsetof(GameOptions, mLobbyVisibilityId) == 0x418, "");
static_assert(offsetof(GameOptions, mModdedDatasetTitle) == 0x41c, "");
static_assert(offsetof(GameOptions, mModdedDatasetWorkshopId) == 0x428, "");
static_assert(offsetof(GameOptions, mrefScenarioServer) == 0x430, "");
static_assert(sizeof(GameOptions) == 0x438, "");
#endif
