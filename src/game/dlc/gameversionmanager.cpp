// gameversionmanager.cpp: the game's versions, data sets and packages
// (gameversionmanager.h). Partly reconstructed: the members of the manager
// are written; the code of the other classes the file holds copies of is not.
// The data sets, packages, civilizations, maps, units, Steam applications and
// campaigns setup makes are reconstructed in their own files
// (game/dlc/gamedataset.h, dlcpackage.h, civilization.h, dlccampaign.h,
// game/campaign/olddlccampaign.h, newdlccampaign.h,
// game/settings/mapinfo.h, unit.h, game/steamapps.h).
//
// Original path: not known; game/dlc/gameversionmanager.cpp is provisional.
// The file lies among the files of game/dlc/: game/dlc/gamedataset.cpp (the
// path its checks pass) ends in front of it with three functions of
// GameDataSet's (0x5d6fb0 to 0x5d7360: the setter of a kind's extension, the
// icon with an overlay, and the std::vector<const char *>::emplace_back that
// only the latter calls), and the constructor of DlcPackageUnit (0x5dc0a0)
// starts the next file. The compiler emits a file's functions in the order
// of their decorated names: here the function templates (`??$`,
// from 0x5d7390), the constructors and operators (`??0` to `??A`), the members
// with a capital initial, the standard library's `?_` members, and the
// members with a small one (to 0x5dc094). The static initialisers 297 to 299
// (0x41c880 to 0x41cb60) make its statics; its initialised data runs
// from 0xaad890 (s_kingsName) to 0xaad92c, its zero-filled data includes the
// manager (0xaf2690) and the tables at 0xaf2694 and 0xaf26a0.
//
// The file runs from 0x5d7390 to 0x5dc0a0. In it but not written here:
//   0x5d7390 to 0x5d7d90,  instances of the standard library's templates
//   0x5d81a0, 0x5d84e0     (the nodes, inserting and rehashing of the
//   to 0x5d8690           std::unordered_maps, the constructors of the
//                          std::vectors from lists, std::vector<FilePath>'s
//                          _Tidy)
//   0x5d7f80, 0x5d7fe0     LocalizedString's constructors (of a text number
//                          and of a key) and ui::Rect's (0x5d8050), inline
//                          in their headers: setup inlines them until the
//                          compiler's budget for inlining in one function
//                          runs out, then calls these copies
// The setters of the maps of the campaigns, their groups and scenarios (a
// key's value) are inline in game/dlc/dlccampaign.h; the ones setup calls
// more than once are kept out of line here (0x5d8750, 0x5d8840, 0x5d8930,
// named below; the compiler expands an inline function called once in a
// file, not one called more often).

#include "game/dlc/gameversionmanager.h"

#include <stdlib.h>
#include <string.h>

#include <array>
#include <unordered_map>
#include <utility>
#include <vector>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/steam/steamapp.h"
#include "engine/strings/strings.h"
#include "game/campaign/newdlccampaign.h"
#include "game/campaign/olddlccampaign.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlccampaign.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/mapinfo.h"
#include "game/steamapps.h"
#include "unit.h"

// Defined here.

// 0x41c880 (static initialiser 297)
// The name of The Age of Kings's packages: text 9201 (statically
// initialised; the static initialiser 297 registers its destructor).
static LocalizedString s_kingsName(9201);

