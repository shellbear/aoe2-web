// scenariofiletype.cpp: see scenariofiletype.h. Partly reconstructed: the
// constructors, the unified extension's dependencies, the list of the
// scenarios (findFiles) and what one shows (readFileInfo), and the reading
// of a scenario's file (readScenario).
//
// The file runs from 0x5ea160 (the extensions' constructor) to about
// the end of 0x5ebfa0's function. In it: the kind's constructor (0x5ea230), the version's text
// (0x5ea4d0), the extension of a text (0x5ea5b0, the template's), findFiles
// (0x5ea760), the scenario of a real-world map (0x5eab10), an extension's
// content (0x5eadd0), readFileInfo (0x5eb0b0), the leaves'
// resolveDependencies (0x5eb790 to 0x5eba00), readScenario (0x5ebb10), the
// scenario server of a part of a file (0x5ebd30) and save (0x5ebed0). The
// deleting destructors were folded with others (0x5e1d10, 0x5e2fa0 and
// the one at 0x5e3000). Its data: the descriptions (0xaadb80 to 0xaadbe4) and the kind
// (0xaf273c).

#include "game/filetypes/scenario/scenariofiletype.h"

#include <stdlib.h>

#include <string>

#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/serialize/streamserializer.h"
#include "engine/filesystem/storagepoint.h"
#include "game/campaign/campaign.h"
#include "game/campaign/scenarioserver.h"
#include "game/filetypes/scenario/scenariofileheader.h"
#include "game/settings/gameoptions.h"
#include "game/dlc/dlcpackage.h"
#include "game/game.h"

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

// 0x41d790 (static initialiser 339)
ref_ptr<ScenarioFileType> g_scenarioFileType;

// 0x41d800 (static initialiser 334)
// The descriptions (0xaadb80 to 0xaadbe4).
const LocalizedString ScenarioFileExtension_Scn::s_description("IDS_FILE_EXTENSION_DESCRIPTION_SCN");
// 0x41d8c0 (static initialiser 335)
const LocalizedString ScenarioFileExtension_Scx::s_description("IDS_FILE_EXTENSION_DESCRIPTION_SCX");
// 0x41d860 (static initialiser 336)
const LocalizedString ScenarioFileExtension_Scx2::s_description("IDS_FILE_EXTENSION_DESCRIPTION_SCX2");
// 0x41d7a0 (static initialiser 337)
const LocalizedString ScenarioFileExtension_Aoe2Scenario::s_description("IDS_FILE_EXTENSION_DESCRIPTION_AOE2SCENARIO");
// 0x41d920 (static initialiser 338)
static const LocalizedString s_typeDescription("IDS_FILE_TYPE_DESCRIPTION_SCENARIO");
// 0x41d980 (static initialiser 340)
// A path's separator, a std::string (0xaadbe4); no instruction reads it.
// TODO(decomp): most likely a header's static: another file's initialiser,
// 484 (0x424ef0), makes the same one.
static std::string s_pathSeparator("\\");

// 0x5ea160
// The text and the description are copied.
ScenarioFileExtension::ScenarioFileExtension(GameFileType *type, const String &extension,
                                             const LocalizedString &description)
    : GameFileExtension(type, extension, StoragePoint::SCENARIO, description)
{
}

// 0x5ea230
// The extensions put themselves in the kind's list.
ScenarioFileType::ScenarioFileType() : GameFileType(s_typeDescription)
{
    new ScenarioFileExtension_Scn(this);
    new ScenarioFileExtension_Scx(this);
    new ScenarioFileExtension_Scx2(this);
    setDefaultExtension(new ScenarioFileExtension_Aoe2Scenario(this));
}

// 0x5ea4d0
// A number's four bytes as the characters of a text, the lowest first: how
// a scenario's file keeps its version ("1.21").
String versionText(int value)
{
    return String("%c%c%c%c", (char)value, (char)(value >> 8), (char)(value >> 16), (char)(value >> 24));
}

