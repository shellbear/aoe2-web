// launchlevel.cpp: the start of a game (launchlevel.h): the settings
// resolved, the teams dealt, the civilizations resolved (explicit, random
// as uniquely as possible, mirrors), written into the options, and the
// civilizations a player may play, which the game setup screen asks for
// each player.
//
// Original path: launchlevel.cpp, the path the file's checks pass (from
// the code at 0x75d4ba to 0x760420). The file lies among the old files directly under
// the source tree; from 0x75d3a0 to past 0x760420 its functions pass the
// path. In it but not written here: the instances of the standard
// library's templates for the set of pool sizes (0x75c660, 0x75c7c0), the
// map of reserved civilizations (0x75d950 operator[], 0x75df60 its copy,
// and find, 0x75e900) and the vectors (0x75d840, 0x479f30, 0x52aef0, 0x5d40a0),
// and the log's instances (SyncLogger's header; src/Decomp/Placeholders.h).
// Not reconstructed yet: the calculations (0x75f490), which only the unit
// tests ask for.

#include "launchlevel.h"

#include <stddef.h>

#include <algorithm>
#include <set>
#include <unordered_map>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/dlc/limitedcivpool.h"
#include "game/settings/civilizationchoice.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/multiplayerquickmatchoptions.h"
#include "game/settings/team.h"
#include "game/game.h"

// The civilizations' Find by a number is not instantiated here, as in
// game.cpp: reservedCivilizationsText's key then gets the executable's
// stack cookie.
extern template Civilization *CivilizationTree::Find<int>(const int &key);

// 0x75d3a0
LaunchLevel::LaunchLevel(ref_ptr<GameOptions> options, CommHandler *comm, ScenarioPlayerIndexNoGaia scenarioPlayers)
{
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "Launching new level now. Resolve settings..."); // :15
    m_options = options;
    m_comm = comm;
    m_playerCount = ScenarioPlayerIndexNoGaia(m_options.pointer->mNumPlayersExcludingGaia);
    m_players = new LaunchLevelPlayer[m_playerCount.m_value];
    m_placesResolved = false;
    m_teamsResolved = false;
    m_maxPoolSize = 0x20;
    m_scenarioPlayers = scenarioPlayers;
    m_calculate = false;
}

// 0x75d5a0
LaunchLevelPlayer::LaunchLevelPlayer()
{
    m_mode = -1;
    m_civilization = -1;
    m_team = 0;
    m_humanity = 1;
    m_sharesPlace = false;
    m_explicit = false;
}

// 0x75d700
LaunchLevel::~LaunchLevel()
{
    delete[] m_players;
}

// 0x75d7e0
LaunchLevelPlayer::~LaunchLevelPlayer()
{
}

// 0x75d9f0
// The civilizations dealt and how often, for the log: "EMPTY", or each
// civilization's first four letters and its count in brackets ("%s[%d]":
// the executable's text, checked by strscan; not "%s(%d)").
String reservedCivilizationsText(std::unordered_map<int, unsigned int> reserved)
{
    String text;
    bool first = true;
    if (reserved.size() == 0)
        text += "EMPTY";
    for (std::unordered_map<int, unsigned int>::iterator i = reserved.begin(); i != reserved.end(); ++i) {
        if (!first)
            text += ", ";
        int civilization = i->first;
        String name(g_civilizations.Find(civilization)->getName());
        name = name.Left(4);
        text += String("%s[%d]", name, i->second);
        first = false;
    }
    return text;
}

// 0x75dc20
// A list of civilizations for the log: "EMPTY", or each one's first four
// letters.
String civilizationsText(std::vector<int> civilizations)
{
    String text;
    bool first = true;
    if (civilizations.size() == 0)
        text += "EMPTY";
    for (std::vector<int>::iterator i = civilizations.begin(); i != civilizations.end(); ++i) {
        if (!first)
            text += ", ";
        String name(g_civilizations.Find(*i)->getName());
        name = name.Left(4);
        text += String("%s", name);
        first = false;
    }
    return text;
}