// The keys of the packages' names and of the achievements for finishing the
// campaigns (0xaad8a4 to 0xaad928, in this order, behind s_kingsName). They
// are variables: the code reads them from memory.
static const char *s_conquerorsNameKey = "IDS_DLCPACKAGE_NAME_CONQUERORS";
static const char *s_forgottenBaseNameKey = "IDS_DLCPACKAGE_NAME_FORGOTTENBASE";
static const char *s_forgottenNameKey = "IDS_DLCPACKAGE_NAME_DLC1";
static const char *s_africanKingdomsNameKey = "IDS_DLCPACKAGE_NAME_DLC2";
static const char *s_riseOfTheRajasNameKey = "IDS_DLCPACKAGE_NAME_DLC3";
static const char *s_wallaceAchievement = "ACHIEVEMENT_CAMPAIGN_WALLACE_COMPLETED";
static const char *s_joanOfArcAchievement = "ACHIEVEMENT_CAMPAIGN_JOANARC_COMPLETED";
static const char *s_saladinAchievement = "ACHIEVEMENT_CAMPAIGN_SALADIN_COMPLETED";
static const char *s_khanAchievement = "ACHIEVEMENT_CAMPAIGN_KHAN_COMPLETED";
static const char *s_barbarossaAchievement = "ACHIEVEMENT_CAMPAIGN_BARBAROSSA_COMPLETED";
static const char *s_attilaAchievement = "ACHIEVEMENT_CAMPAIGN_ATTILA_COMPLETED";
static const char *s_elCidAchievement = "ACHIEVEMENT_CAMPAIGN_ELCID_COMPLETED";
static const char *s_montezumaAchievement = "ACHIEVEMENT_CAMPAIGN_MONTEZUMA_COMPLETED";
static const char *s_conquerorsAchievement = "ACHIEVEMENT_CAMPAIGN_CONQUERERS_COMPLETED";
static const char *s_alaricAchievement = "ACHIEVEMENT_CAMPAIGN_ALARIC_COMPLETED";
static const char *s_draculaAchievement = "ACHIEVEMENT_CAMPAIGN_DRACULA_COMPLETED";
static const char *s_bariAchievement = "ACHIEVEMENT_CAMPAIGN_BARI_COMPLETED";
static const char *s_sforzaAchievement = "ACHIEVEMENT_CAMPAIGN_SFORZA_COMPLETED";
static const char *s_elDoradoAchievement = "ACHIEVEMENT_CAMPAIGN_ELDORADO_COMPLETED";
static const char *s_prithvirajAchievement = "ACHIEVEMENT_CAMPAIGN_PRITHVIRAJ_COMPLETED";
static const char *s_battlesOfTheForgottenAchievement = "ACHIEVEMENT_CAMPAIGN_BATTLES_FORGOTTEN_COMPLETED";
static const char *s_berberAchievement = "ACHIEVEMENT_CAMPAIGN_BERBER_COMPLETED";
static const char *s_malianAchievement = "ACHIEVEMENT_CAMPAIGN_MALIAN_COMPLETED";
static const char *s_portugueseAchievement = "ACHIEVEMENT_CAMPAIGN_PORTUGUESE_COMPLETED";
static const char *s_ethiopianAchievement = "ACHIEVEMENT_CAMPAIGN_ETHIOPIAN_COMPLETED";
static const char *s_khmerAchievement = "ACHIEVEMENT_CAMPAIGN_KHMER_COMPLETED";
static const char *s_malayAchievement = "ACHIEVEMENT_CAMPAIGN_MALAY_COMPLETED";
static const char *s_burmeseAchievement = "ACHIEVEMENT_CAMPAIGN_BURMESE_COMPLETED";
static const char *s_vietnameseAchievement = "ACHIEVEMENT_CAMPAIGN_VIETNAMESE_COMPLETED";
static const char *s_allKingsCampaignsAchievement = "ACHIEVEMENT_ALL_AOK_CAMPAIGNS_COMPLETED";
static const char *s_allConquerorsCampaignsAchievement = "ACHIEVEMENT_ALL_AOC_CAMPAIGNS_COMPLETED";
static const char *s_allForgottenCampaignsAchievement = "ACHIEVEMENT_ALL_FORGOTTEN_CAMPAIGNS_COMPLETED";
static const char *s_allAfricanCampaignsAchievement = "ACHIEVEMENT_ALL_AFRICAN_CAMPAIGNS_COMPLETED";
static const char *s_allRajasCampaignsAchievement = "ACHIEVEMENT_ALL_RISE_OF_THE_RAJA_CAMPAIGNS_COMPLETED";

GameVersionManager *g_gameVersionManager;