// 0x5ea760
// The base's search (GameFileType::findFiles) with every extension's files
// looked for in SCENARIO, whatever the extension's own storage point, by
// index, and the read's result let go before the packages are looked at.
// 0.916: frame slots only (the same calls, tests and stores in order).
// 0.989 with the information as a one-element array made
// from NULL and cleared again (the executable clears [ebp-0x14] twice and
// passes its address: lever ag).
std::vector<ref_ptr<GameFileInfo>> ScenarioFileType::findFiles(int minimum)
{
    std::vector<ref_ptr<GameFileInfo>> found;
    for (const ref_ptr<GameFileExtension> &extension : m_extensions) {
        std::vector<TFileInfo> files;
        String pattern("*%s", extension.pointer->m_extension.cString());
        g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::SCENARIO, &files, (FindFlags)0x41);
        for (unsigned int i = 0; i < files.size(); i++) {
            FilePath path(StoragePoint::SCENARIO, files[i].name.cString());
            ref_ptr<GameFileInfo> info[1] = {NULL};
            info[0] = NULL;
            bool read = extension.pointer->readFileInfo(path, &info[0]);
            if (read && DlcPackage::getLowestSubscriptionState(info[0].pointer->m_packages) >= minimum)
                found.push_back(info[0]);
        }
    }
    return found;
}

// 0x5eab10
// The scenario of a real-world random map: the file of the map's name with
// one of the scenarios' extensions, in the map's storage point, the first
// that is there and reads. The packages are not looked at. The executable
// passes the path's description to the formatted failure as a String object
// (12 bytes through the "..."); the browser's compiler cannot pass a class
// that way, so its text goes, which is what "%s" reads.
Result ScenarioFileType::findScenarioOfMap(ref_ptr<GameFileInfo> *scenario, const FilePath &mapFile,
                                           const std::vector<ref_ptr<DlcPackage>> &packages)
{
    String resolved = mapFile.Resolve();
    StoragePoint point = mapFile.m_storagePoint;
    String name = GetBaseName(resolved);
    for (const ref_ptr<GameFileExtension> &extension : m_extensions) {
        FilePath candidate(point, name + extension.pointer->m_extension.cString());
        if (candidate.exists()) {
            ref_ptr<GameFileInfo> info;
            if (extension.pointer->readFileInfo(candidate, &info)) {
                *scenario = info;
                return Result("", 0);
            }
        }
    }
    return Result(0, "", 0, "Real world map scenario file not found for random map file: %s\n",
                  mapFile.getDescription().cString());
}

// 0x5eadd0
// No data set and no packages at first; the packages' own content
// replaces them, or its failure is the result.
// 0.85: frame slots, and the executable builds the list's address for
// resolveDependencies in a slot it pushes (push ecx; mov [esp], ...), as
// for an argument of a class type; the same calls, tests and stores.
// 0.900 with the options made as a one-element array
// (lever ag: the executable keeps them at [ebp-0x14], under the cookie).
Result ScenarioFileExtension::createDlcOptions(ref_ptr<const DlcOptions> *options)
{
    std::vector<ref_ptr<DlcPackage>> dependencies;
    RESULT_CHECK(resolveDependencies(&dependencies));
    ref_ptr<DlcOptions> created[1] = {new DlcOptions(ref_ptr<const GameDataSet>(), std::vector<ref_ptr<DlcPackage>>())};
    RESULT_CHECK(DlcOptions::createFromPackages(dependencies, &created[0]));
    *options = created[0].pointer;
    return Result("", 0);
}