// 0x75de40
// A team's name for the log, by the reflection.
// 0.912 (log text, above the glue bar): the executable keeps the returned
// text's flag word (set 2, then cleared) around the call where this build
// constructs the result in place; the call and its arguments are the same.
String teamText(Team::Id team)
{
    return g_reflectRegistry->describe(team);
}

// 0x75e0d0
bool LaunchLevel::hasRandomTeam()
{
    for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
        if (m_options.pointer->mPlayerInfo[i].getTeam() == 6)
            return true;
    }
    return false;
}

// 0x75e360
// 0.971 (Find's body not seen here; seeing it would
// cost reservedCivilizationsText its exactness; the logged slot,
// name and team text passed as temporaries, `+slot`, `+name`, `+random`,
// as the executable): the calls,
// tests, logs and stores follow the executable's, each lookup's key now the
// executable's copy in a frame slot (`+m_civilization`). What differs is
// the frame (4 bytes more here, every slot shifted) and the team's stores,
// which the executable addresses as the options plus the entry's offset
// kept in a slot (layout only, two attempts: a forced-inline lookup taking
// the number by value scores the same).
void LaunchLevel::applyCivilizations()
{
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "  Finalizing changes:"); // :1055
    for (unsigned long i = 0; i < m_playerCount.m_value; i++) {
        GameOptionsPlayer &info = m_options.pointer->mPlayerInfo[i];
        LaunchLevelPlayer &player = m_players[i];
        if (player.m_humanity == 4 || player.m_humanity == 2) {
            CivilizationChoice choice = info.mCivilizationChoice;
            choice.setCivilization(g_civilizations.Find(+player.m_civilization));
            info.setCivilization(choice);
            if (m_options.pointer->mPlayerInfo[i].mResolvedTeam == 0)
                m_options.pointer->mPlayerInfo[i].mUserChosenTeam = player.m_team;
            else
                m_options.pointer->mPlayerInfo[i].mResolvedTeam = player.m_team;
            if (g_syncLogger->FUN_0076bc60(0)) {
                const char *random = player.m_team == 6 ? " team" : "";
                const char *name = g_civilizations.Find(+player.m_civilization)->getName();
                unsigned long slot = i + 1;
                g_syncLogger->FUN_0075cd70(__FILE__, __LINE__, 0, "    Slot%d: %s on %s%s", +slot, +name, // :1071
                                           teamText(static_cast<Team::Id>(player.m_team)), +random);
            }
        } else if (g_syncLogger->FUN_0076bc60(0)) {
            unsigned long slot = i + 1;
            g_syncLogger->FUN_0075cfa0(__FILE__, __LINE__, 0, "    Slot%d: Humanity %s", slot, // :1075
                                       MultiPlayerQuickMatchOptions::getHumanityText(player.m_humanity));
        }
    }
}

// 0x75e650
void LaunchLevel::run()
{
    if (m_calculate) {
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "\nPerforming actual calculations:"); // :77
        resetForCalculations();
    }
    resolveSettings(true);
}

// 0x75e6a0
// 1.000 (exact), the logged values passed as temporaries (`+explicitSeed`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The calls and tests follow the
// executable's, which keeps the explicit seed and later the language in one
// stack slot.
void LaunchLevel::resolveSettings(bool unk)
{
    g_syncLogger->FUN_0076a4c0(1);
    int seed = g_game->getRandomSeedMap();
    int explicitSeed = g_syncLogger->m_explicitRandomSeed;
    if (explicitSeed >= 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 13, // :94
                                       "Using explicity random seed %d for host from SyncLogger settings",
                                       +explicitSeed);
        seed = explicitSeed;
    } else if (seed == -1) {
        seed = debug_rand(__FILE__, __LINE__); // :99
    }
    g_game->saveRandomSeedHost(seed);
    debug_srand(__FILE__, __LINE__, seed); // :102

    int english;
    g_localization->GetLanguageIndex("en", &english);
    int language = g_localization->GetCurrentLanguageIndex();
    String languageName;
    bool inEnglish = english == language;
    if (!inEnglish) {
        g_localization->SetLanguage(english);
        languageName = g_localization->GetLanguageName(language);
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 0, // :116
                                       "Switching to English from %s temporarily to log the level launch",
                                       languageName);
    }

    for (unsigned int i = 0; i < m_playerCount.m_value; i++)
        m_players[i].m_humanity = m_comm->getPlayer(CommPlayerIndexExcludingGaia(i))->getHumanity();
    int mode = m_options.pointer->mGameMode;
    if ((mode == 5 || mode == 3 || mode == 4) && m_options.pointer->mRandomizePositions)
        shuffleScenarioPlaces(m_scenarioPlayers);
    resolveSharedPlaces();
    resolveTeams();
    resolveCivilizations();
    if (unk)
        applyCivilizations();

    if (!inEnglish) {
        g_localization->SetLanguage(language);
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 0, "Switching back to %s", languageName); // :169
    }
}