// 0x41c8d0 (static initialiser 298)
// The versions and their names (the static initialiser 298). Nothing reads
// the table.
static std::vector<std::pair<GameVersion, const char *>> s_versionNames = {
    {GAME_VERSION_2_3, "2.3"},   {GAME_VERSION_2_4, "2.4"},   {GAME_VERSION_2_5, "2.5"},
    {GAME_VERSION_2_4A, "2.4a"}, {GAME_VERSION_2_6, "2.6"},   {GAME_VERSION_2_6F, "2.6F"},
    {GAME_VERSION_2_7, "2.7"},   {GAME_VERSION_2_8, "2.8"},   {GAME_VERSION_2_9, "2.9"},
    {GAME_VERSION_3_0, "3.0"},   {GAME_VERSION_3_1, "3.1"},   {GAME_VERSION_3_2, "3.2"},
    {GAME_VERSION_3_3, "3.3"},   {GAME_VERSION_3_4, "3.4"},   {GAME_VERSION_3_5, "3.5"},
    {GAME_VERSION_3_6, "3.6"},   {GAME_VERSION_3_6A, "3.6a"}, {GAME_VERSION_3_7, "3.7"},
    {GAME_VERSION_3_8, "3.8"},   {GAME_VERSION_3_9, "3.9"},   {GAME_VERSION_4_0, "4.0"},
    {GAME_VERSION_4_1, "4.1"},   {GAME_VERSION_4_2, "4.2"},   {GAME_VERSION_4_3, "4.3"},
    {GAME_VERSION_4_3A, "4.3a"}, {GAME_VERSION_4_4, "4.4"},   {GAME_VERSION_4_5, "4.5"},
    {GAME_VERSION_4_6, "4.6"},   {GAME_VERSION_4_7, "4.7"},   {GAME_VERSION_4_8, "4.8"},
    {GAME_VERSION_4_9, "4.9"},   {GAME_VERSION_5_0, "5.0"},   {GAME_VERSION_5_1, "5.1"},
    {GAME_VERSION_5_1A, "5.1a"}, {GAME_VERSION_5_2, "5.2"},   {GAME_VERSION_5_3, "5.3"},
    {GAME_VERSION_5_4, "5.4"},   {GAME_VERSION_5_5, "5.5"},   {GAME_VERSION_5_6, "5.6"},
    {GAME_VERSION_5_7, "5.7"},   {GAME_VERSION_5_8, "5.8"},
};

// The files of a data set.
enum DataSetFile {
    DATA_FILE = 0,          // the game's data, in the storage point DAT
    DATA_FOLDER = 1,        // the folder of its graphics (in resources\_common\drs\)
    DESCRIPTION = 2,        // the key of its description
    ICON = 3,               // its icon, in TEXTURES
    SPRITE_EDITS = 4,       // the edits of the sprites (resources\_common\dat; BaseWorld::initSprites)
    AI_GAME = 5,            // the symbol of the game for the AI's scripts
    RANDOM_MAP_LIST = 6,    // of the random maps (no file of this name in the data)
};

// 0x41cb60 (static initialiser 299)
// The files of the two data sets: The Conquerors' and the expansions' (the
// static initialiser 299).
static std::unordered_map<DataSetFile, const char *> s_dataSetFiles[2] = {
    {
        {DATA_FILE, "empires2_x1_p1.dat"},
        {DATA_FOLDER, "gamedata_x1"},
        {DESCRIPTION, "IDS_GAME_DATA_SET_DESCRIPTION_CONQUERORS"},
        {ICON, "ui\\hd-icon-16x16.png"},
        {SPRITE_EDITS, "tr_spred.txt"},
        {AI_GAME, "UP-GAME-AGE2-X1"},
        {RANDOM_MAP_LIST, "random-map-base.txt"},
    },
    {
        {DATA_FILE, "empires2_x2_p1.dat"},
        {DATA_FOLDER, "gamedata_x2"},
        {DESCRIPTION, "IDS_GAME_DATA_SET_DESCRIPTION_FORGOTTEN"},
        {ICON, "ui\\dlc-icon-16x16.png"},
        {SPRITE_EDITS, "tr_spred_x2.txt"},
        {AI_GAME, "UP-GAME-AGE2-X2"},
        {RANDOM_MAP_LIST, "random-map-dlc.txt"},
    },
};