// 0x5eb0b0
// 0.757 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// The file's version: four characters ("1.21") read as a number. A file
// of 1.02 or before holds no header: its content is the extension's
// packages'; a later one's header (ScenarioFileHeader) is read for it. The
// info is made of those packages, the path, the extension and what the file
// system knows of the file.
// 0.71: the same calls, tests and stores in order; the frame's slots differ
// throughout (the executable's is 8 bytes larger) and it passes
// createDlcOptions its pointer as it does in createDlcOptions (above).
// Two attempts (the test's sense flipped is worse); left. The
// executable's file pointer sits at [ebp-0x18], a word below this build's,
// under something at [ebp-0x14]; the file, the version and the details as
// one-element arrays (levers ag, ba) give 0.673-0.698. The
// file and the options (the executable's [ebp-0x18] and [ebp-0x14], each
// cleared twice) as one-element arrays made from NULL and cleared again:
// 0.749 (0.715 as plain arrays, which this build makes through the
// compiler's vector constructor helper); this build still destroys them
// through its vector destructor helper (the same releases).
Result ScenarioFileExtension::readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info)
{
    ref_ptr<RgeFile> file[1] = {NULL};
    file[0] = NULL;
    RESULT_CHECK(RgeFile::openRead(&file[0], path));
    RgeStream stream(file[0], 1);
    int scenarioFileVersion = 0;
    RESULT_CHECK(SRead("", 0, "& scenarioFileVersion", &stream, &scenarioFileVersion));
    float version = (float)atof(versionText(scenarioFileVersion).cString());
    String extension = path.getExtension();
    ref_ptr<const DlcOptions> options[1] = {NULL};
    options[0] = NULL;
    if (version <= 1.02f) {
        RESULT_CHECK(createDlcOptions(&options[0]));
    } else {
        ScenarioFileHeader header;
        RESULT_CHECK(header.read(&stream, extension));
        options[0] = header.mrefDlcOptions;
    }
    TFileDetails details = TFileDetails();
    RESULT_CHECK(path.getInfo(&details));
    *info = new GameFileInfo(options[0].pointer->m_packages, path, this, details);
    return Result("", 0);
}

// 0x5eb790
Result ScenarioFileExtension_Aoe2Scenario::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    return Result("", 0, "unified scenario extension must embed package dependencies");
}

// 0x5ea5b0
// Same 0.87: the same calls; the template's checks' frame slots.
template
Result GameFileType::FindExtension<ScenarioFileExtension>(const String &text, ref_ptr<ScenarioFileExtension> *extension);

// 0x5eb7f0
// The Age of Kings.
Result ScenarioFileExtension_Scn::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0)};
    return Result("", 0);
}

// 0x5eb8d0
// The Age of Kings, The Conquerors and The Forgotten on the expansions' data
// set.
Result ScenarioFileExtension_Scx2::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(2), GetPackage(3), GetPackage(4)};
    return Result("", 0);
}

// 0x5eba00
// The Age of Kings and The Conquerors.
Result ScenarioFileExtension_Scx::resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies)
{
    *dependencies = {GetPackage(0), GetPackage(1)};
    return Result("", 0);
}

// 0x5ebb10
// The size goes on as 32 bits.
Result ScenarioFileType::readScenario(ref_ptr<RefCounted> *scenario, const FilePath &file)
{
    unsigned long long size;
    RESULT_CHECK(g_fileSystem->GetFileSize(file, &size));
    RESULT_CHECK(createScenarioServer(NULL, 0, scenario, file, 0, (unsigned int)size, file.getExtension()));
    return Result("", 0);
}

// 0x5ebd30
Result ScenarioFileType::createScenarioServer(Campaign *campaign, int index, ref_ptr<RefCounted> *scenario, FilePath path,
                                              int offset, unsigned int size, const String &extension)
{
    Result result;
    *scenario = new ScenarioServer(result, campaign, index, std::move(path), offset, size, extension);
    return result;
}

// 0x5ebed0
// The name made a path in SCENARIO; the game writes its scenario there.
Result ScenarioFileType::save(const String &fileName)
{
    return g_game->saveScenario(FilePath(StoragePoint::SCENARIO, fileName));
}
