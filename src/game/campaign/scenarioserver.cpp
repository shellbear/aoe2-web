// scenarioserver.cpp: what serves a game the scenario it plays
// (scenarioserver.h).
//
// Original path: not known (provisional). Its code runs from the constructor
// (0x55b990) to the read (0x55c0f0), behind the campaigns' files; the deleting
// destructor (0x55bde0) is the compiler's. The getter's code, 0x5985b0, lies
// among game/comm/commhandler/commplayer.cpp's methods: the linker kept one
// copy of the getters whose code is the same (a ref_ptr returned from +0x3c)
// and that one lies there.

#include "game/campaign/scenarioserver.h"

#include <utility>

#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/serialize/streamserializer.h"
#include "game/campaign/campaign.h"
#include "game/dlc/dlccampaign.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"

// A failed call fails the caller with its result; one that succeeded counts
// as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x55b990
ScenarioServer::ScenarioServer(Result &result, Campaign *campaign, int index, FilePath path, int offset,
                               unsigned int size, String extension)
    : m_offset(offset), m_size(size), m_extension(std::move(extension)), m_campaign(campaign), m_index(index),
      m_version(0), m_scenario(NULL), m_objectId(0), m_dlcOptions(NULL)
{
    unsigned int crc;
    result = path.getCrc32(&crc);
    if (!result.failure) {
        m_file = UniqueFile(path, crc);
        result = read(NULL);
    }
}

// The server's campaign as a temporary copy, as the executable reads it in
// createGameOptions (a getter returning by value, lever ii).
static __forceinline ref_ptr<Campaign> campaignOf(ScenarioServer *server)
{
    return server->m_campaign;
}

// 0x55be10
// 0.970 (the campaign a temporary held through the
// mode's test, in the executable's branch sense): the frame is four bytes
// larger (the server kept in a slot); layout only.
ref_ptr<GameOptions> ScenarioServer::createGameOptions(const ref_ptr<const Difficulty> &difficulty, bool recordGame)
{
    Campaign *campaign;
    int mode = (campaign = campaignOf(this).pointer) != NULL ? (campaign->m_owner != NULL) + 4 : 3;
    ref_ptr<GameOptions> options = m_scenario.pointer->createGameOptions(mode, difficulty, recordGame);
    options.pointer->setScenarioServer(ref_ptr<RefCounted>(this));
    if (mode != 5)
        options.pointer->mCustomScenarioOrCampaignFile = m_file;
    options.pointer->unk_0x78 = true;
    options.pointer->makeValid();
    options.pointer->unk_0x78 = false;
    return options;
}

// 0x55bf40
ref_ptr<DlcCampaignScenario> ScenarioServer::getDlcCampaignScenario()
{
    if (m_campaign.pointer == NULL)
        return ref_ptr<DlcCampaignScenario>();
    ref_ptr<DlcCampaign> owner = m_campaign.pointer->m_owner;
    if (owner.pointer == NULL)
        return ref_ptr<DlcCampaignScenario>();
    return ref_ptr<DlcCampaignScenario>(owner.pointer->m_scenarios[m_index].pointer);
}

// 0x55c020
// 0.889, frame only: the one call and its arguments are the executable's;
// it keeps the returned Result's address in a frame slot (8 bytes more)
// and pushes the arguments after storing it (`Result result = read(file);
// return result;` scores lower).
Result ScenarioServer::getFilePositionedAfterScenarioObject(FileDestination destination)
{
    return read(destination.file);
}

// 0x55c080
ref_ptr<RefCounted> ScenarioServer::getCampaignScenario()
{
    if (m_campaign.pointer == NULL)
        return ref_ptr<RefCounted>();
    return ref_ptr<RefCounted>(m_campaign.pointer->m_scenarios[m_index].pointer);
}

// 0x55c0f0
Result ScenarioServer::read(ref_ptr<RgeFile> *outFile)
{
    ref_ptr<RgeFile> file;
    RESULT_CHECK(RgeFile::openReadSubChunk(&file, m_file.m_filePath, m_offset, m_size));
    RgeStream stream(file, 1);
    ScenarioFileHeader header;
    RESULT_CHECK(SRead("", 0, "& mVersion", &stream, &m_version));
    RESULT_CHECK(header.read(&stream, m_extension));
    stream.m_mode = 0;
    RESULT_CHECK(SRead("", 0, "& mObjectId", &stream, &m_objectId));
    ref_ptr<TribeScenario> scenario(new TribeScenario(header.mrefDlcOptions));
    m_dlcOptions = header.mrefDlcOptions;
    RESULT_CHECK(scenario.pointer->load(&stream));
    m_scenario = scenario;
    if (outFile != NULL)
        *outFile = file;
    return Result("", 0);
}

// 0x5985b0
ref_ptr<TribeScenario> ScenarioServer::getScenario()
{
    return m_scenario;
}