// The text of a number in the player's language, or "" (written out as
// main.cpp has it; the original's helper is not known).
static inline const char *localizedText(int number)
{
    _itoa_s(number, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// ref_ptr's inline members (engine/core/refcounted.h) that setup calls out
// of line once the compiler's budget for inlining runs out (0x5d8ac0): the
// constructor from a pointer and the assignment. The code is the same for
// every T; setup's first calls are for packages.

// 0x5d7c10
template
ref_ptr<DlcPackage>::ref_ptr(DlcPackage *object);

// 0x5d7dd0
// The version as the main menu shows it: text 9242 with "5.8.<the build
// Steam has installed>" (the format's two other "%s" are empty).
GameVersionManager::GameVersionManager()
    : m_versionText(localizedText(9242), String("%d.%d%s.%d%s", 5, 8, "", SteamApps()->GetAppBuildId(), "").cString())
{
}

// 0x5d8170
template
ref_ptr<DlcPackage> &ref_ptr<DlcPackage>::operator=(const ref_ptr<DlcPackage> &other);

// 0x5d8290
GameDataSet *GameVersionManager::GetCurrentDataSet()
{
    return m_dataSets[1].pointer->GetSubscriptionState() != SteamApp::INSTALLED ? m_dataSets[0].pointer
                                                                                 : m_dataSets[1].pointer;
}

// 0x5d82b0
GameDataSet *GameVersionManager::GetDefaultDataSet()
{
    int id = 0;
    return g_dataSets.Find(id);
}

// 0x5d82f0
// A mod replaces the data set whose data file it has: the first of the two.
void GameVersionManager::RefreshModDataSets()
{
    unsigned int count = g_modManager->m_mods.size();
    for (unsigned int i = 0; i < count; i++) {
        ModPackage *mod = g_modManager->getMod(i);
        if (mod == NULL || !mod->hasDataFile())
            continue;
        for (unsigned int set = 0; set < 2; set++) {
            if (mod->hasFile(StoragePoint::DAT, String(s_dataSetFiles[set][DATA_FILE]))) {
                m_dataSets[set].pointer->AddMod(mod);
                break;
            }
        }
    }
}

// 0x5d8750 (also a group's flags', the same code folded by the linker)
template
void TYPE_5d8750<DlcCampaignFlag, bool>::set(DlcCampaignFlag key, const bool &value);

// 0x5d8840
template
void TYPE_5d8750<DlcCampaignScenarioFlag, bool>::set(DlcCampaignScenarioFlag key, const bool &value);

// 0x5d8930
template
void TYPE_5d8750<DlcCampaignGroupValue, int>::set(DlcCampaignGroupValue key, const int &value);

// 0x5d8a20
GameVersion GameVersionManager::getVersion()
{
    return GAME_VERSION_5_8;
}

// 0x5d8a30
// Same code (same 0.97) but for a local the binary zeroes on entry and four
// more unwind states, which an inlined call whose result is dropped would
// leave (TODO(decomp): not identified).
void GameVersionManager::setAchievement(ref_ptr<DlcCampaign> campaign, const char *achievement)
{
    campaign.pointer->m_achievement = achievement;
}

// 0x5d8ac0
// The same calls in the same order as the binary (same 0.76). The counted
// pointers are made of their new objects (ref_ptr's constructor from a
// pointer, engine/core/refcounted.h; 0x5d7c10 is its copy kept out of line)
// and the texts and rectangles with the constructors of LocalizedString and
// ui::Rect (engine/reflect/pending.h; 0x5d7f80, 0x5d7fe0, 0x5d8050). What is
// left:
// - The compiler stops inlining in a function past a budget: from Joan of
//   Arc's scenario on, the binary calls the out-of-line copies of String's,
//   FilePath's, LocalizedString's, ui::Rect's, std::vector's and ref_ptr's
//   inline members, this build only some of them and later. Where the budget
//   runs out depends on the inline functions of headers that are not
//   reconstructed yet (the campaigns' setters, game/dlc/dlccampaign.h, are
//   expanded where setup calls them once and called otherwise, as in the
//   binary); the stack frame is laid out differently too.
// The first divergence is register choice (the executable
// reloads the expansions' data set from its frame slot before each
// addCompatiblePackage, this build keeps it in a register); the calls then
// match up to the out-of-line ref_ptr constructor (0x5d7c10, 7 calls there,
// none here) and assignment (0x5d8170, 5): the budget above. A glue
// function (bar 0.90); not tried further.
//
// The data sets first, then the packages, each with what it brings, and the
// campaigns of each. The three packages of the expansions' data set that
// hold no expansion (2 and 3) give the owners of an expansion the base game
// and The Conquerors on that data set. The campaigns of the later
// expansions are read from their packages' folders; a failure to read them
// is returned as it is.
Result GameVersionManager::setup()
{
    DataSetFileExtensions conquerorsExtensions;
    conquerorsExtensions.defineExtension(0, ".ai");
    conquerorsExtensions.defineExtension(1, ".per");
    conquerorsExtensions.defineExtension(2, ".dat");
    ref_ptr<GameDataSet> conquerorsDataSet = new GameDataSet(
        0, s_dataSetFiles[0][DATA_FILE], s_dataSetFiles[0][DATA_FOLDER],
        s_dataSetFiles[0][DESCRIPTION],
        FilePath(StoragePoint::TEXTURES, s_dataSetFiles[0][ICON]), conquerorsExtensions,
        5, s_dataSetFiles[0][SPRITE_EDITS], s_dataSetFiles[0][AI_GAME],
        s_dataSetFiles[0][RANDOM_MAP_LIST], 500, "AOEIIHD_x2", 42);
    conquerorsDataSet.pointer->setVictoryMusic(FilePath(StoragePoint::SOUND_STREAM, "won1.mp3"));
    conquerorsDataSet.pointer->setSecondVictoryMusic(FilePath(StoragePoint::SOUND_STREAM, "won2.mp3"));
    conquerorsDataSet.pointer->setDefeatMusic(FilePath(StoragePoint::SOUND_STREAM, "lost.mp3"));
    m_dataSets[0] = conquerorsDataSet;

    DataSetFileExtensions expansionsExtensions;
    expansionsExtensions.defineExtension(0, ".ai2");
    expansionsExtensions.defineExtension(1, ".per2");
    expansionsExtensions.defineExtension(2, ".dat");
    expansionsExtensions.addExtension(0, ".ai");
    expansionsExtensions.addExtension(1, ".per");
    ref_ptr<GameDataSet> expansionsDataSet = new GameDataSet(
        1, s_dataSetFiles[1][DATA_FILE], s_dataSetFiles[1][DATA_FOLDER],
        s_dataSetFiles[1][DESCRIPTION],
        FilePath(StoragePoint::TEXTURES, s_dataSetFiles[1][ICON]), expansionsExtensions,
        6, s_dataSetFiles[1][SPRITE_EDITS], s_dataSetFiles[1][AI_GAME],
        s_dataSetFiles[1][RANDOM_MAP_LIST], 500, "AOEIIHD_x2", 100);
    expansionsDataSet.pointer->addCompatiblePackage(3);
    expansionsDataSet.pointer->addCompatiblePackage(5);
    expansionsDataSet.pointer->addCompatiblePackage(6);
    expansionsDataSet.pointer->addCompatiblePackage(0);
    expansionsDataSet.pointer->addCompatiblePackage(4);
    expansionsDataSet.pointer->addCompatiblePackage(1);
    expansionsDataSet.pointer->addCompatiblePackage(2);
    expansionsDataSet.pointer->setVictoryMusic(FilePath(StoragePoint::SOUND_STREAM, "won1_x2.mp3"));
    expansionsDataSet.pointer->setSecondVictoryMusic(FilePath(StoragePoint::SOUND_STREAM, "won2_x2.mp3"));
    expansionsDataSet.pointer->setDefeatMusic(FilePath(StoragePoint::SOUND_STREAM, "lost_x2.mp3"));
    m_dataSets[1] = expansionsDataSet;

    // The Age of Kings.
    ref_ptr<DlcPackage> kings = new DlcPackage(
        0, 0, {}, s_kingsName, conquerorsDataSet.pointer,
        FilePath(StoragePoint::TEXTURES, "ui\\kings-icon-16x16.png"), {&g_steamAppBaseGame},
        {FilePath(StoragePoint::SOUND_STREAM, "open.mp3")},
        {FilePath(StoragePoint::SOUND_STREAM, "town.mp3")});
    InitCivilizationsKings(kings.pointer);
    InitMapsBase(kings.pointer);
    InitUnitsBase(kings.pointer);
    kings.pointer->AddTerrains(0, 40);
    m_packages[0] = kings;

    // The Conquerors.
    ref_ptr<DlcPackage> conquerors = new DlcPackage(
        1, 0, {}, LocalizedString(s_conquerorsNameKey),
        conquerorsDataSet.pointer,
        FilePath(StoragePoint::TEXTURES, "ui\\conquerors-icon-16x16.png"), {&g_steamAppBaseGame},
        {FilePath(StoragePoint::SOUND_STREAM, "xopen.mp3")},
        {FilePath(StoragePoint::SOUND_STREAM, "xtown.mp3")});
    InitCivilizationsConquerors(conquerors.pointer);
    InitMapsConquerors(conquerors.pointer);
    m_packages[1] = conquerors;
    InitUnitsConquerors(conquerors.pointer);

    OldDlcCampaignGroup *kingsCampaigns = new OldDlcCampaignGroup(
        kings.pointer, 1, FilePath(StoragePoint::RETAIL_CAMPAIGNS, "dlc0\\kings"), "cam", ".cpn",
        LocalizedString("CAMPAIGN_TITLE_AGE_OF_KINGS"), LocalizedString(9224), LocalizedString(31030),
        ui::Rect(34, 354, 452, 190), 50344, 0, s_allKingsCampaignsAchievement);
    kingsCampaigns->m_intValues.set(static_cast<DlcCampaignGroupValue>(0), 0);
    OldDlcCampaign *joan = new OldDlcCampaign(kingsCampaigns, 1, s_joanOfArcAchievement);
    new OldDlcCampaign(kingsCampaigns, 2, s_saladinAchievement);
    new OldDlcCampaign(kingsCampaigns, 3, s_khanAchievement);
    new OldDlcCampaign(kingsCampaigns, 4, s_barbarossaAchievement);
    OldDlcCampaign *wallace = new OldDlcCampaign(kingsCampaigns, 8, s_wallaceAchievement);
    wallace->m_flags.set(static_cast<DlcCampaignFlag>(1), false);
    wallace->m_flags.set(static_cast<DlcCampaignFlag>(0), true);
    wallace->m_flags.set(static_cast<DlcCampaignFlag>(2), true);
    wallace->m_flags.set(static_cast<DlcCampaignFlag>(3), true);
    wallace->m_floatValues.set(static_cast<DlcCampaignValue>(0), 1.5f);
    joan->m_scenarios[1].pointer->m_aiValues.set(static_cast<DlcCampaignScenarioValue>(0), 7);
    wallace->m_scenarios[0].pointer->m_texts.set(static_cast<DlcCampaignScenarioText>(0), "intro");
    wallace->m_scenarios[0].pointer->m_flags.set(static_cast<DlcCampaignScenarioFlag>(0), false);
    wallace->m_scenarios[1].pointer->m_flags.set(static_cast<DlcCampaignScenarioFlag>(0), false);
    wallace->m_scenarios[2].pointer->m_flags.set(static_cast<DlcCampaignScenarioFlag>(0), false);

    OldDlcCampaignGroup *conquerorsCampaigns = new OldDlcCampaignGroup(
        conquerors.pointer, 2, FilePath(StoragePoint::RETAIL_CAMPAIGNS, "dlc0\\conquerors"), "xcam", ".cpx",
        LocalizedString(11243), LocalizedString(9222), LocalizedString(31037), ui::Rect(34, 354, 452, 190),
        53020, 300, s_allConquerorsCampaignsAchievement);
    conquerorsCampaigns->m_intValues.set(static_cast<DlcCampaignGroupValue>(0), 0);
    new OldDlcCampaign(conquerorsCampaigns, 1, s_attilaAchievement);
    new OldDlcCampaign(conquerorsCampaigns, 2, s_elCidAchievement);
    new OldDlcCampaign(conquerorsCampaigns, 3, s_montezumaAchievement);
    OldDlcCampaign *conquerers = new OldDlcCampaign(conquerorsCampaigns, 4, s_conquerorsAchievement);
    conquerers->m_flags.set(static_cast<DlcCampaignFlag>(2), true);

    // The Age of Kings and The Conquerors on the expansions' data set, for
    // the owners of an expansion.
    ref_ptr<DlcPackage> expansionsKings = new DlcPackage(
        2, 0, {kings.pointer}, s_kingsName, expansionsDataSet.pointer,
        FilePath(StoragePoint::TEXTURES, "ui\\kings-icon-16x16.png"),
        {&g_steamAppDlc1, &g_steamAppDlc2, &g_steamAppDlc3},
        {FilePath(StoragePoint::SOUND_STREAM, "open.mp3")},
        {FilePath(StoragePoint::SOUND_STREAM, "town.mp3")});
    InitCivilizationsKings(expansionsKings.pointer);
    InitUnitsBase(expansionsKings.pointer);
    InitUnitsKingsExpansions(expansionsKings.pointer);
    InitMapsBase(expansionsKings.pointer);
    expansionsKings.pointer->AddTerrains(0, 40);
    expansionsKings.pointer->AddTerrains(70, 99);
    m_packages[2] = expansionsKings;

    ref_ptr<DlcPackage> expansionsConquerors = new DlcPackage(
        3, 0, {conquerors.pointer}, LocalizedString(s_forgottenBaseNameKey),
        expansionsDataSet.pointer,
        FilePath(StoragePoint::TEXTURES, "ui\\conquerors-icon-16x16.png"),
        {&g_steamAppDlc1, &g_steamAppDlc2, &g_steamAppDlc3}, {}, {});
    InitCivilizationsConquerors(expansionsConquerors.pointer);
    InitUnitsForgottenBase(expansionsConquerors.pointer);
    InitMapsConquerors(expansionsConquerors.pointer);
    m_packages[3] = expansionsConquerors;
    InitUnitsConquerors(expansionsConquerors.pointer);

    // The Forgotten.
    ref_ptr<DlcPackage> forgotten = new DlcPackage(
        4, 1, {}, LocalizedString(s_forgottenNameKey),
        m_dataSets[1].pointer, FilePath(StoragePoint::TEXTURES, "ui\\forgotten-icon-16x16.png"),
        {&g_steamAppDlc1}, {FilePath(StoragePoint::SOUND_STREAM, "xopen_x2.mp3")}, {});
    InitUnitsDlc1(forgotten.pointer);
    InitCivilizationsDlc1(forgotten.pointer);
    InitMapsDlc1(forgotten.pointer);
    forgotten.pointer->addGameMode(0);
    forgotten.pointer->addGameMode(1);
    OldDlcCampaignGroup *forgottenCampaigns = new OldDlcCampaignGroup(
        forgotten.pointer, 3, FilePath(StoragePoint::RETAIL_CAMPAIGNS, "dlc1\\forgotten"), "fcam", ".cpx2",
        LocalizedString(11244), LocalizedString(9225), LocalizedString(31038), ui::Rect(34, 424, 452, 120),
        53030, 500, s_allForgottenCampaignsAchievement);
    forgottenCampaigns->m_flags.set(static_cast<DlcCampaignGroupFlag>(0), true);
    forgottenCampaigns->m_flags.set(static_cast<DlcCampaignGroupFlag>(1), true);
    forgottenCampaigns->m_flags.set(static_cast<DlcCampaignGroupFlag>(2), true);
    new OldDlcCampaign(forgottenCampaigns, 1, s_alaricAchievement);
    new OldDlcCampaign(forgottenCampaigns, 2, s_draculaAchievement);
    new OldDlcCampaign(forgottenCampaigns, 3, s_bariAchievement);
    new OldDlcCampaign(forgottenCampaigns, 4, s_sforzaAchievement);
    new OldDlcCampaign(forgottenCampaigns, 5, s_elDoradoAchievement);
    new OldDlcCampaign(forgottenCampaigns, 6, s_prithvirajAchievement);
    OldDlcCampaign *battles = new OldDlcCampaign(forgottenCampaigns, 7, s_battlesOfTheForgottenAchievement);
    battles->m_flags.set(static_cast<DlcCampaignFlag>(2), true);
    m_packages[4] = forgotten;

    // The African Kingdoms.
    ref_ptr<DlcPackage> africanKingdoms = new DlcPackage(
        5, 1, {}, LocalizedString(s_africanKingdomsNameKey),
        m_dataSets[1].pointer, FilePath(StoragePoint::TEXTURES, "ui\\dlc2-icon-16x16.png"),
        {&g_steamAppDlc2}, {FilePath(StoragePoint::SOUND_STREAM, "xopen_x3.mp3")}, {});
    africanKingdoms.pointer->AddTerrains(41, 50);
    InitUnitsDlc2(africanKingdoms.pointer);
    InitCivilizationsDlc2(africanKingdoms.pointer);
    InitMapsDlc2(africanKingdoms.pointer);
    m_packages[5] = africanKingdoms;
    africanKingdoms.pointer->addGameMode(2);
    africanKingdoms.pointer->addGameMode(3);
    ref_ptr<NewDlcCampaignGroup> africanCampaigns = new NewDlcCampaignGroup(
        africanKingdoms.pointer, 4,
        FilePath(static_cast<StoragePoint>(17), "african-kingdoms"), s_allAfricanCampaignsAchievement);
    {
        Result result = africanCampaigns.pointer->load();
        if (result.failure)
            return result;
        result.inspected = true;
    }
    setAchievement(africanCampaigns.pointer->getCampaign(1), s_berberAchievement);
    setAchievement(africanCampaigns.pointer->getCampaign(2), s_malianAchievement);
    setAchievement(africanCampaigns.pointer->getCampaign(3), s_portugueseAchievement);
    setAchievement(africanCampaigns.pointer->getCampaign(4), s_ethiopianAchievement);

    // Rise of the Rajas.
    ref_ptr<DlcPackage> riseOfTheRajas = new DlcPackage(
        6, 1, {}, LocalizedString(s_riseOfTheRajasNameKey),
        m_dataSets[1].pointer, FilePath(StoragePoint::TEXTURES, "ui\\dlc3-icon-16x16.png"),
        {&g_steamAppDlc3}, {FilePath(StoragePoint::SOUND_STREAM, "xopen_x4.mp3")}, {});
    riseOfTheRajas.pointer->AddTerrains(51, 67);
    InitUnitsDlc3(riseOfTheRajas.pointer);
    InitCivilizationsDlc3(riseOfTheRajas.pointer);
    InitMapsDlc3(riseOfTheRajas.pointer);
    m_packages[6] = riseOfTheRajas;
    riseOfTheRajas.pointer->addGameMode(3);
    ref_ptr<NewDlcCampaignGroup> rajasCampaigns = new NewDlcCampaignGroup(
        riseOfTheRajas.pointer, 5,
        FilePath(static_cast<StoragePoint>(17), "rise-of-the-rajas"), s_allRajasCampaignsAchievement);
    {
        Result result = rajasCampaigns.pointer->load();
        if (result.failure)
            return result;
        result.inspected = true;
    }
    setAchievement(rajasCampaigns.pointer->getCampaign(1), s_khmerAchievement);
    setAchievement(rajasCampaigns.pointer->getCampaign(2), s_burmeseAchievement);
    setAchievement(rajasCampaigns.pointer->getCampaign(3), s_vietnameseAchievement);
    setAchievement(rajasCampaigns.pointer->getCampaign(4), s_malayAchievement);
    return Result("", 0);
}

// 0x47f940 (folded with the other getters of a member at +0x24)
const String &GameVersionManager::getVersionText()
{
    return m_versionText;
}
