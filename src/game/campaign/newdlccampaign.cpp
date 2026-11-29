// newdlccampaign.cpp: the campaigns of the expansions (newdlccampaign.h).
// Partly reconstructed: what GameVersionManager::setup reaches (the making
// of the groups, campaigns and scenarios, the reading of a group and its
// campaigns from the package's folder, DlcCampaignScenario's constructor and
// destructor, which lie here), the registration of ScenarioInfo with the
// reflection, which Engine::createTypes calls eleventh, and the instances of
// the templates these are the first to need.
//
// Original path: game/campaign/newdlccampaign.cpp, the path its checks pass
// (0x556a30). The file runs from 0x551f60 to 0x5591a0: StopMusic's file ends
// in front of it (0x551eb0), and game/campaign/olddlccampaign.cpp starts
// behind it with its function templates. The compiler emits a file's
// functions in the order of their decorated names: here the function
// templates (ReadJsonMember's instances, by their type: std::vector,
// IconScreen, IconScreenButton, LocalizedString, String; the reflection's
// addMember), the instances of the registry's members, the constructors,
// the destructors, the deleting destructors, the members with a capital
// initial (the tree's, GetString), the standard library's `?_` members and
// the members with a small one, whose names here are chosen to fit
// (getPackageFolder, getParentCampaign, getParentGroup, getTitle,
// getTooltip, load, read, registerScenarioInfo).
//
// In it but written elsewhere:
//   0x553f30, 0x554be0   IconScreenButton's copy constructor and destructor,
//                        the compiler's (game/ui/iconscreenpanel.h)
//   0x554570             Result's constructor (engine/result.h), kept out of
//                        line
//   0x5545e0             ScenarioInfo's constructor, inline in
//                        newdlccampaign.h, kept out of line
//   0x555130, 0x555160, 0x555200, 0x5552e0
//                        the deleting destructors of DlcCampaignScenario,
//                        NewDlcCampaign, NewDlcCampaignGroup and
//                        NewDlcCampaignScenario (and OldDlcCampaignScenario),
//                        which the compiler writes
//   0x555bd0             FilePath::append (engine/filesystem/filepath.h),
//                        kept out of line
// Not reconstructed yet:
//   0x552720 to 0x552b80, 0x552f10 to 0x553210, 0x5535b0, 0x553850 to
//   0x553cf0, 0x554150, 0x554690 to 0x5549f0, 0x554b00, 0x554c90 to
//   0x555110, 0x555580 to 0x555b60
//              instances of the standard library's and the reflection's
//              templates the run does not reach (the writers of the
//              reflected types, std::function's and std::vector's members,
//              the copy and the destruction of IconScreen and ScenarioInfo,
//              the std::function of a difficulty's DataExchangeFx)
//   0x556490, 0x5564d0, 0x556710
//              a std::function's members, DataExchangeFx's slot 3
//   0x556510 to 0x556690, 0x558030 to 0x5581e0, 0x558f00 to 0x559110
//              the members' describe, describeValue, read from a stream
//              and write, and DataExchangeFx's slot 2

#include "game/campaign/newdlccampaign.h"

#include <stddef.h>

#include <memory>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/dataexchange.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/fileserver.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/localization/jsonstringserver.h"
#include "engine/localization/localizationmanager.h"
#include "engine/localization/stringserver.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/strings/stringlist.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenstack.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"

// Defined here.

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x551f60
template
Result ReadJsonMember<std::vector<ScenarioInfo> >(const OmJson &json, const char *name,
    std::vector<ScenarioInfo> &value, bool optional);

// 0x5520d0
template
Result ReadJsonMember<IconScreen>(const OmJson &json, const char *name, IconScreen &value, bool optional);

// 0x552260
template
Result ReadJsonMember<IconScreenButton>(const OmJson &json, const char *name, IconScreenButton &value,
    bool optional);

