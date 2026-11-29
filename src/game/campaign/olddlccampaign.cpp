// olddlccampaign.cpp: the campaigns of The Age of Kings, The Conquerors and
// The Forgotten (olddlccampaign.h). Partly reconstructed: what
// GameVersionManager::setup reaches (the making of the groups, the campaigns
// and their scenarios, and the path of a campaign's file), and the group's
// three small virtual functions.
//
// Original path: not known; game/campaign/olddlccampaign.cpp is provisional.
// The file runs from 0x5591a0 to 0x55acc0: game/campaign/newdlccampaign.cpp
// ends in front of it with the instances of the reflection's templates for
// ScenarioInfo, and an instance of a standard library template
// (std::vector's insertion, 0x55acc0) starts the next file, of the scenario
// server's positions ("pos file"). The compiler emits a file's functions in
// the order of their decorated names: here the function templates (two
// instances, 0x5591a0, 0x5593a0), the constructors, the deleting
// destructors, then the members in the order of their names, which here are
// chosen to fit (createScreen, getLocalizedName, getTitle, getTooltip,
// makeCampaignPath).
//
// In it but written elsewhere:
//   0x5591a0   std::vector<ref_ptr<T>>::_Emplace_reallocate, which the
//              linker keeps for every T (game/dlc/dlccampaign.cpp's
//              DlcCampaignGroup calls it)
//   0x559920, 0x559980   the deleting destructors, which the compiler writes
// Written besides: the screens, the texts and the sequences' makers
// (0x5593a0 is std::make_shared's instance, for the scenario's slot 2).
// The makers of its steps lie
// in another file (0x550840, 0x550ed0, 0x551960; declared in moviesequenceitem.h
// and multimediashow.h).

#include "game/campaign/olddlccampaign.h"

#include <stddef.h>

#include <memory>
#include <unordered_map>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/resource/resourcemanager.h"
#include "engine/strings/stringtokenizer.h"
#include "engine/strings/strings.h"
#include "engine/ui/styledpanel.h"
#include "game/campaign/campaign.h"
#include "game/campaign/forgottenslideshow.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/campaign/multimediashow.h"
#include "game/campaign/newdlccampaign.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/slideshow.h"
#include "game/campaign/stopmusic.h"
#include "game/campaign/tribescenario.h"
#include "game/game.h"
#include "game/programmode/movieprogrammode.h"
#include "game/ui/retailcampaignscenarioselectionscreen.h"

// 0x5594a0
OldDlcCampaign::OldDlcCampaign(OldDlcCampaignGroup *group, int number, const char *achievement)
    : DlcCampaign(group, achievement)
{
    FatalOnFailure(init(number, group->makeCampaignPath(number)));
    for (int i = 0; i < m_campaign.pointer->m_scenarios.size(); i++) {
        ref_ptr<DlcCampaignScenario> scenario = new OldDlcCampaignScenario(this, i);
        m_scenarios.push_back(scenario);
    }
}

// 0x559670
OldDlcCampaignGroup::OldDlcCampaignGroup(DlcPackage *package, int id, FilePath folder, String prefix,
                                         String extension, LocalizedString screenTitle, LocalizedString title,
                                         LocalizedString tooltip, ui::Rect area, int positionsResourceBase, int textIdOffset,
                                         const char *achievement)
    : DlcCampaignGroup(package, id, achievement), m_area(area), m_positionsResourceBase(positionsResourceBase), m_textIdBase(textIdOffset),
      m_folder(static_cast<FilePath &&>(folder)), m_prefix(static_cast<String &&>(prefix)),
      m_extension(static_cast<String &&>(extension)),
      m_screenTitle(static_cast<LocalizedString &&>(screenTitle)), m_title(static_cast<LocalizedString &&>(title)),
      m_tooltip(static_cast<LocalizedString &&>(tooltip))
{
}

// 0x5598c0
OldDlcCampaignScenario::OldDlcCampaignScenario(OldDlcCampaign *campaign, int index)
    : DlcCampaignScenario(campaign, index)
{
}

// 0x55a4d0
const LocalizedString &OldDlcCampaignGroup::getTitle()
{
    return m_title;
}

// 0x55a4e0
const LocalizedString &OldDlcCampaignGroup::getTooltip()
{
    return m_tooltip;
}

