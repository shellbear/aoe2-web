// launchlevel.h: the start of a game (the launch of its level). Partly
// reconstructed: launchlevel.cpp says what is written.
//
// Original path: launchlevel.cpp, the path the file's checks pass
// (0x75d4ba and on); the header's name follows it. Every name here is ours.

#pragma once

#include <stddef.h>

#include <set>
#include <unordered_map>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"

class Civilization;
class CommHandler;
class GameOptions;

// What the start knows of one player of the options (0x2c bytes). The log
// of the start ("Slot%u: %s of (%s) - poolSize(%u)%s", "Potential choices",
// "Available choices") names the two lists.
class LaunchLevelPlayer {
public:
    LaunchLevelPlayer();                // 0x75d5a0
    ~LaunchLevelPlayer();               // 0x75d7e0

    int m_mode;                         // +0x0, the civilization's mode (CivilizationMode: 0 specific, 1 random, 2 spectator, 3 mirror), -1 to start with
    int m_civilization;                 // +0x4, the civilization resolved, -1 for none yet
    std::vector<int> m_pool;            // +0x8, the civilizations a random or mirror choice may get
    std::vector<int> m_choices;         // +0x14, the pool less the civilizations other players took
    int m_team;                         // +0x20, the options' (1 none, 2 to 5, 6 random), then the one dealt
    int m_humanity;                     // +0x24, the comm player's (1 to start with)
    bool m_sharesPlace;                 // +0x28, a person who plays the place of an earlier person (0x75f380)
    bool m_explicit;                    // +0x29, its civilization (or spectator) chosen, not random
};

// The start of a game from its options (the class name is not known; the
// name is ours, after the file). 0x48 bytes, on the stack of the game setup
// screen's start (GameSetupScreen::launchGame).
class LaunchLevel {
public:
    // 0x75d3a0: the options, the comm handler, and the number of the
    // scenario's players; one LaunchLevelPlayer for each player of the
    // options. Logs "Launching new level now. Resolve settings...".
    LaunchLevel(ref_ptr<GameOptions> options, CommHandler *comm, ScenarioPlayerIndexNoGaia scenarioPlayers);
    // 0x75d700
    ~LaunchLevel();
    // 0x75e650: the start's work: the calculations first when they are
    // asked for (+0x44; "Performing actual calculations:", 0x75f490), then
    // the settings resolved (0x75e6a0).
    void run();
    // 0x75e6a0: the settings resolved: the random seed chosen (the sync
    // log's explicit one, else the game's map seed, else a new one) and
    // kept as the host's; the players' kinds taken from the comm players;
    // a scenario's places shuffled when the options ask (0x43a3d0, an empty
    // function); then the steps 0x75f380, 0x760420 and 0x75f5a0, and
    // 0x75e360 when asked. All of it in English, for the log: another
    // language is set back afterwards.
    void resolveSettings(bool unk);
    // 0x75f380: marks each person (mHumanity 2) who plays the same place
    // of the scenario as an earlier person who does not share it, then
    // records that the places are settled (+0x3c).
    void resolveSharedPlaces();
    // 0x75e0d0: whether a player of the options asks for a random team (6).
    bool hasRandomTeam();
    // 0x760420: the teams resolved. A random team is dealt to each player
    // that asks for one, in a shuffled order (the game's random numbers):
    // no team in a game of fewer than four players with places, else a
    // new team while there are fewer than two, else one of the smallest.
    // A person who shares an earlier person's place takes that person's
    // team. The teams go into the options' resolved teams (+0x3d records
    // it).
    void resolveTeams();
    // 0x75f490: the start begun again for the calculations: the players made
    // again (when there were any), each a person to start with (humanity 1),
    // the pools' limit 32, the places not settled, the reserved
    // civilizations and the pools' sizes cleared, and no calculation asked.
    void resetForCalculations();
    // 0x75f5a0: the civilizations resolved, in three phases: each player's
    // pool gathered (its explicit choice, or the playable civilizations of a
    // random or mirror choice, at most m_maxPoolSize of them), the random
    // ones dealt as uniquely as possible (0x760160), the mirrors resolved
    // (0x75ed90). All of it logged.
    void resolveCivilizations();
    // 0x760160: the random civilizations dealt, the players with the
    // smallest pools first.
    void assignRandomCivilizations();
    // 0x75fb10: a random civilization dealt to one player: one of its pool
    // that no other player was dealt, or else one of those dealt least
    // often (m_reserved counts them).
    void assignRandomCivilization(ScenarioPlayerIndexNoGaia index);
    // 0x75ed90: a mirror player's civilization: one the other teams play
    // that its own team does not, or else one of its pool its team does not
    // play (*fallback set).
    int mirrorCivilization(int team, std::vector<int> pool, bool *fallback);
    // 0x75e990: the civilizations dealt to the players of a team other than
    // "none" (1).
    void getTeamCivilizations(int team, std::vector<int> *civilizations);
    // 0x75ea10: the civilizations dealt to the players of a team.
    void getCivilizationsOfTeam(int team, std::vector<int> *civilizations);
    // 0x75ea80: the civilizations of the teams 1 to 5 but `team` (unless
    // that is 1), each counted as often as one team has it.
    void getOtherTeamsCivilizations(int team, std::vector<int> *civilizations);
    // 0x75f440: takes the first `civilization` out of a list; whether there
    // was one.
    bool removeCivilization(std::vector<int> *civilizations, int civilization);
    // 0x75e360: the civilizations and teams resolved written into the
    // options.
    void applyCivilizations();
    // The shuffle of a scenario's places, which does nothing in this build:
    // the code is the executable's one empty function of one argument
    // (0x43a3d0, folded).
    void shuffleScenarioPlaces(ScenarioPlayerIndexNoGaia count);