// 0x5523f0
template
Result ReadJsonMember<LocalizedString>(const OmJson &json, const char *name, LocalizedString &value,
    bool optional);

// 0x552560
template
Result ReadJsonMember<String>(const OmJson &json, const char *name, String &value, bool optional);

// 0x552c70
template
void ReflectClass<ScenarioInfo>::addMember<IconScreenButton>(String name,
    void (ScenarioInfo::*set)(const IconScreenButton &), IconScreenButton &(ScenarioInfo::*get)(),
    const IconScreenButton &(ScenarioInfo::*getConst)() const);

// 0x552dc0
template
void ReflectClass<ScenarioInfo>::addMember<Sequence>(String name, void (ScenarioInfo::*set)(const Sequence &),
    Sequence &(ScenarioInfo::*get)(), const Sequence &(ScenarioInfo::*getConst)() const);

// 0x5533b0
template
Result ReflectRegistry::read<IconScreen>(const OmJson &json, IconScreen &value);

// 0x5534b0
template
Result ReflectRegistry::read<IconScreenButton>(const OmJson &json, IconScreenButton &value);

// 0x553650
template
Result ReflectRegistry::read<ScenarioInfo>(const OmJson &json, ScenarioInfo &value);

// 0x553750
template
Result ReflectRegistry::read<Sequence>(const OmJson &json, Sequence &value);

// 0x553da0
DlcCampaignScenario::DlcCampaignScenario(DlcCampaign *campaign, int index) : m_campaign(campaign), m_index(index)
{
}

// 0x554330
NewDlcCampaign::NewDlcCampaign(NewDlcCampaignGroup *group, int index) : DlcCampaign(group, "")
{
}

// 0x5543f0
NewDlcCampaignGroup::NewDlcCampaignGroup(DlcPackage *package, int id, FilePath folder, const char *achievement)
    : DlcCampaignGroup(package, id, achievement), m_folder(folder)
{
}

// 0x554510
NewDlcCampaignScenario::NewDlcCampaignScenario(NewDlcCampaign *campaign, int index)
    : DlcCampaignScenario(campaign, index)
{
}

// 0x554a30
DlcCampaignScenario::~DlcCampaignScenario()
{
}

// 0x555340
template
unsigned int IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::Count() const;

// 0x555380
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::ElementAt(
    unsigned int index);

// 0x5553e0
template
const DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::ElementAt(
    unsigned int index) const;

// 0x5553f0
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::FromLink(
    IntrusiveTreeLink *link);

// 0x555400
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::GetFirst();

// 0x555440
template
const DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::GetFirst() const;

// 0x555450
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::GetNext(
    DlcCampaign *element);

// 0x555490
template
const DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::GetNext(
    const DlcCampaign *element) const;

// 0x5554a0
// The text of a key in the player's language, or an empty text. (The name
// fits the order: between the tree's GetNext and ToLink.) Not static: the
// world's new game calls it too (game/world.h declares it).
const char *GetString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// 0x5554c0
template
IntrusiveTreeLink *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::ToLink(
    DlcCampaign *element);

// 0x555c90
// What the steps keep: a file server of the package's folder.
std::shared_ptr<void> NewDlcCampaignScenario::createKeep()
{
    return std::make_shared<AppendToFilePathFileServer>(getParentCampaign()->getParentGroup()->getPackageFolder());
}

// 0x555dc0
template
void *ReflectClass<ScenarioInfo>::create();

// The player's profile.
static inline PlayerProfile *currentProfile()
{
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    return profiles->m_profiles[profiles->m_current].pointer;
}