// 0x75e990
void LaunchLevel::getTeamCivilizations(int team, std::vector<int> *civilizations)
{
    for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
        LaunchLevelPlayer &player = m_players[i];
        if ((player.m_humanity == 4 || player.m_humanity == 2) && player.m_civilization != -1 && player.m_team != 1
            && player.m_team == team)
            civilizations->push_back(player.m_civilization);
    }
}

// 0x75ea10
void LaunchLevel::getCivilizationsOfTeam(int team, std::vector<int> *civilizations)
{
    for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
        LaunchLevelPlayer &player = m_players[i];
        if ((player.m_humanity == 4 || player.m_humanity == 2) && player.m_civilization != -1
            && player.m_team == team)
            civilizations->push_back(player.m_civilization);
    }
}

// 0x75ea80
// 0.991 with the added test as `size() > 0` (lever de);
// the rest is registers.
void LaunchLevel::getOtherTeamsCivilizations(int team, std::vector<int> *civilizations)
{
    std::vector<int> result;
    for (int other = 1; other <= 5; other++) {
        std::vector<int> taken(result);
        std::vector<int> ofTeam;
        std::vector<int> added;
        if (other == team && team != 1)
            continue;
        getCivilizationsOfTeam(other, &ofTeam);
        for (int i = 0, count = (int)ofTeam.size(); i < count; i++) {
            if (!removeCivilization(&taken, ofTeam[i]))
                added.push_back(ofTeam[i]);
        }
        if (added.size() > 0)
            result.insert(result.end(), added.begin(), added.end());
    }
    *civilizations = result;
}

// 0x75ed90
int LaunchLevel::mirrorCivilization(int team, std::vector<int> pool, bool *fallback)
{
    std::vector<int> others;
    *fallback = false;
    getOtherTeamsCivilizations(team, &others);
    std::vector<int> own;
    getTeamCivilizations(team, &own);
    int ownCount = (int)own.size();
    for (int i = 0; i < ownCount; i++)
        removeCivilization(&others, own[i]);
    unsigned int count = others.size();
    if (count == 1) {
        int civilization = others[0];
        if (civilization != -1)
            return civilization;
    } else if (count > 1) {
        int civilization = others[(unsigned int)debug_rand(__FILE__, __LINE__) % count]; // :714
        if (civilization != -1)
            return civilization;
    }
    std::vector<int> choices(pool);
    for (int i = 0; i < ownCount; i++)
        removeCivilization(&choices, own[i]);
    int choiceCount = (int)choices.size();
    int pick = choiceCount == 1 ? 0 : debug_rand(__FILE__, __LINE__) % choiceCount; // :736
    int civilization = choices[pick];
    *fallback = true;
    return civilization;
}