// 0x55ab70
// "<folder>\<prefix><number><extension>".
FilePath OldDlcCampaignGroup::makeCampaignPath(unsigned int number)
{
    FilePath path(m_folder);
    path.setFileName(path.getFileName() + String("\\%s%d%s", m_prefix.cString(), number, m_extension.cString()));
    return path;
}

// 0x5470c0 (folded with other functions that return a success)
Result OldDlcCampaignGroup::load()
{
    return Result();
}

// 0x559a70
// Its make_shared<FilePath>(FilePath&&) is the library's instance (at
// 0x5593a0), not written.
// TODO(decomp): a FilePath of storage point 29 and no name; nothing is seen
// to read it.
std::shared_ptr<void> OldDlcCampaignScenario::createKeep()
{
    return std::shared_ptr<void>(std::make_shared<FilePath>(FilePath((StoragePoint)29, String())));
}

// 0x559ba0
ScreenPanel *OldDlcCampaign::createScreen()
{
    return new RetailCampaignScenarioSelectionScreen(ref_ptr<OldDlcCampaign>(this));
}

// 0x559c60
ScreenPanel *OldDlcCampaignGroup::createScreen()
{
    return new RetailCampaignSelectionScreen(ref_ptr<OldDlcCampaignGroup>(this));
}

// 0x559d20
LocalizedString OldDlcCampaignScenario::getNameText()
{
    int base = getParentCampaign()->getParentGroup()->m_textIdBase;
    return LocalizedString(base + 0x8853 + getParentCampaign()->m_number * 30 + m_index);
}

// 0x559dc0
LocalizedString OldDlcCampaign::getTooltipText()
{
    int base = getParentGroup()->m_textIdBase;
    return LocalizedString(base + 2 * (m_number * 15 + 0x4429));
}

// The text of a localized string: its text as it is, or the text of its
// number's key or of its key ("" for none); inline (as the campaign
// editor's, game/ui/campaigneditorscreen.cpp).
// TODO(decomp): the text of a temporary is returned, as the executable does.
static inline const char *localizedKeyText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// 0x559e50
const char *OldDlcCampaign::getLocalizedName()
{
    return localizedKeyText(getTooltipText());
}

// The scenario a server serves, a counted copy: ScenarioServer::getScenario
// expanded (the executable keeps its result's flag).
static __forceinline ref_ptr<TribeScenario> scenarioOf(ScenarioServer *server)
{
    return server->m_scenario;
}

// The same bytes as NewDlcCampaignScenario::getParentCampaign (0x556810)
// and NewDlcCampaign::getParentGroup (0x556820): the linker kept those.
OldDlcCampaign *OldDlcCampaignScenario::getParentCampaign()
{
    return campaignCast<OldDlcCampaign>(m_campaign);
}

OldDlcCampaignGroup *OldDlcCampaign::getParentGroup()
{
    return campaignCast<OldDlcCampaignGroup>(m_group);
}

// 0x559f00
// The scenario's movie, a slide show of the expansion's or the multimedia
// shows, each of what exists.
// Same 0.78 (the campaign's and group's getters called as the
// executable does and the scenario taken through scenarioOf): the
// calls, their arguments and the tests in order; the executable numbers
// its unwinding states one higher from the start (a state of the returned
// vector's this build's library does not make) and lays out the frame
// otherwise. Layout only.
std::vector<ref_ptr<SequenceItem> > OldDlcCampaignScenario::createIntroSequence()
{
    std::vector<ref_ptr<SequenceItem> > items;
    items.push_back(ref_ptr<SequenceItem>(new StopMusic()));
    ref_ptr<RefCounted> server;
    FatalOnFailure(getParentCampaign()->m_campaign.pointer->createScenarioServer(&server, m_index));
    String movie = scenarioOf(static_cast<ScenarioServer *>(server.pointer)).pointer->m_movie;
    if (MovieProgramMode::LocateMovie(movie.cString(), NULL))
        items.push_back(ref_ptr<SequenceItem>(new MovieSequenceItem(movie)));
    if (getParentCampaign()->getParentGroup()->m_flags.tryGet((DlcCampaignGroupFlag)2, NULL)) {
        items.push_back(ref_ptr<SequenceItem>(new ForgottenSlideShow(getParentCampaign()->m_number, m_index + 1, true)));
    } else {
        // The show of its own name is played only when it has one (0x55a290: the
        // map's lookup expanded); the campaign's is always.
        String intro;
        std::unordered_map<DlcCampaignScenarioText, String>::const_iterator found =
            m_texts.m_values.find((DlcCampaignScenarioText)0);
        if (found != m_texts.m_values.end()) {
            intro = found->second;
            ref_ptr<MultiMediaShow> named = createNamedMultiMediaShow(intro);
            items.push_back(ref_ptr<SequenceItem>(named.pointer));
        }
        items.push_back(createNumberedMultiMediaShow(this, true));
    }
    return items;
}

