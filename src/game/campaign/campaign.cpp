// campaign.cpp: the campaigns' files read (Campaign) and the data of their
// map screens (campaign.h). Partly reconstructed: the reading of a
// campaign's file, which GameVersionManager::setup reaches for every campaign
// of the packages, MapScreenData's constructor, the registrations of
// MapScreenData and ScenarioMapData with the reflection, which
// Engine::createTypes calls twenty-first and twenty-second, and the instances
// of templates they make.
//
// Original path: game/campaign/campaign.cpp (the constructor's log passes it).
// The unit's bounds are not settled: it runs from about 0x549010 (the first
// instance of a template, SRead's for a ref_ptr<DlcPackage>) to 0x54fc10,
// where game/campaign/campaignscenario.cpp's starts (that file has copies of
// the versions of its own). In it, in the order of the decorated names: the
// instances of templates (SRead's and SWrite's for the packages and texts,
// std::vector's, ReflectClass::addMember's), the constructors of Campaign
// (0x54a8f0), CampaignScenario (0x54b5a0) and MapScreenData (0x54b650),
// OmJson's constructor (0x54b730) and String's move assignment (0x54b930),
// kept out of line, the deleting destructors (0x54b970, 0x54ba60), the tree
// of packages' Find (0x54bae0), the readers and writers of a
// ref_ptr<DlcPackage> and of vectors through a Stream (0x54bc40 to
// 0x54c8d0), std::vector's members, the reflection's instances and the
// registrations, and the data set's writer by number (0x54c4f0). Not
// reconstructed yet: the rest, among them the other writers (to 0x54c8d0)
// and their SWrite instances, the reader of a vector
// of texts (0x54c170), std::vector's members (push_back 0x54e7c0,
// _Emplace_reallocate 0x549700), the readers of the map screen's data from
// JSON (0x54f6e0, 0x54f890) and the members' read, write, describe and
// describeValue (0x54d9a0 to 0x54dd90, 0x54e7f0, 0x54e860, 0x54f590 to
// 0x54f670), which every later ClassMember<C, int> shares.

#include "game/campaign/campaign.h"

#include <typeinfo>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/filestream.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "engine/strings/strings.h"
#include "game/campaign/campaignscenario.h"
#include "game/dlc/dlccampaign.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/gamefileextension.h"
#include "game/game.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/settings/settingsexchange.h"
#include "game/ui/campaignmenuscreen.h"
#include "ucs2utf8.h"

// Defined here.

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x548ff0
// The text copies' instance for 255 bytes (ucs2utf8.h), which the writing
// of the file and the progress' (game/settings/campaignprogress.cpp) call.
template
void CopyText<0xff>(char (&buffer)[0xff], const char *text);

// 0x549010
template
Result SRead<DlcPackage>(const char *file, int line, const char *expression, Stream *stream,
                         ref_ptr<DlcPackage> *value);

// 0x5491b0
// The name's 255 bytes written as they are, without the copy the plain
// values' writer makes (the generic template cannot copy an array).
template <>
Result SWrite<char[0xff]>(const char *file, int line, const char *expression, Stream *stream,
                          const char (*value)[0xff])
{
    return PassOn(stream->Write(value, sizeof(*value)));
}

// 0x549330
template
Result SWrite<ref_ptr<DlcPackage> >(const char *file, int line, const char *expression, Stream *stream,
                                    std::vector<ref_ptr<DlcPackage> > *values);

// 0x549aa0
template
void ReflectClass<MapScreenData>::addMember<int>(String name, void (MapScreenData::*set)(const int &),
    int &(MapScreenData::*get)(), const int &(MapScreenData::*getConst)() const);

// 0x549bf0
template
void ReflectClass<ScenarioMapData>::addMember<int>(String name, void (ScenarioMapData::*set)(const int &),
    int &(ScenarioMapData::*get)(), const int &(ScenarioMapData::*getConst)() const);

// 0x549d40
template
void ReflectClass<MapScreenData>::addMember<std::vector<ScenarioMapData> >(String name,
    void (MapScreenData::*set)(const std::vector<ScenarioMapData> &),
    std::vector<ScenarioMapData> &(MapScreenData::*get)(),
    const std::vector<ScenarioMapData> &(MapScreenData::*getConst)() const);

