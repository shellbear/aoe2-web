// multimediashow.cpp: see multimediashow.h.

#include "game/campaign/multimediashow.h"

#include "engine/filesystem/storagepoint.h"
#include "engine/strings/formatargument.h"
#include "engine/ui/screenstack.h"
#include "game/campaign/newdlccampaign.h"
#include "game/dlc/dlccampaign.h"
#include "game/ui/multimediascreen.h"

// 0x550c50
MultiMediaShow::MultiMediaShow()
{
}

// 0x550dd0
MultiMediaShow::~MultiMediaShow()
{
}

// The shows' members assigned as the executable assigns them: copied, the
// file name's String by its copy assignment (0x432970), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// 0x550ed0
// Same 0.63 (0.59 without copyAssign: the executable copies the
// temporaries into the show; the numbers are unsigned, as the formats'
// arguments' types, 7, say): every call, text, number and store is the
// executable's in its order; the executable builds each format's arguments
// in slots of their own (the two first Strings' formats with their
// arguments' types stored inline) and the temporaries' slots differ. Unchecked by a run: the screen it opens is
// not written. `movw 0, 0xada165` (the default ShapeDrawOptions' bytes, set
// again by the compiler's inlining) is left out.
// Only the campaigns 1 to 4 and 8 have shows; their resources' numbers are the
// beginning's and the end's of each scenario in turn. The Conquerors' files'
// names begin with an x.
ref_ptr<SequenceItem> createNumberedMultiMediaShow(DlcCampaignScenario *scenario, bool beginning)
{
    ref_ptr<MultiMediaShow> show(new MultiMediaShow());
    NewDlcCampaign *campaign = static_cast<NewDlcCampaignScenario *>(scenario)->getParentCampaign();
    int group = campaign->getParentGroup()->m_id;
    unsigned int number = static_cast<NewDlcCampaignScenario *>(scenario)->getParentCampaign()->m_number;
    unsigned int index = scenario->m_index;
    unsigned int scenarioNumber = index + 1;
    int pictures;
    int script;
    switch (number) {
    case 1:
        pictures = 0xc6e1;
        script = 0xcb20;
        break;
    case 2:
        pictures = 0xc6f1;
        script = 0xcb30;
        break;
    case 3:
        pictures = 0xc701;
        script = 0xcb40;
        break;
    case 4:
        pictures = 0xc711;
        script = 0xcb50;
        break;
    case 8:
        pictures = 0xc721;
        script = 0xcb66;
        break;
    default:
        return ref_ptr<SequenceItem>();
    }
    int entry = index * 2 + (beginning ? 1 : 0);
    pictures += entry;
    script += entry;
    String prefix;
    prefix.Assign(group < 2 ? "c" : "x");
    const char *part = beginning ? "beg" : "end";
    String scriptName("%s%ds%d_%s.mm", prefix.cString(), number, scenarioNumber, part);
    FilePath scriptFile(StoragePoint::LOC_CAMPAIGN_MEDIA, scriptName);
    copyAssign<ResourceName>(show.pointer->m_script, ResourceName(script, scriptFile, 0x62696e61));
    String picturesName("%s%ds%d_%s.slp", prefix.cString(), number, scenarioNumber, part);
    FilePath picturesFile(StoragePoint::LOC_CAMPAIGN_MEDIA, picturesName);
    copyAssign<ResourceName>(show.pointer->m_pictures, ResourceName(pictures, picturesFile, 0x62696e61));
    String background;
    background.Assign(group < 2 ? "b" : "x");
    String backgroundName("%sackgrd%d", background.cString(), number);
    copyAssign<FilePath>(show.pointer->m_background,
                         FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, backgroundName));
    String paletteName("%sackgrd%d.pal", background.cString(), number);
    copyAssign<FilePath>(show.pointer->m_palette, FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, paletteName));
    String panelName("%sackgrd%d", background.cString(), number);
    copyAssign<FilePath>(show.pointer->m_panel, FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, panelName));
    String blendName("%scam%d.bln", group < 2 ? "" : "x", number);
    copyAssign<FilePath>(show.pointer->m_blend, FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, blendName));
    return ref_ptr<SequenceItem>(show.pointer);
}

// 0x551960
// Same 0.97 (0.61 without copyAssign: the executable copies the
// temporaries into the show, it does not move them).
ref_ptr<MultiMediaShow> createNamedMultiMediaShow(const String &name)
{
    ref_ptr<MultiMediaShow> show(new MultiMediaShow());
    copyAssign<ResourceName>(
        show.pointer->m_script,
        ResourceName(0, FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, String("%s.mm", name.cString())), 0));
    copyAssign<ResourceName>(
        show.pointer->m_pictures,
        ResourceName(0, FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, String("%s.slp", name.cString())), 0));
    copyAssign<FilePath>(show.pointer->m_blend,
                         FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, String("%s.bln", name.cString())));
    copyAssign<FilePath>(show.pointer->m_panel,
                         FilePath(StoragePoint::LOC_CAMPAIGN_MEDIA, String("%s.sin", name.cString())));
    return show;
}

// 0x551d80
void MultiMediaShow::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new MultiMediaScreen(ref_ptr<MultiMediaShow>(this), onDone));
}