// 0x75ef60
// 0.948 with the player's number as a one-element array
// (lever ag). Also measured, not kept (under 0.01 each, frame
// slots only): assignRandomCivilization's count and logging flag (0.925)
// and assignRandomCivilizations' pool size (0.885) the same way.
// 0.934: the calls, the checks and their order match; the executable lays
// out each early return (the empty lists) with its own copy of the
// clean-up and copies the Steam id onto the stack through a register.
std::vector<ref_ptr<Civilization>> getPlayableCivilizations(CommHandler *comm, ref_ptr<GameOptions> options,
                                                            ScenarioPlayerIndexNoGaia playerIndex, bool *spectator)
{
    unsigned int player[1] = {playerIndex.m_value};
    *spectator = false;
    std::vector<ref_ptr<DlcPackage>> packages;
    if (comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() != 0) {
        std::vector<ref_ptr<Civilization>> civilizations;
        if (options.pointer->mPlayerInfo[player[0]].mCivilizationChoice.getGameCivilizationId() == 33) {
            *spectator = true;
        } else {
            ref_ptr<Civilization> civilization = const_cast<Civilization *>(
                options.pointer->mPlayerInfo[player[0]].mCivilizationChoice.getCivilization());
            civilizations.push_back(civilization);
        }
        return civilizations;
    }

    GameOptionsPlayer &info = options.pointer->mPlayerInfo[player[0]];
    int humanity = info.mHumanity;
    bool computer = humanity == 2 || humanity == 6;
    int choosers[] = {2, 6, 4};
    if (std::find(choosers, choosers + 3, humanity) == choosers + 3)
        return std::vector<ref_ptr<Civilization>>();
    if (humanity == 4 || options.pointer->mMultiPlayerKind == 0)
        packages = DlcPackage::GetAll(3);
    else if (!comm->m_provider->m_matchmaking->getMemberPackages(info.mSteamId, &packages))
        return std::vector<ref_ptr<Civilization>>();
    if (computer) {
        for (const ref_ptr<DlcPackage> &package : packages) {
            if (package.pointer->m_dataSet.pointer->hasCompatiblePackage(2)) {
                *spectator = true;
                break;
            }
        }
    }
    return const_cast<GameDataSet *>(options.pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
        ->GetCivilizationsOf(packages, (options.pointer->mMultiPlayerKind == 0 ? ref_ptr<LimitedCivPool>()
                                                                        : options.pointer->mrefLimitedCivPool)
                                           .pointer);
}

// 0x75f380
// 0.915, layout only (one attempt: the inner index declared
// before its loop): the same reads, tests and stores; the executable keeps
// the outer entry's offset and the inner start in other slots and registers.
void LaunchLevel::resolveSharedPlaces()
{
    for (unsigned int i = 0; i < m_playerCount.m_value - 1; i++) {
        ScenarioPlayerIndexNoGaia place = m_options.pointer->mPlayerInfo[i].mScenarioPlayerIndex;
        if (!m_players[i].m_sharesPlace && m_players[i].m_humanity == 2) {
            for (unsigned int j = i + 1; j < m_playerCount.m_value; j++) {
                if (m_options.pointer->mPlayerInfo[j].mScenarioPlayerIndex.m_value == place.m_value
                    && m_players[j].m_humanity == 2)
                    m_players[j].m_sharesPlace = true;
            }
        }
    }
    m_placesResolved = true;
}

// 0x75f440
// Exact with the flag set before the erase (0.921 after it).
bool LaunchLevel::removeCivilization(std::vector<int> *civilizations, int civilization)
{
    bool removed = false;
    for (std::vector<int>::iterator i = civilizations->begin(); i != civilizations->end(); ++i) {
        if (*i == civilization) {
            removed = true;
            civilizations->erase(i);
            break;
        }
    }
    return removed;
}

// 0x75f490
void LaunchLevel::resetForCalculations()
{
    if (m_players != NULL) {
        delete[] m_players;
        m_players = new LaunchLevelPlayer[m_playerCount.m_value];
    }
    for (unsigned int i = 0; i < m_playerCount.m_value; i++)
        m_players[i].m_humanity = 1;
    m_maxPoolSize = 0x20;
    m_placesResolved = false;
    m_teamsResolved = false;
    m_reserved.clear();
    m_poolSizes.clear();
    m_calculate = false;
}

// 0x75f5a0
// 0.919, the logged values passed as temporaries (`+name`, `+poolSize`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The limit's flag is a one-byte
// array (lever s), under the cookie as the executable keeps it. The
// phases' tests,
// calls and logs follow the executable's; it keeps the slot's number
// (i + 1) as its counter in a register and lays out the frame otherwise
// (0x48 bytes against 0x54; layout only).
void LaunchLevel::resolveCivilizations()
{
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "  Performing logic to calculate random civs..."); // :852
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "    Phase 1 (Gather Info):"); // :853
    for (unsigned long i = 0; i < m_playerCount.m_value; i++) {
        LaunchLevelPlayer &player = m_players[i];
        bool limited[1];
        limited[0] = false;
        player.m_mode = m_options.pointer->mPlayerInfo[i].mCivilizationChoice.getMode()->m_id;
        player.m_civilization = -1;
        if (player.m_mode == 1 || player.m_mode == 3) {
            std::vector<ref_ptr<Civilization>> civilizations = getPlayableCivilizations(m_comm, m_options, ScenarioPlayerIndexNoGaia(i), limited);
            unsigned int count = 0;
            limited[0] = false;
            for (std::vector<ref_ptr<Civilization>>::iterator c = civilizations.begin(); c != civilizations.end(); ++c) {
                if (count >= m_maxPoolSize) {
                    limited[0] = true;
                    break;
                }
                player.m_pool.push_back(c->pointer->m_id);
                count++;
            }
            unsigned int poolSize = player.m_pool.size();
            m_poolSizes.insert(poolSize);
            if (g_syncLogger->FUN_0076bc60(0)) {
                const char *limit = limited[0] ? " UNITTESTLIMIT" : "";
                const char *list = civilizationsText(player.m_pool).cString();
                const char *kind = player.m_mode == 1 ? "Random" : "Mirror";
                unsigned long slot = i + 1;
                g_syncLogger->FUN_0075cb20(__FILE__, __LINE__, 0, "      Slot%u: %s of (%s) - poolSize(%u)%s", slot, // :885
                                           kind, list, +poolSize, limit);
            }
        } else {
            player.m_explicit = true;
            if (player.m_mode == 0 || player.m_mode == -1) {
                player.m_mode = 0;
                player.m_civilization = m_options.pointer->mPlayerInfo[i].mCivilizationChoice.getCivilization()->m_id;
                if (g_syncLogger->FUN_0076bc60(0)) {
                    const char *name = g_civilizations.Find(player.m_civilization)->getName();
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0075c950(__FILE__, __LINE__, 0, "      Slot%u: %s via explicit choice.", slot, // :896
                                               +name);
                }
            } else if (player.m_mode == 2) {
                if (g_syncLogger->FUN_0076bc60(0)) {
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "      Slot%u: Spectator via explicit choice.", // :900
                                               slot);
                }
            } else if (g_syncLogger->FUN_0076bc60(0)) {
                unsigned long slot = i + 1;
                g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "      Slot%u: ERROR: UNKNOWN and UNHANDLED choice.", // :905
                                           slot);
            }
        }
    }

    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, // :916
                                   "    Phase 2 (Assign random civs as uniquely as possible):");
    assignRandomCivilizations();

    if (m_maxPoolSize != 0) {
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "    Phase 3 (Resolve mirror civs):"); // :932
        bool none = true;
        for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
            LaunchLevelPlayer &player = m_players[i];
            if ((player.m_humanity == 4 || player.m_humanity == 2) && player.m_mode == 3 && player.m_civilization == -1) {
                bool fallback = false;
                player.m_civilization = mirrorCivilization(player.m_team, player.m_pool, &fallback);
                if (fallback)
                    player.m_mode = 1;
                if (player.m_civilization == -1)
                    none = false;
            }
        }
        if (!none && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "      No mirror civs"); // :1049
    }
}