// 0x549e90
template
void ReflectClass<MapScreenData>::addMember<String>(String name, void (MapScreenData::*set)(const String &),
    String &(MapScreenData::*get)(), const String &(MapScreenData::*getConst)() const);

// 0x549fe0
template
void ReflectClass<ScenarioMapData>::addMember<String>(String name, void (ScenarioMapData::*set)(const String &),
    String &(ScenarioMapData::*get)(), const String &(ScenarioMapData::*getConst)() const);

// 0x54a5a0
// The campaign editor's save. Each scenario's entry
// takes its file's name as its name too; the write's result is the
// constructor's. Same 0.90: the stores, tests, messages and calls in
// order; the frame's slots differ by one and the executable tests the
// packages' count after the shift where this build tests the bytes (the
// count then pushed as the failure's line, 0). Layout only.
Campaign::Campaign(Result &result, const FilePath &path, const String &name, const std::vector<FilePath> &scenarioFiles,
                   const std::vector<ref_ptr<DlcPackage> > &dependencies)
    : m_name(name), m_path(path), m_dependencies(dependencies), m_owner(NULL)
{
    if (scenarioFiles.size() == 0) {
        result = Result("", 0, "Can't save campaign with 0 scenarios");
        return;
    }
    if (dependencies.size() == 0) {
        result = Result("", 0, "Can't save campaign with 0 package dependencies");
        return;
    }
    for (unsigned int i = 0; i < scenarioFiles.size(); i++) {
        ref_ptr<CampaignScenario> scenario = new CampaignScenario(this, i);
        scenario.pointer->m_name = scenarioFiles[i].m_fileName;
        scenario.pointer->m_fileName = scenarioFiles[i].m_fileName;
        m_scenarios.push_back(scenario);
    }
    result = write();
}

// PassOn as the constructor below has it expanded at its three reads.
static __forceinline Result passOn(const Result &result)
{
    result.inspected = true;
    return result;
}

// 0x54a8f0
// A file of version 2.00 lists the packages it needs; one of 1.00 has its
// extension's. The name is in a buffer of 255 bytes and a byte of padding.
// The stream is read through a Stream * (the executable calls its Read
// through the virtual table). Same 0.72: the executable calls the inline
// functions this file's other code (not written yet) calls too, which the
// compiler kept out of line (OmJson's constructor 0x54b730, FilePath's
// 0x4472d0, String's move assignment 0x54b930, push_back 0x54e7c0), where
// this file, with one call of each, expands them; the compiler's budget left
// then differs (the executable expands Result::operator= at the first two
// assignments and PassOn at all three reads; this file calls the first
// everywhere and expands the second at one read).
// The shared serializer headers' code shifts a frame slot here.
// PassOn is forced inline at the three reads
// (passOn above); Result::operator= forced inline at the first two changes
// nothing. 0.787 with the file's pointer a one-element array
// initialised `= {NULL}` (lever ag). The rest is the scenarios' loop's and
// the JSON's frame slots.
Campaign::Campaign(Result &result, const FilePath &path, DlcCampaign *owner) : m_path(path), m_owner(owner)
{
    ref_ptr<TFile> file[1] = {NULL};
    result = g_fileSystem->OpenFile(file, path, 0x1004);
    if (result.failure)
        return;
    FileStream fileStream(file[0].pointer);
    Stream *pS = &fileStream;
    int fileVersion = 0;
    result = SRead("", 0, "& fileVersion", pS, &fileVersion);
    if (result.failure)
        return;
    if (fileVersion != CAMPAIGN_FILE_VERSION_1_00 && fileVersion != CAMPAIGN_FILE_VERSION_2_00) {
        result = Result(0, "", 0, "Invalid campaign file version: %d", fileVersion);
        return;
    }
    if (fileVersion == CAMPAIGN_FILE_VERSION_2_00) {
        result = passOn(StreamSerializer<std::vector<ref_ptr<DlcPackage> > >::Read(pS, &m_dependencies));
        if (result.failure)
            return;
    }
    else {
        ref_ptr<CampaignFileExtension> extension;
        result = g_campaignFileType.pointer->FindExtension(path.getExtension(), &extension);
        if (result.failure)
            return;
        result = extension.pointer->resolveDependencies(&m_dependencies);
        if (result.failure)
            return;
    }
    char name[0xff];
    result = passOn(pS->Read(name, sizeof(name)));
    if (result.failure)
        return;
    m_name = name;
    char padding;
    result = passOn(pS->Read(&padding, sizeof(padding)));
    if (result.failure)
        return;
    int numScenarios = 0;
    result = SRead("", 0, "& numScenarios", pS, &numScenarios);
    if (result.failure)
        return;
    for (unsigned int i = 0; i < numScenarios; i++) {
        ref_ptr<CampaignScenario> scenario = new CampaignScenario(this, i);
        result = scenario.pointer->read(fileVersion, pS);
        if (result.failure)
            return;
        m_scenarios.push_back(scenario);
    }
    String folder = path.Resolve();
    int resources = folder.FindNoCase("\\resources", 0);
    if (resources != -1)
        folder = folder.Left(resources);
    m_mod = g_modManager->getModByDirectory(folder);
    if (path.m_storagePoint == StoragePoint::CAMPAIGN) {
        OmJson json;
        Result loaded = loadJsonFile(FilePath(StoragePoint::CAMPAIGN, path.getBaseName() + ".json").Resolve(), json);
        if (loaded) {
            loaded = g_reflectRegistry->find(typeid(MapScreenData))->read(json, &m_mapScreen);
            if (!loaded)
                g_log->log(__FILEW__, __LINE__, "Main", true, "Custom Campaign Menu JSON found but invalid: %s", // :123
                           (path.getBaseName() + ".json").cString());
        }
    }
}