// 0x555e50, 0x555850 (lambda), 0x555820 (lambda), 0x555750 (lambda)
// An icon of each scenario the player may play; a press starts it. The
// drop-down's difficulty is the profile's campaign difficulty.
// TODO(decomp): the executable keeps a reference to the profile's campaign
// difficulty in a local it does not use.
ScreenPanel *NewDlcCampaign::createScreen()
{
    PlayerProfile *profile = currentProfile();
    unsigned int count = profile->m_campaignProgressList.getProgress(m_campaign.pointer)->unlockedScenarios();
    ref_ptr<const Difficulty> unused = profile->mrefCampaignDifficulty;
    std::vector<IconScreenButton> buttons;
    for (unsigned int i = 0; i < count; i++)
        buttons.push_back(m_scenarioInfos[i].m_campaignScreenButton);
    return new IconScreenPanel(m_scenarioSelectScreen, buttons, getParentGroup()->getPackageFolder(),
                               [this, profile](unsigned int index) { m_scenarios[index].pointer->start(g_game); },
                               ref_ptr<DataExchange<ref_ptr<const Difficulty> > >(new DataExchangeFx<ref_ptr<const Difficulty> >(
                                   [profile](const ref_ptr<const Difficulty> &difficulty) {
                                       profile->mrefCampaignDifficulty = difficulty;
                                   },
                                   [profile]() { return profile->mrefCampaignDifficulty; })));
}

// 0x5561a0, 0x555870 (lambda), 0x555820 (lambda), 0x555750 (lambda)
// An icon of each campaign; a press opens its screen. The lambda takes the
// screen stack before the campaign's createScreen (the executable loads it
// first and keeps it in a saved register: 1.00 with the local, 0.79
// without).
// TODO(decomp): the campaigns are taken from the tree as const (its const
// ElementAt, 0x5553e0) and the screen made through a non-const call: the
// original's types here are not known.
ScreenPanel *NewDlcCampaignGroup::createScreen()
{
    std::vector<IconScreenButton> buttons;
    const DlcCampaignTree &campaigns = m_campaigns;
    unsigned int count = campaigns.Count();
    for (unsigned int i = 0; i < count; i++)
        buttons.push_back(
            campaignCast<const NewDlcCampaign>(campaignCast<const DlcCampaign>(campaigns.ElementAt(i)))->m_groupButton);
    PlayerProfile *profile = currentProfile();
    return new IconScreenPanel(m_iconScreen, buttons, getPackageFolder(),
                               [this, profile](unsigned int index) {
                                   const DlcCampaignTree &tree = m_campaigns;
                                   ScreenStack *stack = g_screenStack;
                                   stack->push(
                                       campaignCast<DlcCampaign>(const_cast<DlcCampaign *>(tree.ElementAt(index)))
                                           ->createScreen());
                               },
                               ref_ptr<DataExchange<ref_ptr<const Difficulty> > >(new DataExchangeFx<ref_ptr<const Difficulty> >(
                                   [profile](const ref_ptr<const Difficulty> &difficulty) {
                                       profile->mrefCampaignDifficulty = difficulty;
                                   },
                                   [profile]() { return profile->mrefCampaignDifficulty; })));
}