// 0x55a470
std::vector<ref_ptr<SequenceItem> > OldDlcCampaignScenario::createLoseSequence()
{
    return createEndSequence(false);
}

// 0x55a4f0
// Same 0.83 (the getters as 0x559f00): the calls and
// tests in order; the executable picks the movie's String by a branch
// where this build uses a cmov, and numbers its unwinding states one
// higher, as 0x559f00. Layout only.
std::vector<ref_ptr<SequenceItem> > OldDlcCampaignScenario::createEndSequence(bool won)
{
    std::vector<ref_ptr<SequenceItem> > items;
    // The game's own scenario's movie, not this one's.
    BaseScenario *scenario = g_game->world->m_scenario.pointer;
    String movie(won ? scenario->m_winMovie : scenario->m_lossMovie);
    if (MovieProgramMode::LocateMovie(movie.cString(), NULL))
        items.push_back(ref_ptr<SequenceItem>(new MovieSequenceItem(movie)));
    if (getParentCampaign()->getParentGroup()->m_flags.tryGet((DlcCampaignGroupFlag)2, NULL)) {
        if (won)
            items.push_back(ref_ptr<SequenceItem>(new ForgottenSlideShow(getParentCampaign()->m_number, m_index + 1, false)));
    } else if (won) {
        items.push_back(createNumberedMultiMediaShow(this, false));
    }
    return items;
}

// 0x55a7e0
int OldDlcCampaign::getPositionsResource()
{
    return getParentGroup()->m_positionsResourceBase + m_number;
}

// 0x55a800
LocalizedString OldDlcCampaign::getTitleText()
{
    int base = getParentGroup()->m_textIdBase;
    return LocalizedString(base + 2 * (m_number * 15 + 0x461d));
}

// 0x55a890
FilePath OldDlcCampaign::getBackgroundFile()
{
    return FilePath((StoragePoint)18, String("%s%d.sin", getParentGroup()->m_prefix.cString(),
                                             m_number));
}

// 0x55a990
FilePath OldDlcCampaignGroup::getBackgroundFile()
{
    return FilePath((StoragePoint)18, String("%s.sin", m_prefix.cString()));
}

// 0x55aa70
std::vector<ref_ptr<SequenceItem> > OldDlcCampaignScenario::createWinSequence()
{
    return createEndSequence(true);
}

// 0x55b0a0
// The file is a resource of lines, each a number and two rectangles.
// Same 0.889, layout only: the calls, tests and stores match in
// order (the failure's copy into the result expanded, as here); the
// executable's frame is 8 bytes larger, which shifts the slots.
Result readCampaignPositions(int resource, std::vector<CampaignButtonPosition> *positions, unsigned int required)
{
    std::vector<CampaignButtonPosition> read;
    ResourceHandle handle;
    {
        Result result = gResourceManager.LoadResource(&handle, 0x62696e61, resource);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    unsigned int size = handle.m_resource->GetDataSize();
    std::vector<char> text(size + 1);
    memcpy(text.data(), handle.m_resource->GetData(), size);
    text[size] = 0;
    std::vector<String> lines = splitString(text.data(), "\r\n");
    for (const String &line : lines) {
        StringTokenizer tokenizer(line.cString(), " ");
        int number = 0;
        CampaignButtonPosition position = {};
        if (!tokenizer.nextInt(&number) || !tokenizer.nextRect(&position.m_button)
            || !tokenizer.nextRect(&position.m_text))
            return Result(0, "", 0, "Corrupted pos file");
        read.push_back(position);
    }
    if (read.size() < required)
        return Result(0, "", 0, "Not enough items in pos file");
    *positions = static_cast<std::vector<CampaignButtonPosition> &&>(read);
    return Result();
}