// 0x54b5a0
CampaignScenario::CampaignScenario(Campaign *campaign, int index)
    : m_size(0), m_offset(0), m_campaign(campaign), m_index(index)
{
}

// 0x54b650
MapScreenData::MapScreenData()
{
}

// 0x54bae0
template
DlcPackage *IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::Find<int>(const int &key);

// 0x54bc40
// The executable reads the number through 0x543bb0, the SRead of a type kept
// as an int (the linker kept one copy for the enumerations and the like:
// civilizations, ages, players' indices ...): the number's type is not known,
// and is read here as the int it is. Same 0.93: the number and GetPackage's
// copy of it share a slot of the stack there.
Result StreamSerializer<ref_ptr<DlcPackage> >::Read(Stream *stream, ref_ptr<DlcPackage> *value)
{
    int id;
    RESULT_CHECK(SRead("", 0, "&id", stream, &id));
    *value = GetPackage(id);
    if (value->pointer == NULL)
        return Result(0, "", 0, "Invalid Id: Type: '%s' Id: %d", typeid(DlcPackage).name());
    return Result("", 0);
}

// 0x54be10
template
Result StreamSerializer<std::vector<ref_ptr<DlcPackage> > >::Read(Stream *stream,
                                                                  std::vector<ref_ptr<DlcPackage> > *values);

// 0x54c4f0
// A data set written by its number (the writers of the counted pointers kept
// by number lie here, 0x54c4f0 to 0x54c8d0; this is the data set's).
Result StreamSerializer<ref_ptr<const GameDataSet> >::Write(Stream *stream, ref_ptr<const GameDataSet> *value)
{
    int id = value->pointer->m_id;
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "refItem->GetId()", stream, &id));
    return Result("", 0);
}

// A package written by its number. The linker kept one copy of the writers
// that write a number at +0x8 (0x54c4f0, the data set's, above): this one has
// no address of its own.
Result StreamSerializer<ref_ptr<DlcPackage> >::Write(Stream *stream, ref_ptr<DlcPackage> *value)
{
    int id = value->pointer->m_id;
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "refItem->GetId()", stream, &id));
    return Result("", 0);
}

// 0x54ce00
ScreenPanel *Campaign::createCampaignScreen(Game *game)
{
    if (m_owner != NULL)
        return m_owner->createScreen();
    return NULL;
}

