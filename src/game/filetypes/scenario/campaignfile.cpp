// campaignfile.cpp: see campaignfile.h. Partly reconstructed: the
// constructors, the unified extension's dependencies, the campaigns of the
// player's own (findCustomCampaigns, findFiles), what one shows
// (readFileInfo), and a file's campaign and packages (0x5e9bc0, 0x5e9ea0).
//
// The file runs from 0x5e8340 (the extensions' constructor) to about
// 0x5ea160, where the scenarios' file starts. In it: a function not reached
// (0x5e8440), the kind's constructor (0x5e8630), an instance of
// std::vector's assign (0x5e89f0), CampaignFileInfo's deleting destructor
// (0x5e8b10), the kind's (0x5e8bc0), functions not reached yet (0x5e8c30,
// 0x5e9bc0, 0x5e9ea0), findFiles (0x5e9260), readFileInfo (0x5e9380) and
// the leaves' resolveDependencies (0x5e97d0 to 0x5e9a70). The extensions'
// deleting destructors were folded with the random map scripts' (0x5e2fa0,
// 0x5e3000). Its data: the descriptions (0xaadb1c to 0xaadb80) and the kind
// (0xaf2738).
//

#include "game/filetypes/scenario/campaignfile.h"

#include <utility>

#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/filesystem/uniquefile.h"
#include "game/campaign/campaign.h"
#include "game/dlc/dlcpackage.h"
#include "keptoutofline.h"

// A failed call fails the caller with its result; one that succeeded counts
// as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Defined here.

// 0x41d5a0 (static initialiser 333)
ref_ptr<CampaignFileType> g_campaignFileType;

// 0x41d610 (static initialiser 328)
// The descriptions (0xaadb1c to 0xaadb80).
const LocalizedString CampaignFileExtension_Cpn::s_description("IDS_FILE_EXTENSION_DESCRIPTION_CPN");
// 0x41d6d0 (static initialiser 329)
const LocalizedString CampaignFileExtension_Cpx::s_description("IDS_FILE_EXTENSION_DESCRIPTION_CPX");
// 0x41d670 (static initialiser 330)
const LocalizedString CampaignFileExtension_Cpx2::s_description("IDS_FILE_EXTENSION_DESCRIPTION_CPX2");
// 0x41d5b0 (static initialiser 331)
const LocalizedString CampaignFileExtension_Aoe2Campaign::s_description("IDS_FILE_EXTENSION_DESCRIPTION_AOE2CAMPAIGN");
// 0x41d730 (static initialiser 332)
static const LocalizedString s_description("IDS_FILE_TYPE_DESCRIPTION_CAMPAIGN");

// 0x5e8340
CampaignFileExtension::CampaignFileExtension(GameFileType *type, String extension, LocalizedString description)
    : GameFileExtension(type, std::move(extension), StoragePoint::CAMPAIGN, std::move(description))
{
}

// 0x5e8440
CampaignFileInfo::CampaignFileInfo(std::vector<ref_ptr<DlcPackage>> packages, FilePath path,
                                   ref_ptr<GameFileExtension> extension, TFileDetails details,
                                   ref_ptr<Campaign> campaign)
    : GameFileInfo(std::move(packages), std::move(path), std::move(extension), details),
      m_campaign(std::move(campaign))
{
}

// 0x5e8b10 (deleting)
// The compiler's destructor (not declared): GameFileInfo's expanded in it.
KEPT_OUT_OF_LINE_CALLED(CampaignFileInfo::~CampaignFileInfo);

// 0x5e8bc0 (deleting)
// The kind's, the compiler's: GameFileType's destructor (0x5e0df0) called.
KEPT_OUT_OF_LINE_CALLED(CampaignFileType::~CampaignFileType);

// 0x5e8630
// The extensions put themselves in the kind's list.
CampaignFileType::CampaignFileType() : GameFileType(s_description)
{
    new CampaignFileExtension_Cpn(this);
    new CampaignFileExtension_Cpx(this);
    new CampaignFileExtension_Cpx2(this);
    ref_ptr<GameFileExtension> unified = new CampaignFileExtension_Aoe2Campaign(this);
    setDefaultExtension(unified);
}

