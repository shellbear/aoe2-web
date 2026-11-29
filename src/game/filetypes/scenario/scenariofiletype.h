// scenariofiletype.h: the kind of file of scenarios and its extensions:
// ".scn", ".scx", ".scx2" and ".aoe2scenario" (the default one), all in
// SCENARIO.
//
// Original path: game/filetypes/scenario/scenariofiletype.cpp (the
// Definitive Edition's binary passes Game/FileTypes/Scenario/
// ScenarioFileType.cpp). The class names are from RTTI. The extensions'
// constructors are inline: the kind's constructor expands them. Unlike the
// other kinds' extensions, these take their text and description by
// reference. Partly reconstructed (scenariofiletype.cpp).

#pragma once

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/uniquefile.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/gamefiletype.h"

class Campaign;
class DlcOptions;
class DlcPackage;

class ScenarioFileExtension : public GameFileExtension {
public:
    ScenarioFileExtension(GameFileType *type, const String &extension,
                          const LocalizedString &description);      // 0x5ea160

    Result readFileInfo(const FilePath &path, ref_ptr<GameFileInfo> *info) override;          // slot 2, 0x5eb0b0
    // The game's data packages a scenario needs.
    virtual Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) = 0;   // slot 5
    // 0x5eadd0: the content of the packages the extension's scenarios need
    // (resolveDependencies), for a file too old to hold its own.
    Result createDlcOptions(ref_ptr<const DlcOptions> *options);
};

class ScenarioFileExtension_Scn : public ScenarioFileExtension {
public:
    ScenarioFileExtension_Scn(GameFileType *type) : ScenarioFileExtension(type, ".scn", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;        // 0x5eb7f0

    static const LocalizedString s_description;                     // 0xaadb80
};

class ScenarioFileExtension_Scx : public ScenarioFileExtension {
public:
    ScenarioFileExtension_Scx(GameFileType *type) : ScenarioFileExtension(type, ".scx", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;        // 0x5eba00

    static const LocalizedString s_description;                     // 0xaadb94
};

class ScenarioFileExtension_Scx2 : public ScenarioFileExtension {
public:
    ScenarioFileExtension_Scx2(GameFileType *type) : ScenarioFileExtension(type, ".scx2", s_description) {}
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;        // 0x5eb8d0

    static const LocalizedString s_description;                     // 0xaadba8
};

// The unified scenario: its dependencies are in the file.
class ScenarioFileExtension_Aoe2Scenario : public ScenarioFileExtension {
public:
    ScenarioFileExtension_Aoe2Scenario(GameFileType *type)
        : ScenarioFileExtension(type, ".aoe2scenario", s_description)
    {
    }
    Result resolveDependencies(std::vector<ref_ptr<DlcPackage>> *dependencies) override;        // 0x5eb790

    static const LocalizedString s_description;                     // 0xaadbbc
};

class ScenarioFileType : public GameFileType {
public:
    // Makes its four extensions. (The deleting destructor, 0x5e1d10, is the
    // compiler's, folded with RandomMapFileType's.)
    ScenarioFileType();                                             // 0x5ea230

    std::vector<ref_ptr<GameFileInfo>> findFiles(int unk) override; // slot 2, 0x5ea760
    // Slot 3, 0x5ebed0: the game's scenario (the editor's) written into a
    // file of the name in SCENARIO (Game::saveScenario).
    Result save(const String &fileName) override;

    // 0x5eab10: the scenario a real-world random map file plays (the
    // packages are not looked at).
    Result findScenarioOfMap(ref_ptr<GameFileInfo> *scenario, const FilePath &mapFile,
                             const std::vector<ref_ptr<DlcPackage>> &packages);
    // 0x5ebd30: the scenario server of a scenario read from a part of a file
    // (a campaign's and the scenario's index in it, else none).
    Result createScenarioServer(Campaign *campaign, int index, ref_ptr<RefCounted> *scenario, FilePath path, int offset,
                                unsigned int size, const String &extension);
    // 0x5ebb10: reads a scenario's file (the setup screen's chosen
    // scenario, a random map's real world scenario), when the file system
    // can tell its size.
    Result readScenario(ref_ptr<RefCounted> *scenario, const FilePath &file);
};

// The kind (0xaf273c), made by Engine::create.
extern ref_ptr<ScenarioFileType> g_scenarioFileType;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ScenarioFileExtension) == 0x40, "");
static_assert(sizeof(ScenarioFileType) == 0x34, "");
#endif