// 0x54ce20
// The campaign's file written at its path, as version 2.00 has it: the
// version, the packages, the name in 255 bytes and a byte of padding, the
// number of scenarios and their entries; then each scenario's file read
// whole from the scenarios' folder and put after them, its entry taking the
// place and size; then the entries written again over the first ones.
// The name is copied by ucs2utf8.h's CopyText (its instance for 255 bytes,
// 0x548ff0, claimed above).
// Same 0.782 (the file's pointer given as a
// one-element array initialised `= {NULL}`: lever ag puts it under the
// name, where the executable keeps it, and the initialiser spares the
// array's constructor iterator call; CopyText, not
// strcpy_s, gives the executable's call): the calls, their arguments and the stores follow the
// executable's in order (the three writes compare's callee names miss are
// the same instances, 0x4323d0, 0x5491b0 and 0x432230); the frame's slots
// differ throughout (0x1b4 bytes against 0x1a4: the executable keeps the
// file and its stream next to the name, the Results below them, this build
// the other way round), and the failures' Result copies are laid out
// apart. Layout only.
Result Campaign::write()
{
    ref_ptr<TFile> file[1] = {NULL};
    RESULT_CHECK(g_fileSystem->CreateFile(&file[0], m_path));
    FileStream fileStream(file[0].pointer);
    RESULT_CHECK(SWrite("", 0, "CAMPAIGN_FILE_VERSION_2_00", &fileStream, &CAMPAIGN_FILE_VERSION_2_00));
    RESULT_CHECK(SWrite("", 0, "mPackageDependencies", &fileStream, &m_dependencies));
    char name[0xff];
    CopyText(name, m_name.cString());
    RESULT_CHECK(SWrite<char[0xff]>("", 0, "name", &fileStream, &name));
    char padding = 0;
    RESULT_CHECK(SWrite("", 0, "0", &fileStream, &padding));
    int numScenarios = m_scenarios.size();
    RESULT_CHECK(SWrite("", 0, "mScenarios.size()", &fileStream, &numScenarios));
    unsigned long long entries = file[0].pointer->m_position;
    for (unsigned int i = 0; i < m_scenarios.size(); i++)
        RESULT_CHECK(m_scenarios[i].pointer->write(&fileStream));
    for (unsigned int i = 0; i < m_scenarios.size(); i++) {
        unsigned long long offset = file[0].pointer->m_position;
        std::vector<char> data;
        String fileName = m_scenarios[i].pointer->m_fileName;
        RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(data, FilePath(StoragePoint::SCENARIO, fileName)));
        RESULT_CHECK(file[0].pointer->Write(data.data(), data.size()));
        m_scenarios[i].pointer->m_offset = static_cast<int>(offset);
        m_scenarios[i].pointer->m_size = data.size();
    }
    RESULT_CHECK(file[0].pointer->Seek(entries));
    for (unsigned int i = 0; i < m_scenarios.size(); i++)
        RESULT_CHECK(m_scenarios[i].pointer->write(&fileStream));
    return Result("", 0);
}

// 0x54d7c0
ScreenPanel *Campaign::createMenuScreen(Game *game)
{
    if (m_owner != NULL)
        return m_owner->m_group->createScreen();
    return new CampaignMenuScreen(game, reinterpret_cast<int>(this));
}

// 0x54d860
template
void *ReflectClass<MapScreenData>::create();

// 0x54d8f0
template
void *ReflectClass<ScenarioMapData>::create();

// The same bytes as PlayerNameDropDownDataRealPerson::getName, which the
// linker folded them with at 0x605a70.
String Campaign::getName() const
{
    return m_name;
}

// 0x54df30
// 0.722 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// The rest (the file's pointer given as a
// one-element array, lever ag, initialised
// `= {NULL}`, sparing the array's constructor iterator call) is all of it frame slots but two: the executable calls the
// success's constructor kept out of line (0x4327c0) where this build
// inlines it, and tests the open's failure as a bool set when it failed
// where this build's `!opened` sets one when it succeeded (`opened ==
// false` and `opened.failure != nullptr`, which calls shared_ptr's
// comparison, did no better). The calls, their arguments, the reads and
// the writes match in order.
Result Campaign::extractScenario(int index)
{
    String extension;
    ref_ptr<RgeFile> source;
    RESULT_CHECK(openScenarioFile(&source, index, &extension));
    int size = source.pointer->m_size;
    std::vector<char> data(size);
    RESULT_CHECK(source.pointer->readUncompressed(data.data(), size));
    source = NULL;
    ref_ptr<TFile> file[1] = {NULL};
    {
        Result opened = g_fileSystem->OpenFile(file, FilePath(StoragePoint::SCENARIO, m_scenarios[index].pointer->m_fileName), 0xa);
        if (!opened)
            return opened;
    }
    RESULT_CHECK(file[0].pointer->Write(data.data(), size));
    return Result("", 0);
}

// 0x54e2e0
const std::vector<ref_ptr<DlcPackage> > &Campaign::getDependencies() const
{
    return m_dependencies;
}

