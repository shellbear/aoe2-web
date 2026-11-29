// campaign.h: a campaign's file read (Campaign, by RTTI): its name, its
// scenarios (game/campaign/campaignscenario.h), the packages it needs and the
// data of its map screen: its images and where the button of each scenario
// goes.
//
// Original path: game/campaign/campaign.cpp, the path the constructor passes
// for its log; campaign.h is provisional. The class names are from RTTI
// (Campaign, ReflectClass<MapScreenData>, ReflectClass<ScenarioMapData>); the
// member names of the map screen's data (x and y among them) are the ones the
// reflection registers (game/campaign/campaign.cpp), the others are ours.
// Partly reconstructed: the reading of a campaign's file, MapScreenData's
// constructor and the registrations; only what they use is declared.

#pragma once

#include <stddef.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/campaign/campaignscenario.h"

class DlcCampaign;
class DlcPackage;
class Game;
class RgeFile;
class ScreenPanel;

// The button of one scenario on the map.
class ScenarioMapData {
public:
    void setScenarioName(const String &value) { m_scenarioName = value; }
    String &getScenarioName() { return m_scenarioName; }
    const String &getScenarioName() const { return m_scenarioName; }
    void setX(const int &value) { m_x = value; }
    int &getX() { return m_x; }
    const int &getX() const { return m_x; }
    void setY(const int &value) { m_y = value; }
    int &getY() { return m_y; }
    const int &getY() const { return m_y; }
    void setRolloverDetails(const String &value) { m_rolloverDetails = value; }
    String &getRolloverDetails() { return m_rolloverDetails; }
    const String &getRolloverDetails() const { return m_rolloverDetails; }

    String m_scenarioName;    // +0x0, "ScenarioName"
    int m_x;                  // +0xc, "x"
    int m_y;                  // +0x10, "y"
    String m_rolloverDetails; // +0x14, "RolloverDetails"
};

class MapScreenData {
public:
    // Every text empty, no buttons; the number of unlocked scenarios is left
    // as it is (ReflectClass<MapScreenData>::create, 0x54d860, calls it too).
    MapScreenData();                                    // 0x54b650

    void setButtonPlacementInfo(const std::vector<ScenarioMapData> &value) { m_buttonPlacementInfo = value; }
    std::vector<ScenarioMapData> &getButtonPlacementInfo() { return m_buttonPlacementInfo; }
    const std::vector<ScenarioMapData> &getButtonPlacementInfo() const { return m_buttonPlacementInfo; }
    void setMenuBannerFileName(const String &value) { m_menuBannerFileName = value; }
    String &getMenuBannerFileName() { return m_menuBannerFileName; }
    const String &getMenuBannerFileName() const { return m_menuBannerFileName; }
    void setBackgroundImageFileName(const String &value) { m_backgroundImageFileName = value; }
    String &getBackgroundImageFileName() { return m_backgroundImageFileName; }
    const String &getBackgroundImageFileName() const { return m_backgroundImageFileName; }
    void setMouseUpBorderImageFileName(const String &value) { m_mouseUpBorderImageFileName = value; }
    String &getMouseUpBorderImageFileName() { return m_mouseUpBorderImageFileName; }
    const String &getMouseUpBorderImageFileName() const { return m_mouseUpBorderImageFileName; }
    void setMouseDownBorderImageFileName(const String &value) { m_mouseDownBorderImageFileName = value; }
    String &getMouseDownBorderImageFileName() { return m_mouseDownBorderImageFileName; }
    const String &getMouseDownBorderImageFileName() const { return m_mouseDownBorderImageFileName; }
    void setMouseOverBorderImageFileName(const String &value) { m_mouseOverBorderImageFileName = value; }
    String &getMouseOverBorderImageFileName() { return m_mouseOverBorderImageFileName; }
    const String &getMouseOverBorderImageFileName() const { return m_mouseOverBorderImageFileName; }
    void setUnlockedScenarios(const int &value) { m_unlockedScenarios = value; }
    int &getUnlockedScenarios() { return m_unlockedScenarios; }
    const int &getUnlockedScenarios() const { return m_unlockedScenarios; }

    std::vector<ScenarioMapData> m_buttonPlacementInfo; // +0x0, "ButtonPlacementInfo"
    String m_menuBannerFileName;                        // +0xc, "MenuBannerFileName"
    String m_backgroundImageFileName;                   // +0x18, "BackgroundImageFileName"
    String m_mouseUpBorderImageFileName;                // +0x24, "MouseUpBorderImageFileName"
    String m_mouseDownBorderImageFileName;              // +0x30, "MouseDownBorderImageFileName"
    String m_mouseOverBorderImageFileName;              // +0x3c, "MouseOverBorderImageFileName"
    int m_unlockedScenarios;                            // +0x48, "UnlockedScenarios"
};

