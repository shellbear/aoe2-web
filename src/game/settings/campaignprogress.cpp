// campaignprogress.cpp: the player's progress in the campaigns
// (CampaignProgress and the profile's tree of them, CampaignProgressList, declared in
// game/settings/playerprofile.h). Partly reconstructed: the writing of the
// tree, which saving the profiles reaches.
//
// Original path: not known; game/settings/campaignprogress.cpp is
// provisional, after the class. The file runs from about 0x604d90 (the
// constructor that reads a progress) to 0x606d00 (the texts of its checks
// name "mScenarioProgress", "mCampaignProgress", "mStatus"). Its data: the
// marker written behind each progress (0x9cc654).
//
// Written besides: what the campaigns' screens ask (0x605420,
// 0x605940, 0x605ae0, 0x605c10, 0x6062b0). The tree's Find and Insert
// (0x605600, 0x605760) come from IntrusiveTree.
//
// Not reconstructed yet (the run does not reach them): the file's other
// functions, but for those below.

#include "game/settings/playerprofile.h"

#include "game/campaign/campaign.h"

#include "engine/core/commandline.h"

// 0x41ded0 (static initialiser 349)
// The file's options (the category at 0xaf2810): REVEALSCENARIOS, a second
// option of that word (the mission screen's is another,
// game/ui/retailcampaignscenarioselectionscreen.cpp), which 0x605ae0 reads.
static CommandLineCategory s_commandLineOptions("CampaignProgressList");   // 0xaf2810
// 0x41df90 (static initialiser 350)
static FlagCommandLineHandler s_revealScenarios(&s_commandLineOptions, "REVEALSCENARIOS", "???");   // 0xaf2850

#include <string.h>

#include "engine/result.h"
#include "engine/serialize/serializestream.h"
#include "engine/serialize/streamserializer.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// Defined in game/campaign/campaign.cpp (0x5491b0): 255 bytes written as
// they are.
template <>
Result SWrite<char[0xff]>(const char *file, int line, const char *expression, Stream *stream,
                          const char (*value)[0xff]);

// Defined here.

// 0x564020: a bool kept as an int (its body lies among TribeScenario's code).
static Result readBoolAsInt(const char *file, int line, const char *expression, Stream *stream, bool *value)
{
    int stored;
    Result read = SRead(file, line, expression, stream, &stored);
    if (read.failure)
        return read;
    read.inspected = true;
    *value = stored != 0;
    return Result("", 0);
}

// The marker written behind each progress (0x9cc654).
static const int s_expectedMarkerValue = 123456;

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x604c90
// A signed byte's writer (engine/strings/strings.h's template), first
// needed here (the master players' type and the options' colour table call
// it too). 0.843: the same copy, write and checks; the executable's
// instance keeps the result in a temporary of its own with two more unwind
// states than the shared template makes (char's, 0x432230, 0.941).
template
Result SWrite<signed char>(const char *file, int line, const char *expression, Stream *stream,
                           const signed char *value);

// 0x604b50
Result readExpectedMarker(const char *file, int line, const char *expression, Stream *pS, int expected)
{
    int markerValue;
    Result read = SRead(file, line, expression, pS, &markerValue);
    if (read.failure)
        return read;
    read.inspected = true;
    if (markerValue != expected)
        return Result(file, line, "Bad Marker");
    return Result("", 0);
}