// 0x54e2f0 (for every ClassMember<C, int>)
template
const std::type_info &ClassMember<MapScreenData, int>::getTypeInfo() const;

// 0x54e300
template
const std::type_info &ClassMember<MapScreenData, std::vector<ScenarioMapData> >::getTypeInfo() const;

// 0x54e310
template
const std::type_info &ReflectClass<MapScreenData>::getTypeInfo() const;

// 0x54e320
template
const std::type_info &ReflectClass<ScenarioMapData>::getTypeInfo() const;

// 0x54e330
Result Campaign::createScenarioServer(ref_ptr<RefCounted> *server, int index)
{
    String unused;
    ref_ptr<CampaignScenario> scenario = m_scenarios[index];
    RESULT_CHECK(g_scenarioFileType.pointer->createScenarioServer(this, index, server, m_path, scenario.pointer->m_offset,
                                                                  scenario.pointer->m_size,
                                                                  GetExtension(scenario.pointer->m_fileName)));
    return Result("", 0);
}

// 0x54e580
Result Campaign::openScenarioFile(ref_ptr<RgeFile> *file, unsigned int index, String *extension)
{
    if (index >= m_scenarios.size())
        return Result("", 0, "Invalid scenario index");
    ref_ptr<RgeFile> opened;
    RESULT_CHECK(RgeFile::openReadSubChunk(&opened, m_path, m_scenarios[index].pointer->m_offset,
                                           m_scenarios[index].pointer->m_size));
    *extension = GetExtension(m_scenarios[index].pointer->m_fileName);
    *file = std::move(opened);
    return Result("", 0);
}

// 0x54ebe0
void registerMapScreenData()
{
    g_reflectRegistry->add(new ReflectClass<MapScreenData>("MapScreenData"));
    reflectMember("MapScreenData", "ButtonPlacementInfo", &MapScreenData::setButtonPlacementInfo,
                  &MapScreenData::getButtonPlacementInfo, &MapScreenData::getButtonPlacementInfo);
    reflectMember("MapScreenData", "MenuBannerFileName", &MapScreenData::setMenuBannerFileName,
                  &MapScreenData::getMenuBannerFileName, &MapScreenData::getMenuBannerFileName);
    reflectMember("MapScreenData", "BackgroundImageFileName", &MapScreenData::setBackgroundImageFileName,
                  &MapScreenData::getBackgroundImageFileName, &MapScreenData::getBackgroundImageFileName);
    reflectMember("MapScreenData", "MouseUpBorderImageFileName", &MapScreenData::setMouseUpBorderImageFileName,
                  &MapScreenData::getMouseUpBorderImageFileName, &MapScreenData::getMouseUpBorderImageFileName);
    reflectMember("MapScreenData", "MouseDownBorderImageFileName", &MapScreenData::setMouseDownBorderImageFileName,
                  &MapScreenData::getMouseDownBorderImageFileName, &MapScreenData::getMouseDownBorderImageFileName);
    reflectMember("MapScreenData", "MouseOverBorderImageFileName", &MapScreenData::setMouseOverBorderImageFileName,
                  &MapScreenData::getMouseOverBorderImageFileName, &MapScreenData::getMouseOverBorderImageFileName);
    reflectMember("MapScreenData", "UnlockedScenarios", &MapScreenData::setUnlockedScenarios,
                  &MapScreenData::getUnlockedScenarios, &MapScreenData::getUnlockedScenarios);
}

// 0x54f150
void registerScenarioMapData()
{
    g_reflectRegistry->add(new ReflectClass<ScenarioMapData>("ScenarioMapData"));
    reflectMember("ScenarioMapData", "ScenarioName", &ScenarioMapData::setScenarioName,
                  &ScenarioMapData::getScenarioName, &ScenarioMapData::getScenarioName);
    reflectMember("ScenarioMapData", "x", &ScenarioMapData::setX, &ScenarioMapData::getX, &ScenarioMapData::getX);
    reflectMember("ScenarioMapData", "y", &ScenarioMapData::setY, &ScenarioMapData::getY, &ScenarioMapData::getY);
    reflectMember("ScenarioMapData", "RolloverDetails", &ScenarioMapData::setRolloverDetails,
                  &ScenarioMapData::getRolloverDetails, &ScenarioMapData::getRolloverDetails);
}