    std::unordered_map<int, unsigned int> m_reserved; // +0x0, how many players each civilization was dealt to ("ReservedCivs")
    std::set<unsigned int> m_poolSizes;     // +0x20, the sizes of the players' pools
    ref_ptr<GameOptions> m_options;         // +0x28
    LaunchLevelPlayer *m_players;           // +0x2c, one for each player of the options
    CommHandler *m_comm;                    // +0x30
    ScenarioPlayerIndexNoGaia m_playerCount; // +0x34, the options' number of players
    unsigned int m_maxPoolSize;             // +0x38, 32 from the constructor; the unit tests' limit ("UNITTESTLIMIT")
    bool m_placesResolved;                          // +0x3c
    bool m_teamsResolved;                          // +0x3d
    ScenarioPlayerIndexNoGaia m_scenarioPlayers; // +0x40, the scenario's players that play
    bool m_calculate;                       // +0x44
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(LaunchLevelPlayer) == 0x2c, "");
static_assert(offsetof(LaunchLevel, m_poolSizes) == 0x20, "");
static_assert(offsetof(LaunchLevel, m_options) == 0x28, "");
static_assert(offsetof(LaunchLevel, m_playerCount) == 0x34, "");
static_assert(offsetof(LaunchLevel, m_scenarioPlayers) == 0x40, "");
static_assert(sizeof(LaunchLevel) == 0x48, "");
#endif

// The civilizations a player of the options may play. A game restored from
// a saved game keeps the civilization the player had (none for a
// spectator, 33, which sets *spectator). Otherwise a computer player
// (mHumanity 2 or 6) or one of this computer's players (4) gets the
// civilizations of the data set's packages: of those installed on this
// computer, in a single player game or for 4, else of those the lobby says
// the player has (none when it does not say); a multiplayer game's pool of
// civilizations adds its own. A computer player sets *spectator when one of
// those packages' data sets lists the package 2. Any other player gets
// none. The player is a typed index: every caller passes it as a class
// by value. 0x75ef60.
std::vector<ref_ptr<Civilization>> getPlayableCivilizations(CommHandler *comm, ref_ptr<GameOptions> options,
                                                            ScenarioPlayerIndexNoGaia player, bool *spectator);