// 0x556790
// The group button's text (LocalizedString::GetText expanded). 0.909: the
// executable pushes the key in each branch before the shared call.
const char *NewDlcCampaign::getLocalizedName()
{
    const LocalizedString &text = m_groupButton.m_textKey;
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

// 0x556800
const FilePath &NewDlcCampaignGroup::getPackageFolder()
{
    return m_folder;
}

// 0x556810
NewDlcCampaign *NewDlcCampaignScenario::getParentCampaign()
{
    return campaignCast<NewDlcCampaign>(m_campaign);
}

// 0x556820
NewDlcCampaignGroup *NewDlcCampaign::getParentGroup()
{
    return campaignCast<NewDlcCampaignGroup>(m_group);
}

// 0x556830
std::vector<ref_ptr<SequenceItem> > NewDlcCampaignScenario::createIntroSequence()
{
    int index = m_index;
    return getParentCampaign()->m_scenarioInfos[index].m_introSequence.m_sequenceItems;
}

// 0x5568c0
std::vector<ref_ptr<SequenceItem> > NewDlcCampaignScenario::createLoseSequence()
{
    int index = m_index;
    return getParentCampaign()->m_scenarioInfos[index].m_loseSequence.m_sequenceItems;
}

// 0x556950
const LocalizedString &NewDlcCampaignGroup::getTitle()
{
    return m_title;
}

// 0x556960
const LocalizedString &NewDlcCampaignGroup::getTooltip()
{
    return m_tooltip;
}

// 0x556970 (also ReflectClass<IconScreenButton>'s)
template
const std::type_info &ClassMember<ScenarioInfo, IconScreenButton>::getTypeInfo() const;

// 0x556980 (also ReflectClass<Sequence>'s)
template
const std::type_info &ClassMember<ScenarioInfo, Sequence>::getTypeInfo() const;

// 0x556990
template
const std::type_info &ReflectClass<ScenarioInfo>::getTypeInfo() const;

// 0x5569a0
std::vector<ref_ptr<SequenceItem> > NewDlcCampaignScenario::createWinSequence()
{
    int index = m_index;
    return getParentCampaign()->m_scenarioInfos[index].m_winSequence.m_sequenceItems;
}

// 0x556a30
// The folder has config.json, of one object: a campaign group, with the
// texts of its button on the main menu, its screen and the names of its
// campaigns' files, and the folder "strings", its texts. Each campaign's file
// is the one a mod has, if one has it; a modded file that fails is logged
// and the game's own read instead, whose failure is returned. A campaign
// whose file fails without a mod is left out.
Result NewDlcCampaignGroup::load()
{
    FilePath configPath(m_folder.getStoragePoint(), m_folder.getFileName() + "\\config.json");
    m_strings = new JsonStringServer(m_folder.append(String("strings")));
    OmJson json;
    RESULT_CHECK(loadJsonFile(configPath.Resolve(), json));
    if (json->getType() != OmJsonBase::TYPE_OBJECT)
        return json.error(String("Expected package object"));
    OmJson objects = json.getMember(String("Objects"));
    if (objects->getType() != OmJsonBase::TYPE_ARRAY)
        return objects.error(String("Expected array of objects"));
    if (objects->getCount() != 1)
        return objects.error(String("Expected 1 object in package (for now)"));
    OmJson object = objects.getElement(0);
    if (object->getType() != OmJsonBase::TYPE_OBJECT)
        return object.error(String("expected an object"));
    OmJson type = object.getMember(String("Type"));
    if (type->getString() != "CampaignGroup")
        return type.error(String("Not a campaign group"));
    OmJson data = object.getMember(String("Data"));
    if (data->getType() != OmJsonBase::TYPE_OBJECT)
        return data.error(String("Expected data object"));
    RESULT_CHECK(ReadJsonMember(data, "MainMenuButtonTitleKey", m_title, false));
    RESULT_CHECK(ReadJsonMember(data, "MainMenuButtonRolloverKey", m_tooltip, false));
    RESULT_CHECK(ReadJsonMember(data, "IconScreen", m_iconScreen, false));
    OmJson campaigns = data.getMember(String("Campaigns"));
    for (unsigned int i = 0; i < campaigns->getCount(); i++) {
        OmJson campaign = campaigns.getElement(i);
        if (campaign->getType() != OmJsonBase::TYPE_STRING)
            continue;
        ModPackage mod;
        StoragePoint storagePoint = m_folder.getStoragePoint();
        // TODO(decomp): a copy of the file's name that nothing reads.
        String fileName = campaign->getString();
        String path("%s\\%s", m_folder.getFileName(), campaign->getString());
        String modPath = g_modManager->getFilePath(storagePoint, path, reinterpret_cast<int>(&mod));
        campaign.m_value = new OmJsonNull(OmJsonLocation(__FILE__, __LINE__)); // :294
        Result loaded = loadJsonFile(modPath, campaign);
        Result read;
        if (loaded) {
            ref_ptr<NewDlcCampaign> newCampaign = new NewDlcCampaign(this, i);
            read = newCampaign.pointer->read(campaign);
        }
        if (!loaded || !read) {
            if (mod.m_name.Length() > 0) {
                String message(
                    "ERROR: Failed to load modded %s. Attempt to load unmodded version to prevent startup crash.",
                    modPath);
                // TODO(decomp): the failure's text, which nothing reads.
                String reason(loaded ? read.description().c_str() : loaded.description().c_str());
                String errorText(GetString("CAMPAIGN_MENU_JSON_FAILED"), mod.m_name, loaded.description().c_str());
                g_log->log(__FILEW__, __LINE__, "Mod", true, message.cString()); // :311
                g_log->log(__FILEW__, __LINE__, "Mod", true, errorText.cString()); // :312
                modPath = g_modManager->getFilePathInMod(storagePoint, path, 0, 0);
                Result reloaded = loadJsonFile(modPath, campaign);
                Result reread;
                if (reloaded) {
                    ref_ptr<NewDlcCampaign> newCampaign = new NewDlcCampaign(this, i);
                    reread = newCampaign.pointer->read(campaign);
                    if (!reread)
                        return loaded;
                }
                if (!reloaded)
                    return loaded;
            }
        }
    }
    return Result("", 0);
}

// 0x558270
template
Result Serializer<std::vector<ScenarioInfo> >::read(const OmJson &json, std::vector<ScenarioInfo> &values);

// 0x558650
template
Result Serializer<ScenarioInfo>::read(const OmJson &json, ScenarioInfo &value);

// 0x5586b0
Result NewDlcCampaign::read(const OmJson &json)
{
    RESULT_CHECK(ReadJsonMember(json, "FileName", m_fileName, false));
    RESULT_CHECK(ReadJsonMember(json, "OneBasedIndex", m_oneBasedIndex, false));
    RESULT_CHECK(ReadJsonMember(json, "GroupButton", m_groupButton, false));
    RESULT_CHECK(ReadJsonMember(json, "ScenarioSelectScreen", m_scenarioSelectScreen, false));
    RESULT_CHECK(ReadJsonMember(json, "Scenarios", m_scenarioInfos, false));
    const FilePath &folder = getParentGroup()->getPackageFolder();
    RESULT_CHECK(init(m_oneBasedIndex, FilePath(folder.m_storagePoint, folder.m_fileName + "\\" + m_fileName)));
    int infoCount = m_scenarioInfos.size();
    int fileCount = m_campaign.pointer->m_scenarios.size();
    unsigned int count = Min<unsigned int>(fileCount, infoCount);
    if (count != infoCount)
        return Result(0, "", 0, "campaign scenario info has: %d items, but actual campaign file has %d", infoCount,
                      fileCount);
    for (unsigned int i = 0; i < count; i++) {
        ref_ptr<DlcCampaignScenario> scenario = new NewDlcCampaignScenario(this, i);
        m_scenarios.push_back(scenario);
    }
    return Result("", 0);
}

// 0x558b70
void registerScenarioInfo()
{
    g_reflectRegistry->add(new ReflectClass<ScenarioInfo>("ScenarioInfo"));
    reflectMember("ScenarioInfo", "CampaignScreenButton", &ScenarioInfo::setCampaignScreenButton,
                  &ScenarioInfo::getCampaignScreenButton, &ScenarioInfo::getCampaignScreenButton);
    reflectMember("ScenarioInfo", "IntroSequence", &ScenarioInfo::setIntroSequence, &ScenarioInfo::getIntroSequence,
                  &ScenarioInfo::getIntroSequence);
    reflectMember("ScenarioInfo", "WinSequence", &ScenarioInfo::setWinSequence, &ScenarioInfo::getWinSequence,
                  &ScenarioInfo::getWinSequence);
    reflectMember("ScenarioInfo", "LoseSequence", &ScenarioInfo::setLoseSequence, &ScenarioInfo::getLoseSequence,
                  &ScenarioInfo::getLoseSequence);
}
