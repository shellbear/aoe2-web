// scenarioserver.h: what serves a game the scenario it plays
// (ScenarioServer, by RTTI, a RefCounted): the file the scenario was read
// from and the scenario. The game options hold one at +0x430 (the Definitive
// Edition's ref_ptr<ScenarioServer>). Partly reconstructed: the getter of the
// scenario (scenarioserver.cpp).
//
// Original path: not known; game/campaign/scenarioserver.h is provisional
// (its constructor, 0x55b990, and its deleting destructor, 0x55bde0, lie
// among the campaigns' code). The class names are from RTTI; the member and
// method names are ours.

#pragma once

#include <stddef.h>

#include <unordered_map>

#include "engine/core/hashmap.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "game/campaign/tribescenario.h"
#include "game/filetypes/scenario/scenariofileheader.h"

// Not reconstructed yet.

class DlcCampaignScenario;

// Defined in game/campaign/scenarioserver.cpp.

class Campaign;
class Difficulty;
class GameOptions;
class RgeFile;

class ScenarioServer : public RefCounted {
public:
    // 0x55b990: the scenario read from a part of a file (the whole file, for
    // a file of its own; a part of its campaign's). The failure, if any, goes
    // into `result`.
    ScenarioServer(Result &result, Campaign *campaign, int index, FilePath path, int offset, unsigned int size,
                   String extension);
    // 0x55be10: the options of a game of its scenario, at a difficulty, the
    // server in them: a campaign's is the mode 5 when the campaign belongs to
    // a package, 4 when it is a file of the player's, else 3, a scenario of
    // its own; then the options' file is the server's but in the mode 5.
    ref_ptr<GameOptions> createGameOptions(const ref_ptr<const Difficulty> &difficulty, bool recordGame);
    // The scenario it serves (0x5985b0).
    ref_ptr<TribeScenario> getScenario();
    // The content its scenario's header gives, a counted copy. Inline (the
    // scenario editor's 0x67c150 expands it); defined where DlcOptions is
    // complete, in game/ui/scenarioeditorscreen1.cpp, its one user.
    inline ref_ptr<const DlcOptions> getDlcOptions();
    // 0x55bf40: what its campaign's owner holds of its index, none without
    // an owner. The players' names of a scenario's places are the scenario's
    // only when it gives none. Its rules (game/dlc/dlccampaign.h): its
    // flags, texts and AI values, and through its campaign
    // (DlcCampaignScenario::m_campaign) and the campaign's group
    // (DlcCampaign::m_group) theirs: the world's new game asks whether ten
    // kinds of objects keep their +0x30 flag (the scenario's flag 0), a
    // building's slots 40 and 61 whether a person's houses are shown to the
    // computer players (the group's flag 1), a unit's training whether the
    // computer players' handicap by difficulty is kept for the two hardest
    // levels (the group's flag 0), the end of a mission whether it counts
    // for achievements (the campaign's flag 1).
    ref_ptr<DlcCampaignScenario> getDlcCampaignScenario();
    // 0x55c080: its entry in its campaign's file, none without a campaign
    // (the world's save asks whether there is one before it writes +0x34 as
    // the scenario's index).
    ref_ptr<RefCounted> getCampaignScenario();
    // 0x55c0f0: reads its file's part: the version, the header (plain), then
    // through the compressor the object's number and the scenario. `outFile`,
    // when given, gets the file, ready to read what comes after.
    Result read(ref_ptr<RgeFile> *outFile);
    // 0x55c020: the file, ready to read what comes after the scenario
    // object (the Definitive Edition's getFilePositionedAfterScenarioObject).
    // The file goes through a one-pointer class taken by value: its one
    // caller (BaseWorld::loadScenario, 0x72fcc0) builds it on the stack.
    struct FileDestination {
        FileDestination(ref_ptr<RgeFile> *file) : file(file) {}
        ref_ptr<RgeFile> *file;
    };
    Result getFilePositionedAfterScenarioObject(FileDestination destination);

    UniqueFile m_file;                  // +0x8, the file the scenario was read from
    int m_offset;                       // +0x1c, where its part of the file starts
    unsigned int m_size;                // +0x20
    String m_extension;                 // +0x24, the file's type (of its own name in a campaign)
    ref_ptr<Campaign> m_campaign;       // +0x30
    int m_index;                       // +0x34, the scenario's index (the world's save)
    int m_version;                      // +0x38, "& mVersion"
    ref_ptr<TribeScenario> m_scenario;  // +0x3c
    ScenarioFileHeader m_header;        // +0x40, stays empty: the read has one of its own
    int m_objectId;                     // +0x5c, "& mObjectId"
    ref_ptr<const DlcOptions> m_dlcOptions; // +0x60, the scenario's, from its header
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioServer, m_file) == 0x8, "");
static_assert(offsetof(ScenarioServer, m_offset) == 0x1c, "");
static_assert(offsetof(ScenarioServer, m_extension) == 0x24, "");
static_assert(offsetof(ScenarioServer, m_campaign) == 0x30, "");
static_assert(offsetof(ScenarioServer, m_scenario) == 0x3c, "");
static_assert(offsetof(ScenarioServer, m_header) == 0x40, "");
static_assert(offsetof(ScenarioServer, m_dlcOptions) == 0x60, "");
static_assert(sizeof(ScenarioServer) == 0x64, "");
#endif