// 0x5e8c30
// A file that cannot be read is left out.
// 0.861: the executable makes a path alone (16
// bytes, no CRC) and hands it to both readers, which take a FilePath; each
// read's result is let go before its test (a bool of its own). What is
// left is the frame: the executable's is 0x18 bytes larger and lays the
// results' and paths' slots out otherwise (0.781 with the two readers
// only declared here).
std::vector<ref_ptr<GameFileInfo>> CampaignFileType::findCustomCampaigns(int minimum)
{
    std::vector<ref_ptr<GameFileInfo>> found;
    for (const ref_ptr<GameFileExtension> &extension : m_extensions) {
        std::vector<TFileInfo> files;
        String pattern("*%s", extension.pointer->m_extension.cString());
        g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::CAMPAIGN, &files, (FindFlags)0x41);
        for (const TFileInfo &file : files) {
            FilePath path(StoragePoint::CAMPAIGN, file.name);
            std::vector<ref_ptr<DlcPackage>> packages;
            bool read = readCampaignPackages(path, &packages);
            if (read && DlcPackage::getLowestSubscriptionState(packages) >= minimum) {
                ref_ptr<Campaign> campaign;
                bool loaded = readCampaign(path, &campaign);
                if (loaded) {
                    TFileDetails details = {};
                    bool described = path.getInfo(&details);
                    if (described) {
                        ref_ptr<GameFileInfo> info = new CampaignFileInfo(campaign.pointer->m_dependencies,
                                                                          path, extension, details, campaign);
                        found.push_back(info);
                    }
                }
            }
        }
    }
    return found;
}

// 0x5e9260
// The campaigns of the player's own (findCustomCampaigns, whatever the
// state asked: it is handed on). A quirk kept: the list is first resized
// to as many empty entries as there are campaigns, and the campaigns are
// put after them, so its first half is null.
std::vector<ref_ptr<GameFileInfo>> CampaignFileType::findFiles(int minimum)
{
    std::vector<ref_ptr<GameFileInfo>> campaigns = findCustomCampaigns(minimum);
    std::vector<ref_ptr<GameFileInfo>> found;
    found.resize(campaigns.size());
    for (const ref_ptr<GameFileInfo> &campaign : campaigns) {
        ref_ptr<GameFileInfo> copy = campaign;
        found.push_back(std::move(copy));
    }
    return found;
}

// 0x5e9380
// The campaign read from the file (no owner), then what the file system
// knows of it; a failure of either is the result. The info holds the
// campaign's packages and the campaign.
Result CampaignFileExtension::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    Result result;
    ref_ptr<Campaign> campaign = new Campaign(result, path, NULL);
    RESULT_CHECK(result);
    TFileDetails details = TFileDetails();
    RESULT_CHECK(path.getInfo(&details));
    *info = new CampaignFileInfo(campaign.pointer->getDependencies(), path, this, details, campaign);
    return Result();
}

// 0x5e97d0
Result CampaignFileExtension_Aoe2Campaign::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result(0, "", 0, "%s files must have embedded package dependences", m_extension.cString());
}

// 0x5e9840
// The Age of Kings.
Result CampaignFileExtension_Cpn::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    dependencies->push_back(GetPackage(0));
    return Result();
}

// 0x5e9940
// The Age of Kings, The Conquerors and The Forgotten on the expansions' data
// set.
// Same 0.62, the library's inlining only: the executable calls
// the vector's assign kept out of line (0x5e89f0, shared with
// scenariofiletype.cpp's three resolveDependencies, where this build calls
// it too), where this file, using it once, expands it; `assign({...})`
// does the same. The packages, their order and the array's destruction
// match.
Result CampaignFileExtension_Cpx2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result();
}

// 0x5e9a70
// The Age of Kings and The Conquerors.
Result CampaignFileExtension_Cpx::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    dependencies->push_back(GetPackage(0));
    dependencies->push_back(GetPackage(1));
    return Result();
}

// 0x5e9bc0
// The campaign read from the file (no owner); a failure is the result.
// 0.928: the executable copies the failed result once more to return it,
// and keeps the assignment's counted temporary under a flag.
Result CampaignFileType::readCampaign(const FilePath &path, ref_ptr<Campaign> *campaign)
{
    Result result;
    ref_ptr<Campaign> read = new Campaign(result, path, NULL);
    RESULT_CHECK(result);
    *campaign = read;
    return Result();
}

// 0x5e9ea0
// The packages the file's campaign needs, the campaign read for them (no
// owner); a failure is the result. The path's extension is taken and not
// used.
Result CampaignFileType::readCampaignPackages(const FilePath &path, std::vector<ref_ptr<DlcPackage>> *packages)
{
    String extension = path.getExtension();
    Result result;
    ref_ptr<Campaign> campaign = new Campaign(result, path, NULL);
    RESULT_CHECK(result);
    *packages = campaign.pointer->getDependencies();
    return Result();
}
