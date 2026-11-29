// gameoptionsplayer.h: one of the eight players of a game's options
// (game/settings/gameoptions.h): who plays it (a human's name and Steam id,
// or the computer's script and name), its civilization, its teams, its
// places in the scenario and in the world, its version of the game and
// data, and its ratings. 0x68 bytes; GameOptions holds eight.
//
// Original path: not known; game/settings/gameoptionsplayer.cpp is
// provisional, after the Definitive Edition's (Game/Settings/
// GameOptionsPlayer.cpp, whose class has the same members), as is the class
// name: the class has no virtual function, so no RTTI. The member names are
// the texts of the checks of its reading (0x614ec0, "& mScenarioPlayerIndex"
// and the others); the function names are ours. Partly reconstructed
// (gameoptionsplayer.cpp says what is left).

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/settings/civilizationchoice.h"

class Civilization;
struct PlayerChoiceFace;

// Defined in game/settings/gameoptionsplayer.cpp.

// The index of a player in the world, Gaia included (the Definitive
// Edition's TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, -1>;
// the name of the typedef is ours), and its invalid index
// (TypedIndex<...>::Null in the Definitive Edition), -1 in the executable's
// .data (0xaab914): gameoptionsplayer.cpp says where it lies.
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
extern WorldPlayerIndexIncludingGaia g_nullWorldPlayerIndex;

class GameOptionsPlayer {
public:
    // 0x614100: no civilization chosen yet (the mode of number 1 and the
    // civilization of number 1), no index in the scenario or the world; then
    // reset as the first player.
    GameOptionsPlayer();
    // The destructor is implicit; 0x57d170 is the copy the compiler kept out
    // of line (in an earlier file).