// 0x604d90
// The count's bound is `> 1000`, the
// executable's constant; the name's buffer is not zeroed and +0x14 is not set
// before the reading, as in the executable. The executable copies the
// name's read's result into a second temporary (Result's copy kept out of
// line, 0x430920, with two flags for which temporaries are alive) before
// assigning it: PassOn gives that copy (PassOnReference
// does not); the executable also clears that temporary
// first and calls the assignment out of line, and its frame is 0xc bytes
// larger. The reads, their order and the stores match. Layout only.
// 0.867 with mFirstTime read straight into +0x14 as the executable
// does (argsrcscan: it passes &this->m_firstTime), where a local was read and
// copied in: a failed read leaves +0x14 as it was, as in the
// executable, where a copy would store false. `completed` declared at the
// top changes nothing with this.
// An error stops the reading and is kept in `result`. The names of the
// campaigns changed with the options' version 1004: the old ones are given
// the new (each test on the name it has by then).
CampaignProgress::CampaignProgress(Result &result, Stream *pS, float optionsVersion)
{
    char name[0x100];
    result = PassOn(pS->Read(name, 0xff));
    if (result.failure)
        return;
    result.inspected = true;
    m_campaignName = name;
    int currentScenarioIndex = 0;
    result = SRead("", 0, "& currentScenarioIndex", pS, &currentScenarioIndex);
    if (result.failure)
        return;
    result.inspected = true;
    unsigned int numScenarios = 0;
    result = SRead("", 0, "& numScenarios", pS, &numScenarios);
    if (result.failure)
        return;
    result.inspected = true;
    int lastScenarioIndex = 0;
    result = SRead("", 0, "& lastScenarioIndex", pS, &lastScenarioIndex);
    if (result.failure)
        return;
    result.inspected = true;
    result = readBoolAsInt("", 0, "& mFirstTime", pS, &m_firstTime);
    if (result.failure)
        return;
    result.inspected = true;
    bool completed = false;
    result = readBoolAsInt("", 0, "& completed", pS, &completed);
    if (result.failure)
        return;
    result.inspected = true;
    if (numScenarios > 1000) {
        result = Result("", 0, "Too many scenarios");
        return;
    }
    ensureScenarios(numScenarios);
    for (unsigned int i = 0; i < numScenarios; i++) {
        result = m_scenarios[i].pointer->read(pS);
        if (result.failure)
            return;
        result.inspected = true;
    }
    if (optionsVersion < 1004.0f) {
        if (m_campaignName == "berber")
            m_campaignName = "Tariq ibn Ziyad";
        if (m_campaignName == "ethiopian")
            m_campaignName = "yodit";
        if (m_campaignName == "malian")
            m_campaignName = "acam2";
        if (m_campaignName == "portuguese")
            m_campaignName = "portuguese";
        if (m_campaignName == "fcam1")
            m_campaignName = "Alaric";
        if (m_campaignName == "fcam2")
            m_campaignName = "Dracula";
        if (m_campaignName == "fcam3")
            m_campaignName = "Bari";
        if (m_campaignName == "fcam4")
            m_campaignName = "Sforza";
        if (m_campaignName == "fcam5")
            m_campaignName = "El_Dorado";
        if (m_campaignName == "fcam6")
            m_campaignName = "Prithviraj";
        if (m_campaignName == "fcam7")
            m_campaignName = "fcam7";
    }
}

// 0x605c30
Result CampaignProgressList::read(Stream *pS, float version, float optionsVersion)
{
    unsigned int numCampaignInfos = 0;
    RESULT_CHECK(SRead("", 0, "& numCampaignInfos", pS, &numCampaignInfos));
    for (unsigned int i = 0; i < numCampaignInfos; i++) {
        Result read;
        ref_ptr<CampaignProgress> progress = new CampaignProgress(read, pS, optionsVersion);
        RESULT_CHECK(read);
        m_campaignProgress.Insert(progress.pointer);
        if (version >= 1.15f)
            RESULT_CHECK(readExpectedMarker("", 0, "expectedMarkerValue", pS, 123456));
    }
    return Result("", 0);
}

// 0x606100
// A byte: 0 is not begun; 1 or 2 begun or won (they count the same). The
// error text gives the status as it was, not the byte, as the executable does.
Result ScenarioProgress::read(Stream *pS)
{
    char value;
    RESULT_CHECK(SRead("", 0, "& value", pS, &value));
    if (value == 0)
        m_status = 0;
    else if (value == 1 || value == 2)
        m_status = 1;
    else
        return Result(0, "", 0, "invalid scneario progress value: %d", m_status);
    return Result("", 0);
}

// 0x606390
// 0.967 with the file's successes written
// `Result("", 0)` as the executable's are (docs/levers.md).
// The numbers the reading drops are 0 here; the size comes between them.
// The name is copied by CopyText and written by
// campaign.cpp's 255-byte writer, the first-time flag a bool written as an
// int, as the executable's calls are: the executable swaps this and the
// stream's frame slots and calls the success's constructor out of line
// (0x4327c0; the compiler's inlining, rule 52). Layout only.
Result CampaignProgress::write(Stream *pS)
{
    char name[0xff];
    CopyText(name, m_campaignName.cString());
    RESULT_CHECK(SWrite<char[0xff]>("", 0, "campaignName", pS, &name));
    int zero = 0;
    RESULT_CHECK(SWrite("", 0, "0", pS, &zero));
    int size = m_scenarios.size();
    RESULT_CHECK(SWrite("", 0, "mScenarioProgress.size()", pS, &size));
    zero = 0;
    RESULT_CHECK(SWrite("", 0, "0", pS, &zero));
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "mFirstTime", pS, &m_firstTime));
    int notCompleted = 0;
    RESULT_CHECK(SWrite("", 0, "false", pS, &notCompleted));
    for (unsigned int i = 0; i < m_scenarios.size(); i++)
        RESULT_CHECK(m_scenarios[i].pointer->write(pS));
    return Result("", 0);
}