// 0x90 bytes. The destructor is the compiler's (0x54b970 deleting).
class Campaign : public RefCounted {
public:
    // Reads the file of a path for a campaign: its version, the packages it
    // needs (in the file from version 2.00 on, else the extension's), its
    // name, its scenarios, and the mod whose folder has it. A campaign of the
    // custom campaigns' folder reads its map screen from the JSON file of
    // its name, if there is one. A failure goes into `result` and ends the
    // reading, what was read kept.
    Campaign(Result &result, const FilePath &path, DlcCampaign *owner);  // 0x54a8f0
    // 0x54a5a0: the campaign editor's: a campaign of a name made of the
    // scenario files given (each entry named after its file) and the
    // packages they need, written at its path at once. A campaign of no
    // scenarios, or of no packages, fails into `result` unwritten.
    Campaign(Result &result, const FilePath &path, const String &name, const std::vector<FilePath> &scenarioFiles,
             const std::vector<ref_ptr<DlcPackage> > &dependencies);
    // Its name (the same bytes as PlayerNameDropDownDataRealPerson's
    // getName, which the linker folded them with at 0x605a70).
    String getName() const;
    // 0x54e2e0: the packages it needs (out of line, in campaign.cpp).
    const std::vector<ref_ptr<DlcPackage> > &getDependencies() const;
    // 0x54e330: the scenario server of its scenario of an index (from 0)
    // into `server`.
    Result createScenarioServer(ref_ptr<RefCounted> *server, int index);
    // 0x54ce00: the screen of its campaign of the packages, null for a player's
    // own. 0x54d7c0: the screen of that campaign's group, or the campaigns'
    // menu for a player's own. A game's end opens both, over the main menu.
    ScreenPanel *createCampaignScreen(Game *game);
    ScreenPanel *createMenuScreen(Game *game);
    // 0x54ce20: the campaign's file written at its path, as version 2.00
    // has it, with its scenarios' files in it (the campaign editor's save).
    Result write();
    // 0x54df30: the scenario of an index (from 0) written out of the
    // campaign's file into a file of its name in the scenarios' place (the
    // campaign editor's extraction).
    Result extractScenario(int index);
    // 0x54e580: the campaign's file opened on the data of its scenario of an
    // index, and that scenario's file's extension; "Invalid scenario index"
    // past the last.
    Result openScenarioFile(ref_ptr<RgeFile> *file, unsigned int index, String *extension);

    String m_name;                                          // +0x8
    std::vector<ref_ptr<CampaignScenario> > m_scenarios;    // +0x14, one per scenario of the file
    FilePath m_path;                                        // +0x20
    std::vector<ref_ptr<DlcPackage> > m_dependencies;       // +0x30, the packages it needs
    DlcCampaign *m_owner;                                   // +0x3c
    ModPackage *m_mod;                                     // +0x40, the mod the file is in, or NULL
    MapScreenData m_mapScreen;                              // +0x44
};

// Register the classes with the reflection (0x54ebe0, 0x54f150).
void registerMapScreenData();
void registerScenarioMapData();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioMapData, m_scenarioName) == 0x0, "");
static_assert(offsetof(ScenarioMapData, m_x) == 0xc, "");
static_assert(offsetof(ScenarioMapData, m_y) == 0x10, "");
static_assert(offsetof(ScenarioMapData, m_rolloverDetails) == 0x14, "");
static_assert(sizeof(ScenarioMapData) == 0x20, "");
static_assert(offsetof(MapScreenData, m_buttonPlacementInfo) == 0x0, "");
static_assert(offsetof(MapScreenData, m_menuBannerFileName) == 0xc, "");
static_assert(offsetof(MapScreenData, m_backgroundImageFileName) == 0x18, "");
static_assert(offsetof(MapScreenData, m_mouseUpBorderImageFileName) == 0x24, "");
static_assert(offsetof(MapScreenData, m_mouseDownBorderImageFileName) == 0x30, "");
static_assert(offsetof(MapScreenData, m_mouseOverBorderImageFileName) == 0x3c, "");
static_assert(offsetof(MapScreenData, m_unlockedScenarios) == 0x48, "");
static_assert(sizeof(MapScreenData) == 0x4c, "");
static_assert(offsetof(Campaign, m_name) == 0x8, "");
static_assert(offsetof(Campaign, m_scenarios) == 0x14, "");
static_assert(offsetof(Campaign, m_path) == 0x20, "");
static_assert(offsetof(Campaign, m_dependencies) == 0x30, "");
static_assert(offsetof(Campaign, m_owner) == 0x3c, "");
static_assert(offsetof(Campaign, m_mod) == 0x40, "");
static_assert(offsetof(Campaign, m_mapScreen) == 0x44, "");
static_assert(sizeof(Campaign) == 0x90, "");
#endif