    // 0x614310: the player as it starts in new options: human, of the
    // given index in the scenario, with the mode and civilization of number
    // 1, no name and no team.
    void reset(ScenarioPlayerIndexNoGaia index);
    // 0x615a40: the player written to a stream: the version, then its
    // members (the teams and the civilization's name's number as bytes).
    Result Write(Stream *stream);
    // 0x614ec0: the player read back: the version, then its members, those
    // a version lacks left as they are (the resolved team before 4, the
    // computer's name before 3, the ratings before 5); a colour written
    // before version 2 counted from 1.
    Result Read(Stream *stream);
    // The version a player is written in (0x9cd150, 5).
    static const int VERSION = 5;
    // 0x6145b0: its details for the open and save screens' lists
    // ("%sName", "%sHumanity", "%sAI Script Base Name"...), each name led
    // by Indent(depth).
    void getDetails(std::vector<std::pair<String, String>> *details, int depth);
    // 0x614450: no computer's script: the name's index 0 and no script.
    void resetAiScript();
    // 0x615820: a human of a Steam id and a name (humanity 2), with that
    // user's two ratings ("STAT_ELO_DM", "STAT_ELO_RM": this computer's
    // user's own statistics, another's from the lobby), and no computer's
    // script.
    void setHumanPlayer(unsigned long long steamId, String name);
    // 0x614cb0: the colour that overrides the scenario's, -1 for none.
    int getOverrideColor() const;
    // 0x614cc0: the player made valid for the kind of game: the humans'
    // names and Steam ids renewed, a computer's name index and script, and
    // the rest of a player that is not one of the humans (mHumanity 2, 3
    // or 6). Spectators are allowed or not (the options' mAllowSpectators).
    void makeValid(bool allowSpectators);
    // 0x614510: no human: no name, Steam id, version, data file CRC or
    // ratings.
    void clearHuman();
    // 0x614550: the name of its computer's script (game/ai/aiscripts.h).
    LocalizedString getAiScriptName() const;
    // 0x615980: a spectator of a Steam id and a name (humanity 6, the
    // civilization 33), with no computer's script and no place in the
    // world.
    void setSpectator(unsigned long long steamId, String name);
    // 0x615540: the choice of civilization taken; a spectator's choice (the
    // civilization 33) makes the player a spectator (humanity 6).
    void setCivilization(CivilizationChoice choice);
    // 0x6155f0: the player put in a place of the scenario: its index, the
    // name the game's scenario gives that place (when the game options
    // have one), and the place's civilization unless it has none (-1).
    void setScenarioPlace(const PlayerChoiceFace &face);
    // 0x6155d0: the player as a saved game's world has it (the world's
    // load): its humanity, its index in the world and its human's name.
    void setLoadedPlayer(int humanity, WorldPlayerIndexIncludingGaia index, const char *name);
    // 0x615780: a computer player of a script.
    void setComputer(String script);
    // 0x615800: a closed slot (humanity 1), with no place in the world.
    void setClosed();
    // 0x615940: a human who left the game (humanity 3; the network code's
    // dropped players), its script reset. The name is ours.
    void setHumanLeft();
    // 0x615960: an open slot (humanity 0), with no place in the world.
    void setOpen();
    // 0x615a20: the colour that overrides the scenario's (-1 for none).
    void setOverrideColor(int color);
    // 0x615a30: the player's index in the scenario.
    void setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index);
    // The player's team: the resolved one once there is one, else the
    // chosen one. Inline (0x60eec0 expands it).
    void setTeam(int team)
    {
        if (mResolvedTeam == 0)
            mUserChosenTeam = team;
        else
            mResolvedTeam = team;
    }
    // The player's team, read the same way (launchlevel.cpp expands it): 1
    // for none, 2 to 5 a team, 6 a random one.
    int getTeam() const { return mResolvedTeam != 0 ? mResolvedTeam : mUserChosenTeam; }

    int mUserChosenTeam;                        // +0x0, 1 for no team
    int mResolvedTeam;                          // +0x4
    int mDatFileCrc;                            // +0x8
    String mHumanPlayerName;                    // +0xc
    unsigned char mMultiPlayerGameVersion;      // +0x18
    unsigned long long mSteamId;                // +0x20
    String mAiScriptBaseName;                   // +0x28
    unsigned char mAiCivNameIndex;              // +0x34
    String mAiPlayerName;                       // +0x38
    int mPlayer_DM_ELO;                         // +0x44
    int mPlayer_RM_ELO;                         // +0x48
    ScenarioPlayerIndexNoGaia mScenarioPlayerIndex;                 // +0x4c
    WorldPlayerIndexIncludingGaia mWorldPlayerArrayIndexIncludingGaia; // +0x50
    int mHumanity;                              // +0x54, 1 for a human
    CivilizationChoice mCivilizationChoice;     // +0x58
    int mOverrideScenarioColorTableId;          // +0x60, -1 for none
    // +0x64: padding to the 8-byte alignment mSteamId gives the class (the
    // compiler's copy constructor, 0x57c5e0, does not copy it).
};

// A player written by its writer, the result handed on as the caller's
// (0x60ae80, in game/settings/gameoptions.cpp's span).
class Stream;
Result SWrite(const char *file, int line, const char *expression, Stream *stream, GameOptionsPlayer *value);
// And read by its reader (0x60adb0, likewise).
Result SRead(const char *file, int line, const char *expression, Stream *stream, GameOptionsPlayer *value);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(GameOptionsPlayer, mHumanPlayerName) == 0xc, "");
static_assert(offsetof(GameOptionsPlayer, mMultiPlayerGameVersion) == 0x18, "");
static_assert(offsetof(GameOptionsPlayer, mSteamId) == 0x20, "");
static_assert(offsetof(GameOptionsPlayer, mAiScriptBaseName) == 0x28, "");
static_assert(offsetof(GameOptionsPlayer, mAiCivNameIndex) == 0x34, "");
static_assert(offsetof(GameOptionsPlayer, mAiPlayerName) == 0x38, "");
static_assert(offsetof(GameOptionsPlayer, mScenarioPlayerIndex) == 0x4c, "");
static_assert(offsetof(GameOptionsPlayer, mWorldPlayerArrayIndexIncludingGaia) == 0x50, "");
static_assert(offsetof(GameOptionsPlayer, mHumanity) == 0x54, "");
static_assert(offsetof(GameOptionsPlayer, mCivilizationChoice) == 0x58, "");
static_assert(offsetof(GameOptionsPlayer, mOverrideScenarioColorTableId) == 0x60, "");
static_assert(sizeof(GameOptionsPlayer) == 0x68, "");
#endif