// 0x75fb10
// 0.917, the logged values passed as temporaries (`+count`, `+name`, `+text`, `+lowest`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The tests, the random number and
// the dealing follow the
// executable's; it makes one call of the log for the two "Available
// choices" lines (the compiler merged their tails), calls the
// civilization's getName out of line (0x707ec0; so does this build)
// and lays out the frame otherwise. The first two skips' numbers are
// passed to Find as temporaries (`+player.m_civilization`, lever cc), as the
// executable copies them; the third site, written so, drops. The browser's unordered_map visits the dealt civilizations in
// another order than the executable's, which changes which of the least
// dealt ones a player may get, not how many.
void LaunchLevel::assignRandomCivilization(ScenarioPlayerIndexNoGaia index)
{
    LaunchLevelPlayer &player = m_players[index.m_value];
    if (player.m_mode == 0) {
        if (g_syncLogger->FUN_0076bc60(0)) {
            const char *name = g_civilizations.Find(+player.m_civilization)->getName();
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0075c950(__FILE__, __LINE__, 0, "        Slot%u: Skipping because explicitly %s.", slot, // :542
                                       name);
        }
    } else if (player.m_mode == 2) {
        if (g_syncLogger->FUN_0076bc60(0)) {
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "        Slot%u: Skipping because explicitly Spectator.", // :547
                                       slot);
        }
    } else if (player.m_mode == 3) {
        if (g_syncLogger->FUN_0076bc60(0)) {
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "        Slot%u: Skipping because explicitly Mirror", // :552
                                       slot);
        }
    } else if (player.m_mode == 1 && player.m_civilization != -1) {
        if (g_syncLogger->FUN_0076bc60(0)) {
            const char *name = g_civilizations.Find(+player.m_civilization)->getName();
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0075c950(__FILE__, __LINE__, 0, // :557
                                       "        Slot%u: Skipping because already randomly resolved to %s", slot,
                                       name);
        }
    } else if (player.m_humanity != 2 && player.m_humanity != 4) {
        if (g_syncLogger->FUN_0076bc60(0)) {
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0075cfa0(__FILE__, __LINE__, 0, "        Slot%u: Skipping due to humanity %s", slot, // :562
                                       MultiPlayerQuickMatchOptions::getHumanityText(player.m_humanity));
        }
    } else {
        player.m_choices = player.m_pool;
        if (g_syncLogger->FUN_0076bc60(0)) {
            unsigned long slot = index.m_value + 1;
            g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "        Slot%u:", slot); // :568
        }
        if (g_syncLogger->FUN_0076bc60(0)) {
            const char *text = civilizationsText(player.m_pool).cString();
            g_syncLogger->FUN_005ae1a0(__FILE__, __LINE__, 0, "          Potential choices( %s )", text); // :569
        }
        if (g_syncLogger->FUN_0076bc60(0)) {
            const char *text = reservedCivilizationsText(m_reserved).cString();
            g_syncLogger->FUN_005ae1a0(__FILE__, __LINE__, 0, "          ReservedCivs( %s )", text); // :570
        }

        unsigned int lowest = 0xffffffff;
        for (std::unordered_map<int, unsigned int>::iterator i = m_reserved.begin(); i != m_reserved.end(); ++i) {
            if (i->second <= lowest)
                lowest = i->second;
            std::vector<int>::iterator taken = std::find(player.m_choices.begin(), player.m_choices.end(), i->first);
            if (taken != player.m_choices.end())
                player.m_choices.erase(taken);
        }

        unsigned int count = player.m_choices.size();
        bool logging = g_syncLogger->FUN_0076bc60(0);
        if (count == 0) {
            if (logging)
                g_syncLogger->FUN_0053d540(
                    __FILE__, __LINE__, 0, // :590
                    "          Available choices( EMPTY ) -- add civs with lowest number reserved of %u:",
                    +lowest);
            for (std::unordered_map<int, unsigned int>::iterator i = m_reserved.begin(); i != m_reserved.end(); ++i) {
                int civilization = i->first;
                if (i->second == lowest)
                    player.m_choices.push_back(civilization);
            }
            count = player.m_choices.size();
            if (g_syncLogger->FUN_0076bc60(0)) {
                const char *text = civilizationsText(player.m_choices).cString();
                g_syncLogger->FUN_005ae1a0(__FILE__, __LINE__, 0, "          New available choices( %s )", // :607
                                           text);
            }
        } else if (logging) {
            const char *text = civilizationsText(player.m_choices).cString();
            g_syncLogger->FUN_005ae1a0(__FILE__, __LINE__, 0, "          Available choices( %s )", +text); // :611
        }

        if (count == 0) {
            if (m_maxPoolSize == 0 && g_syncLogger->FUN_0076bc60(0))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, // :619
                                           "          ***Due to unit tests setting max civs to 0, nothing can be "
                                           "chosen, so aborting now.");
        } else {
            int random = debug_rand(__FILE__, __LINE__); // :627
            int choice = random % (int)count;
            player.m_civilization = player.m_choices[choice];
            if (g_syncLogger->FUN_0076bc60(0)) {
                const char *name = g_civilizations.Find(player.m_civilization)->getName();
                g_syncLogger->FUN_0075d170(__FILE__, __LINE__, 0, // :630
                                           "          Randomly chose %s [rand(%d)%%numChoices(%u) = choice(%d)]", +name,
                                           random, +count, choice);
            }
            if (m_reserved.find(player.m_civilization) == m_reserved.end())
                m_reserved[player.m_civilization] = 1;
            else
                m_reserved[player.m_civilization] = m_reserved[player.m_civilization] + 1;
        }
    }
}