// 0x606830
// The mission is a CampaignScenario (the server's 0x55c080).
void CampaignProgressList::markMissionWon(RefCounted *mission)
{
    CampaignScenario *scenario = reinterpret_cast<CampaignScenario *>(mission);
    getProgress(scenario->m_campaign)->scenarioAt(scenario->m_index)->m_status = 1;
}

// 0x606860
Result CampaignProgressList::write(Stream *pS)
{
    unsigned int count = m_campaignProgress.Count();
    RESULT_CHECK(SWrite("", 0, "mCampaignProgress.Count()", pS, &count));
    for (CampaignProgress *progress = m_campaignProgress.GetFirst(); progress != NULL; progress = m_campaignProgress.GetNext(progress)) {
        RESULT_CHECK(progress->write(pS));
        RESULT_CHECK(SWrite("", 0, "expectedMarkerValue", pS, &s_expectedMarkerValue));
    }
    return Result("", 0);
}

// 0x606b90
// The status as a byte: its first byte, written through its address as the
// executable does (exact so; 0.899 with a char copy), by the signed
// byte's writer (0x604c90) as the executable's call is.
Result ScenarioProgress::write(Stream *pS)
{
    RESULT_CHECK(SWrite("", 0, "mStatus", pS, reinterpret_cast<signed char *>(&m_status)));
    return Result("", 0);
}

// 0x605420
CampaignProgress::CampaignProgress(String name, int scenarioCount) : m_campaignName(name), m_firstTime(0)
{
    ensureScenarios(scenarioCount);
}

// The campaign's name by value: Campaign::getName expanded, as the
// executable does here (its flag on the temporary; 0.862 with a String
// built in place, 0.973 so).
static __forceinline String campaignName(const Campaign *campaign)
{
    return campaign->m_name;
}

// 0x605940
CampaignProgress *CampaignProgressList::getProgress(Campaign *campaign)
{
    CampaignProgress *progress = m_campaignProgress.Find(campaignName(campaign));
    if (progress == NULL) {
        progress = new CampaignProgress(campaign->m_name, campaign->m_scenarios.size());
        m_campaignProgress.Insert(progress);
    } else {
        progress->ensureScenarios(campaign->m_scenarios.size());
    }
    return progress;
}

// 0x605ae0
unsigned int CampaignProgress::unlockedScenarios()
{
    if (s_revealScenarios.m_set)
        return m_scenarios.size();
    unsigned int count = m_scenarios.size();
    unsigned int i = 0;
    while (i < count) {
        i++;
        if (m_scenarios[i - 1].pointer->m_status == 0)
            return i;
    }
    return count;
}

// 0x605b20
ScenarioProgress *CampaignProgress::scenarioAt(int index)
{
    return m_scenarios[index].pointer;
}

// 0x605b30
// The executable calls the tree's Find through a jump of its own (0x605730,
// a copy of a member that only jumps to 0x605600).
bool CampaignProgressList::hasProgress(Campaign *campaign)
{
    return m_campaignProgress.Find(campaignName(campaign)) != NULL;
}

// 0x605be0
bool CampaignProgress::isCompleted()
{
    for (unsigned int i = 0; i < m_scenarios.size(); i++) {
        if (m_scenarios[i].pointer->m_status != 1)
            return false;
    }
    return true;
}

// 0x605c10
ScenarioProgress *CampaignProgress::getScenario(int index)
{
    ensureScenarios(index + 1);
    return m_scenarios[index].pointer;
}

// 0x6062b0
// Exact (lever en's kind: the members set by an inline
// constructor inside the new-expression keep the pointer's null test);
// each counted pointer is made in place, emplace_back of the new
// object, as the executable does: no temporary.
void CampaignProgress::ensureScenarios(unsigned int count)
{
    for (unsigned int i = m_scenarios.size(); i < count; i++) {
        m_scenarios.emplace_back(new ScenarioProgress(this, i));
    }
}

// 0x6054e0 (deleting)
KEPT_OUT_OF_LINE_CALLED(CampaignProgress::~CampaignProgress);

// 0x605560 (deleting)
KEPT_OUT_OF_LINE_CALLED(ScenarioProgress::~ScenarioProgress);