// 0x760160
// 0.880 with the set's end read once (lever eg; nothing in
// the loop changes the pool sizes). The logged values
// passed as temporaries (`+mine`): a named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The tests, calls and logs follow
// the executable's; it calls the
// set's iterator increment out of line (std::_Tree_unchecked_const_iterator's
// operator++, an unchecked iterator, as an algorithm of the library would
// use), and lays out the frame otherwise. That increment
// declared extern (LIBRARY_INSTANCE of the set's const_iterator::_Mybase's
// operator++) raises this to 0.918 but drops ~LaunchLevel (from 0.971 to
// 0.895: it expands it): not kept.
void LaunchLevel::assignRandomCivilizations()
{
    for (std::set<unsigned int>::const_iterator size = m_poolSizes.begin(), sizeEnd = m_poolSizes.end();
         size != sizeEnd; ++size) {
        unsigned int poolSize = *size;
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053d540(__FILE__, __LINE__, 0, "      Processing pool size %u:", poolSize); // :650
        for (unsigned long i = 0; i < m_playerCount.m_value; i++) {
            LaunchLevelPlayer &player = m_players[i];
            unsigned int mine = player.m_pool.size();
            if (mine == poolSize && player.m_mode == 0) {
                if (g_syncLogger->FUN_0076bc60(0)) {
                    const char *name = g_civilizations.Find(player.m_civilization)->getName();
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0075c950(__FILE__, __LINE__, 0, "        Slot%u: Skipping because explicitly %s.", // :659
                                               slot, name);
                }
            } else if (mine == poolSize && player.m_mode == 2) {
                if (g_syncLogger->FUN_0076bc60(0)) {
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, // :664
                                               "        Slot%u: Skipping because explicitly Spectator.", slot);
                }
            } else if (mine == poolSize && player.m_mode == 3) {
                if (g_syncLogger->FUN_0076bc60(0)) {
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 0, "        Slot%u: Skipping because explicitly Mirror", // :669
                                               slot);
                }
            } else if (player.m_humanity != 2 && player.m_humanity != 4) {
                if (g_syncLogger->FUN_0076bc60(0)) {
                    unsigned long slot = i + 1;
                    g_syncLogger->FUN_0075cfa0(__FILE__, __LINE__, 0, "        Slot%u: Skipping due to humanity %s", slot, // :675
                                               MultiPlayerQuickMatchOptions::getHumanityText(player.m_humanity));
                }
            } else if (mine == poolSize) {
                assignRandomCivilization(ScenarioPlayerIndexNoGaia(i));
            } else if (g_syncLogger->FUN_0076bc60(0)) {
                unsigned long slot = i + 1;
                g_syncLogger->FUN_005785d0(
                    __FILE__, __LINE__, 0, "        Slot%u: Skipping because myPoolSize(%u) not equal to poolSize(%u).", // :680
                    slot, +mine, poolSize);
            }
        }
    }
}

// 0x760420
// 0.826: the tests, the random numbers (their order and lines) and the
// dealing follow the executable's; the difference is the frame: the
// executable fills the order from a 16-byte constant of -1s, keeps the
// teams' sizes and its counters in other slots and reads the count of
// players from the member at each step. The order as a
// std::array filled (0.758) or declared before the sizes (0.826) does not
// give the constant's copy. The sizes as std::array (with
// `= {}` or fill), the order filled by assignments: 0.826 or lower; the
// executable keeps the order next to the cookie and the sizes below it, this
// build the other way round; ifflip finds nothing. Layout only.
void LaunchLevel::resolveTeams()
{
    for (unsigned int i = 0; i < m_playerCount.m_value; i++)
        m_players[i].m_team = m_options.pointer->mPlayerInfo[i].getTeam();

    if (hasRandomTeam()) {
        unsigned int count = m_playerCount.m_value;
        int teamSizes[7] = {};
        int placed = 0;
        int tied = 0;
        for (unsigned int i = 0; i < count; i++) {
            LaunchLevelPlayer &player = m_players[i];
            if (!player.m_sharesPlace && (player.m_humanity == 2 || player.m_humanity == 4)) {
                teamSizes[player.m_team]++;
                placed++;
            }
        }
        unsigned int order[8] = {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
                                 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff};
        int teams = 0;
        for (int team = 2; team < 6; team++) {
            if (teamSizes[team] > 0)
                teams++;
        }

        unsigned int start = debug_rand(__FILE__, __LINE__) * count / 0x7fff; // :376
        for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
            order[i] = i + start;
            if (order[i] >= m_playerCount.m_value)
                order[i] = start - m_playerCount.m_value + i;
        }
        for (int swaps = 10; swaps != 0; swaps--) {
            unsigned int a = debug_rand(__FILE__, __LINE__) * m_playerCount.m_value / 0x7fff; // :389
            unsigned int b = debug_rand(__FILE__, __LINE__) * m_playerCount.m_value / 0x7fff; // :390
            unsigned int swapped = order[a];
            order[a] = order[b];
            order[b] = swapped;
        }

        for (unsigned int i = 0; i < m_playerCount.m_value; i++) {
            LaunchLevelPlayer &player = m_players[order[i]];
            if (player.m_team != 6 || player.m_sharesPlace || (player.m_humanity != 4 && player.m_humanity != 2))
                continue;
            if (placed < 4) {
                player.m_team = 1;
            } else if (teams < 2) {
                for (int team = 2; team < 6; team++) {
                    if (teamSizes[team] == 0) {
                        teamSizes[team] = 1;
                        teams++;
                        player.m_team = team;
                        break;
                    }
                }
            } else {
                int smallest = 10;
                for (int team = 2; team < 6; team++) {
                    if (teamSizes[team] > 0 && teamSizes[team] < smallest) {
                        tied = 1;
                        smallest = teamSizes[team];
                    } else if (teamSizes[team] == smallest) {
                        tied++;
                    }
                }
                int pick = debug_rand(__FILE__, __LINE__) * tied / 0x7fff; // :458
                for (int team = 2; team < 6; team++) {
                    if (teamSizes[team] == smallest) {
                        if (pick == 0) {
                            teamSizes[team]++;
                            player.m_team = team;
                            break;
                        }
                        pick--;
                    }
                }
            }
        }
    }

    for (unsigned int i = 0; i < m_playerCount.m_value - 1; i++) {
        GameOptionsPlayer &first = m_options.pointer->mPlayerInfo[i];
        ScenarioPlayerIndexNoGaia place = first.mScenarioPlayerIndex;
        if (!m_players[i].m_sharesPlace && m_players[i].m_humanity == 2) {
            for (unsigned int j = i + 1; j < m_playerCount.m_value; j++) {
                GameOptionsPlayer &other = m_options.pointer->mPlayerInfo[j];
                if (other.mScenarioPlayerIndex.m_value == place.m_value && m_players[j].m_humanity == 2) {
                    other.setTeam(first.getTeam());
                    m_players[j].m_team = m_players[i].m_team;
                }
            }
        }
    }
    for (unsigned int i = 0; i < m_playerCount.m_value; i++)
        m_options.pointer->mPlayerInfo[i].mResolvedTeam = m_players[i].m_team;
    m_teamsResolved = true;
}

// 0x43a3d0 (folded with the game's other empty functions of one argument)
void LaunchLevel::shuffleScenarioPlaces(ScenarioPlayerIndexNoGaia count)
{
}
