// mapinfo.cpp: the random maps (mapinfo.h). Partly reconstructed: the
// making of the maps by the packages, which GameVersionManager::setup
// reaches.
//
// Original path: not known; game/settings/mapinfo.cpp is provisional. The
// file runs from 0x6182d0 (MapInfo's constructor; LobbyBrowserSettings'
// file ends in front of it) to about 0x61dbd0. Its data are the keys of the
// maps' names and descriptions (0xaadcec to 0xaaddf8, in this order), the
// condition of the maps for any number of players (0xaaddfc), the maps by
// their number (0xaf2930, the static initialiser 357) and a table of the
// quick match's numbers of players (0xaf2b18, 358). The compiler emits a
// file's functions in the order of their decorated names: the
// constructor, the deleting destructor (0x6183d0, the compiler's), the
// InitMaps* functions, RegisterMap and the others. MapSettings' constructor
// (0x61db40) cannot follow them in one file: it and the two predicates
// behind it (0x61db70, 0x61dba0) are another file's, the settings'
// (mapsettings.cpp: isChoosable's stack cookie shows the
// compiler did not see them here).
//
// Not reconstructed yet (the run does not reach them):
//   0x61d7c0   the map of a script file (_stricmp on each map's)

#include "game/settings/mapinfo.h"

#include <stddef.h>
#include <string.h>

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/formatargument.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "keptoutofline.h"

// Defined here.

// The keys of the maps' names and descriptions. They are variables: the
// code reads them from memory.
static const char *s_rmsKilimanjaro = "RMS_KILIMANJARO";
static const char *s_rmsKilimanjaroRollover = "RMS_KILIMANJARO_ROLLOVER";
static const char *s_rmsMountainpass = "RMS_MOUNTAINPASS";
static const char *s_rmsMountainpassRollover = "RMS_MOUNTAINPASS_ROLLOVER";
static const char *s_rmsNiledelta = "RMS_NILEDELTA";
static const char *s_rmsNiledeltaRollover = "RMS_NILEDELTA_ROLLOVER";
static const char *s_rmsSerengeti = "RMS_SERENGETI";
static const char *s_rmsSerengetiRollover = "RMS_SERENGETI_ROLLOVER";
static const char *s_rmsSocotra = "RMS_SOCOTRA";
static const char *s_rmsSocotraRollover = "RMS_SOCOTRA_ROLLOVER";
static const char *s_rmsBogislands = "RMS_BOGISLANDS";
static const char *s_rmsBogislandsRollover = "RMS_BOGISLANDS_ROLLOVER";
static const char *s_rmsMangrovejungle = "RMS_MANGROVEJUNGLE";
static const char *s_rmsMangrovejungleRollover = "RMS_MANGROVEJUNGLE_ROLLOVER";
static const char *s_rmsPacificislands = "RMS_PACIFICISLANDS";
static const char *s_rmsPacificislandsRollover = "RMS_PACIFICISLANDS_ROLLOVER";
static const char *s_rmsSandbank = "RMS_SANDBANK";
static const char *s_rmsSandbankRollover = "RMS_SANDBANK_ROLLOVER";
static const char *s_rmsWaternomad = "RMS_WATERNOMAD";
static const char *s_rmsWaternomadRollover = "RMS_WATERNOMAD_ROLLOVER";
static const char *s_rwmAmazon = "RWM_AMAZON";
static const char *s_rwmChina = "RWM_CHINA";
static const char *s_rwmHornofafrica = "RWM_HORNOFAFRICA";
static const char *s_rwmIndia = "RWM_INDIA";
static const char *s_rwmMadagascar = "RWM_MADAGASCAR";
static const char *s_rwmWestafrica = "RWM_WESTAFRICA";
static const char *s_rwmBohemia = "RWM_BOHEMIA";
static const char *s_rwmEarth = "RWM_EARTH";
static const char *s_rwmRandom = "RWM_RANDOM";
static const char *s_rwmAustralia = "RWM_AUSTRALIA";
static const char *s_rwmIndochina = "RWM_INDOCHINA";
static const char *s_rwmIndonesia = "RWM_INDONESIA";
static const char *s_rwmMalacca = "RWM_MALACCA";
static const char *s_rwmPhilippines = "RWM_PHILIPPINES";
static const char *s_specialMapCanyons = "SPECIALMAP_CANYONS";
static const char *s_specialMapCanyonsRollover = "SPECIALMAP_CANYONS_ROLLOVER";
static const char *s_specialMapEnemyarchipelago = "SPECIALMAP_ENEMYARCHIPELAGO";
static const char *s_specialMapEnemyarchipelagoRollover = "SPECIALMAP_ENEMYARCHIPELAGO_ROLLOVER";
static const char *s_specialMapEnemyislands = "SPECIALMAP_ENEMYISLANDS";
static const char *s_specialMapEnemyislandsRollover = "SPECIALMAP_ENEMYISLANDS_ROLLOVER";
static const char *s_specialMapFarout = "SPECIALMAP_FAROUT";
static const char *s_specialMapFaroutRollover = "SPECIALMAP_FAROUT_ROLLOVER";
static const char *s_specialMapFrontline = "SPECIALMAP_FRONTLINE";
static const char *s_specialMapFrontlineRollover = "SPECIALMAP_FRONTLINE_ROLLOVER";
static const char *s_specialMapInnercircle = "SPECIALMAP_INNERCIRCLE";
static const char *s_specialMapInnercircleRollover = "SPECIALMAP_INNERCIRCLE_ROLLOVER";
static const char *s_specialMapMotherland = "SPECIALMAP_MOTHERLAND";
static const char *s_specialMapMotherlandRollover = "SPECIALMAP_MOTHERLAND_ROLLOVER";
static const char *s_specialMapOpenplains = "SPECIALMAP_OPENPLAINS";
static const char *s_specialMapOpenplainsRollover = "SPECIALMAP_OPENPLAINS_ROLLOVER";
static const char *s_specialMapRingofwater = "SPECIALMAP_RINGOFWATER";
static const char *s_specialMapRingofwaterRollover = "SPECIALMAP_RINGOFWATER_ROLLOVER";
static const char *s_specialMapSnakepit = "SPECIALMAP_SNAKEPIT";
static const char *s_specialMapSnakepitRollover = "SPECIALMAP_SNAKEPIT_ROLLOVER";
static const char *s_specialMapTheeye = "SPECIALMAP_THEEYE";
static const char *s_specialMapTheeyeRollover = "SPECIALMAP_THEEYE_ROLLOVER";
static const char *s_specialMapRandom = "SPECIALMAP_RANDOM";
static const char *s_specialMapRandomRollover = "SPECIALMAP_RANDOM_ROLLOVER";
static const char *s_specialMapJungleislands = "SPECIALMAP_JUNGLEISLANDS";
static const char *s_specialMapJungleislandsRollover = "SPECIALMAP_JUNGLEISLANDS_ROLLOVER";
static const char *s_specialMapHolyline = "SPECIALMAP_HOLYLINE";
static const char *s_specialMapHolylineRollover = "SPECIALMAP_HOLYLINE_ROLLOVER";
static const char *s_specialMapBorderstones = "SPECIALMAP_BORDERSTONES";
static const char *s_specialMapBorderstonesRollover = "SPECIALMAP_BORDERSTONES_ROLLOVER";
static const char *s_specialMapYinyang = "SPECIALMAP_YINYANG";
static const char *s_specialMapYinyangRollover = "SPECIALMAP_YINYANG_ROLLOVER";
static const char *s_specialMapJunglelanes = "SPECIALMAP_JUNGLELANES";
static const char *s_specialMapJunglelanesRollover = "SPECIALMAP_JUNGLELANES_ROLLOVER";

// The condition of the maps for any number of players (the number is 12,
// and not looked at).
static PlayerCountCondition s_anyPlayerCount(12, false, true);

// 0x41e540 (static initialiser 356)
// Texts by number: 0 "Public", 1 "Private", 2 "Friends" (0xaf2924, read
// at 0x6f51f4, not written yet). Whether it is this file's is not settled: it
// lies between game/settings/gamespeed.cpp's initialiser and this file's.
static std::vector<std::pair<int, int>> s_lobbyVisibilityTexts = {{0, 169605}, {1, 169607}, {2, 169606}};
// 0x41e5f0 (static initialiser 358)
// The quick match's numbers of players (0xaf2b18, read at 0x61d846).
static std::vector<std::pair<int, const char *>> s_quickMatchPlayers = {
    {0, "IDS_MULTIPLAYER_QUICKMATCH_OPTIONS_PLAYERS_ONE_VS_ONE"},
    {1, "IDS_MULTIPLAYER_QUICKMATCH_OPTIONS_PLAYERS_TWO_VS_TWO"},
    {2, "IDS_MULTIPLAYER_QUICKMATCH_OPTIONS_PLAYERS_FREE_FOR_ALL"},
};

// 0x41e590 (static initialiser 357)
std::array<ref_ptr<MapInfo>, 122> g_mapInfos;

// 0x6182d0
MapInfo::MapInfo(DlcPackage *package, int id, const MapSettings &settings, const LocalizedString &name,
                 const LocalizedString &description, const char *scriptFile, const char *scenarioFile)
    : m_package(package), m_id(id), m_settings(settings), m_name(name), m_description(description),
      m_scriptFile(scriptFile), m_scenarioFile(scenarioFile)
{
}

// 0x6183d0 (deleting)
// The compiler's destructor (not declared), expanded.
KEPT_OUT_OF_LINE_CALLED(MapInfo::~MapInfo);

// 0x618460
void InitMapsBase(DlcPackage *package)
{
    RegisterMap(package, 9, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10875), LocalizedString(30110), "Arabia.rms", NULL);
    RegisterMap(package, 10, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10876), LocalizedString(30112), "Archipelago.rms", NULL);
    RegisterMap(package, 11, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10877), LocalizedString(30113), "Baltic.rms", NULL);
    RegisterMap(package, 12, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10878), LocalizedString(30114), "Black_Forest.rms", NULL);
    RegisterMap(package, 13, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10879), LocalizedString(30115), "Coastal.rms", NULL);
    RegisterMap(package, 14, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10880), LocalizedString(30116), "Continental.rms", NULL);
    RegisterMap(package, 15, MapSettings(0, 2, s_anyPlayerCount, false), LocalizedString(10881), LocalizedString(30117), "Crater_Lake.rms", NULL);
    RegisterMap(package, 16, MapSettings(0, 0, PlayerCountCondition(8), true), LocalizedString(10882), LocalizedString(30118), "Fortress.rms", NULL);
    RegisterMap(package, 17, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10883), LocalizedString(30120), "Gold_Rush.rms", NULL);
    RegisterMap(package, 18, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10884), LocalizedString(30121), "Highland.rms", NULL);
    RegisterMap(package, 19, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10885), LocalizedString(30122), "Islands.rms", NULL);
    RegisterMap(package, 20, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10886), LocalizedString(30123), "Mediterranean.rms", NULL);
    RegisterMap(package, 21, MapSettings(0, 2, s_anyPlayerCount, false), LocalizedString(10887), LocalizedString(30124), "Migration.rms", NULL);
    RegisterMap(package, 22, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10888), LocalizedString(30128), "Rivers.rms", NULL);
    RegisterMap(package, 23, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10889), LocalizedString(30131), "Team_Islands.rms", NULL);
    RegisterMap(package, 24, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10890), LocalizedString(30133), "", NULL);
    RegisterMap(package, 60, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10899), LocalizedString(30134), "", NULL);
    RegisterMap(package, 63, MapSettings(0, 2, s_anyPlayerCount, true), LocalizedString(10902), LocalizedString(30147), "", NULL);
}

// A map whose description is made first, then its name, then its settings,
// each bound to a reference in a block of its own (InitMapsConquerors).
#define REGISTER_MAP_DNS(package_, id_, settings_, name_, description_, scriptFile_, scenarioFile_) \
    {                                                                                              \
        const LocalizedString &description = description_;                                         \
        const LocalizedString &name = name_;                                                       \
        const MapSettings &settings = settings_;                                                   \
        RegisterMap(package_, id_, settings, name, description, scriptFile_, scenarioFile_);       \
    }

// 0x6191e0
// Each map's description, name and settings bound to references in that
// order (REGISTER_MAP_DNS), safebuffers for the cookie the executable lacks:
// 0.964. Calls, arguments and order match; what is left
// is the temporaries' frame slots, which the executable rotates from one map
// to the next (layout only).
__declspec(safebuffers) void InitMapsConquerors(DlcPackage *package)
{
    REGISTER_MAP_DNS(package, 29, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10895), LocalizedString(30111), "Arena.rms", NULL);
    REGISTER_MAP_DNS(package, 32, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10898), LocalizedString(30119), "Ghost_Lake.rms", NULL);
    REGISTER_MAP_DNS(package, 26, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10892), LocalizedString(30125), "Mongolia.rms", NULL);
    REGISTER_MAP_DNS(package, 33, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10901), LocalizedString(30126), "nomad.rms", NULL);
    REGISTER_MAP_DNS(package, 31, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10897), LocalizedString(30127), "Oasis.rms", NULL);
    REGISTER_MAP_DNS(package, 28, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10893), LocalizedString(30129), "Salt_Marsh.rms", NULL);
    REGISTER_MAP_DNS(package, 25, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10891), LocalizedString(30130), "Scandanavia.rms", NULL);
    REGISTER_MAP_DNS(package, 27, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10894), LocalizedString(30132), "Yucatan.rms", NULL);
    REGISTER_MAP_DNS(package, 49, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13544), LocalizedString(30135), "real_world_spain.rms", "real_world_spain.scx");
    REGISTER_MAP_DNS(package, 50, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13545), LocalizedString(30136), "real_world_britain.rms", "real_world_britain.scx");
    REGISTER_MAP_DNS(package, 51, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13546), LocalizedString(30137), "real_world_mideast.rms", "real_world_mideast.scx");
    REGISTER_MAP_DNS(package, 52, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13547), LocalizedString(30138), "real_world_texas.rms", "real_world_texas.scx");
    REGISTER_MAP_DNS(package, 53, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13548), LocalizedString(30139), "real_world_italy.rms", "real_world_italy.scx");
    REGISTER_MAP_DNS(package, 54, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13549), LocalizedString(30140), "real_world_caribbean.rms", "real_world_caribbean.scx");
    REGISTER_MAP_DNS(package, 55, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13550), LocalizedString(30141), "real_world_france.rms", "real_world_france.scx");
    REGISTER_MAP_DNS(package, 56, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13551), LocalizedString(30142), "real_world_jutland.rms", "real_world_jutland.scx");
    REGISTER_MAP_DNS(package, 57, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13552), LocalizedString(30143), "real_world_nippon.rms", "real_world_nippon.scx");
    REGISTER_MAP_DNS(package, 58, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(13553), LocalizedString(30144), "real_world_byzantium.rms", "real_world_byzantium.scx");
    REGISTER_MAP_DNS(package, 62, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmRandom), LocalizedString("RWM_RANDOM_ROLLOVER"), "", NULL);
    REGISTER_MAP_DNS(package, 34, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@canals_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 35, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@capricious_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 36, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@dingos_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 37, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@graveyards_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 38, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@metropolis_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 39, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@moats_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 40, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@paradiseisland_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 41, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@pilgrims_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 42, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@prairie_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 43, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@seasons_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 44, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@sherwood_forest_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 45, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@sherwood_heroes_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 46, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@shipwreck_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 47, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@team_glaciers_v2.rms", NULL);
    REGISTER_MAP_DNS(package, 48, MapSettings(2, 0, s_anyPlayerCount, true), LocalizedString(-2), LocalizedString(-2), "es@the_unknown_v2.rms", NULL);
}

// A map whose name is made first, then its settings, then its description,
// each bound to a reference in a block of its own (InitMapsDlc1).
#define REGISTER_MAP_NSD(package_, id_, settings_, name_, description_, scriptFile_, scenarioFile_) \
    {                                                                                              \
        const LocalizedString &name = name_;                                                       \
        const MapSettings &settings = settings_;                                                   \
        const LocalizedString &description = description_;                                         \
        RegisterMap(package_, id_, settings, name, description, scriptFile_, scenarioFile_);       \
    }

// 0x61ac10
// Each map's name is made first, then its settings, then its description,
// bound to references in a block of their own (REGISTER_MAP_NSD); the
// references bring /sdl's cookie the executable lacks:
// safebuffers. Exact.
__declspec(safebuffers) void InitMapsDlc1(DlcPackage *package)
{
    REGISTER_MAP_NSD(package, 67, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10914), LocalizedString(30146), "acropolis.rms2", NULL);
    REGISTER_MAP_NSD(package, 68, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10915), LocalizedString(30158), "budapest.rms2", NULL);
    REGISTER_MAP_NSD(package, 69, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10916), LocalizedString(30148), "cenotes.rms2", NULL);
    REGISTER_MAP_NSD(package, 70, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10917), LocalizedString(30149), "cityoflakes.rms2", NULL);
    REGISTER_MAP_NSD(package, 71, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10918), LocalizedString(30150), "goldenpit.rms2", NULL);
    REGISTER_MAP_NSD(package, 72, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10919), LocalizedString(30151), "hideout.rms2", NULL);
    REGISTER_MAP_NSD(package, 73, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10920), LocalizedString(30152), "hillfort.rms2", NULL);
    REGISTER_MAP_NSD(package, 74, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10921), LocalizedString(30153), "lombardia.rms2", NULL);
    REGISTER_MAP_NSD(package, 75, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10922), LocalizedString(30154), "steppe.rms2", NULL);
    REGISTER_MAP_NSD(package, 76, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10923), LocalizedString(30155), "valley.rms2", NULL);
    REGISTER_MAP_NSD(package, 77, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10924), LocalizedString(30156), "megarandom.rms2", NULL);
    REGISTER_MAP_NSD(package, 78, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10925), LocalizedString(30157), "hamburger.rms2", NULL);
    REGISTER_MAP_NSD(package, 79, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10926), LocalizedString(30159), "CtR Random.rms2", NULL);
    REGISTER_MAP_NSD(package, 80, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10927), LocalizedString(30160), "CtR Monsoon.rms2", NULL);
    REGISTER_MAP_NSD(package, 81, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10928), LocalizedString(30161), "CtR Pyramid Descent.rms2", NULL);
    REGISTER_MAP_NSD(package, 82, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(10929), LocalizedString(30162), "CtR Spiral.rms2", NULL);
}

// A map registered with its settings and texts bound to references in a
// block of its own: the settings are made first, then the description and
// the name, and the block's end destroys the texts (InitMapsDlc2 and 3).
#define REGISTER_MAP_BOUND(package_, id_, settings_, name_, description_, scriptFile_, scenarioFile_) \
    {                                                                                                \
        const MapSettings &settings = settings_;                                                     \
        const LocalizedString &description = description_;                                          \
        const LocalizedString &name = name_;                                                         \
        RegisterMap(package_, id_, settings, name, description, scriptFile_, scenarioFile_);         \
    }

// 0x61b810
// The maps of a category's usual settings (every player count, the flag
// set) bind their settings and texts to references in a block of their own
// (REGISTER_MAP_BOUND): the executable makes those settings before the
// texts and reuses the temporaries' slots from one map to the next, where
// the other maps (Nile Delta, Earth) make the texts first, as a plain call
// does. The references give /sdl's stack cookie, which the executable does
// not have: safebuffers keeps it off (as at 0x60e450). Exact.
__declspec(safebuffers) void InitMapsDlc2(DlcPackage *package)
{
    REGISTER_MAP_BOUND(package, 83, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsKilimanjaro), LocalizedString(s_rmsKilimanjaroRollover), "Kilimanjaro.rms", NULL);
    REGISTER_MAP_BOUND(package, 84, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsMountainpass), LocalizedString(s_rmsMountainpassRollover), "Mountain Pass.rms", NULL);
    REGISTER_MAP_BOUND(package, 86, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsSerengeti), LocalizedString(s_rmsSerengetiRollover), "Serengeti.rms", NULL);
    REGISTER_MAP_BOUND(package, 87, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsSocotra), LocalizedString(s_rmsSocotraRollover), "Socotra.rms", NULL);
    RegisterMap(package, 85, MapSettings(0, 2, s_anyPlayerCount, false), LocalizedString(s_rmsNiledelta), LocalizedString(s_rmsNiledeltaRollover), "Nile Delta.rms", NULL);
    REGISTER_MAP_BOUND(package, 88, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmAmazon), LocalizedString("RWM_AMAZON_ROLLOVER"), "real_world_amazon.rms", "real_world_amazon.scx");
    REGISTER_MAP_BOUND(package, 89, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmChina), LocalizedString("RWM_CHINA_ROLLOVER"), "real_world_china.rms", "real_world_china.scx");
    REGISTER_MAP_BOUND(package, 90, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmHornofafrica), LocalizedString("RWM_HORNOFAFRICA_ROLLOVER"), "real_world_eastafrica.rms", "real_world_eastafrica.scx");
    REGISTER_MAP_BOUND(package, 91, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmIndia), LocalizedString("RWM_INDIA_ROLLOVER"), "real_world_india.rms", "real_world_india.scx");
    REGISTER_MAP_BOUND(package, 92, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmMadagascar), LocalizedString("RWM_MADAGASCAR_ROLLOVER"), "real_world_madagascar.rms", "real_world_madagascar.scx");
    REGISTER_MAP_BOUND(package, 93, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmWestafrica), LocalizedString("RWM_WESTAFRICA_ROLLOVER"), "real_world_westafrica.rms", "real_world_westafrica.scx");
    REGISTER_MAP_BOUND(package, 94, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmBohemia), LocalizedString("RWM_BOHEMIA_ROLLOVER"), "real_world_bohemia.rms", "real_world_bohemia.scx");
    RegisterMap(package, 95, MapSettings(1, 2, s_anyPlayerCount, true), LocalizedString(s_rwmEarth), LocalizedString("RWM_EARTH_ROLLOVER"), "real_world_world.rms", "real_world_world.scx");
    REGISTER_MAP_BOUND(package, 96, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapCanyons), LocalizedString(s_specialMapCanyonsRollover), "special_map_canyons.rms", "special_map_canyons.scx");
    REGISTER_MAP_BOUND(package, 97, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapEnemyarchipelago), LocalizedString(s_specialMapEnemyarchipelagoRollover), "special_map_enemyarchipelago.rms", "special_map_enemyarchipelago.scx");
    REGISTER_MAP_BOUND(package, 98, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapEnemyislands), LocalizedString(s_specialMapEnemyislandsRollover), "special_map_enemyislands.rms", "special_map_enemyislands.scx");
    REGISTER_MAP_BOUND(package, 99, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapFarout), LocalizedString(s_specialMapFaroutRollover), "special_map_farout.rms", "special_map_farout.scx");
    REGISTER_MAP_BOUND(package, 100, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapFrontline), LocalizedString(s_specialMapFrontlineRollover), "special_map_frontline.rms", "special_map_frontline.scx");
    REGISTER_MAP_BOUND(package, 101, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapInnercircle), LocalizedString(s_specialMapInnercircleRollover), "special_map_innercircle.rms", "special_map_innercircle.scx");
    REGISTER_MAP_BOUND(package, 102, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapMotherland), LocalizedString(s_specialMapMotherlandRollover), "special_map_motherland.rms", "special_map_motherland.scx");
    REGISTER_MAP_BOUND(package, 103, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapOpenplains), LocalizedString(s_specialMapOpenplainsRollover), "special_map_openplains.rms", "special_map_openplains.scx");
    REGISTER_MAP_BOUND(package, 104, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapRingofwater), LocalizedString(s_specialMapRingofwaterRollover), "special_map_ringofwater.rms", "special_map_ringofwater.scx");
    REGISTER_MAP_BOUND(package, 105, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapSnakepit), LocalizedString(s_specialMapSnakepitRollover), "special_map_snakepit.rms", "special_map_snakepit.scx");
    REGISTER_MAP_BOUND(package, 106, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapTheeye), LocalizedString(s_specialMapTheeyeRollover), "special_map_theeye.rms", "special_map_theeye.scx");
    REGISTER_MAP_BOUND(package, 65, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapRandom), LocalizedString(s_specialMapRandomRollover), "", NULL);
}

// 0x61cac0
// As InitMapsDlc2: the usual settings' maps bound in blocks, Jungle
// Islands and the random map by a plain call. Exact.
__declspec(safebuffers) void InitMapsDlc3(DlcPackage *package)
{
    REGISTER_MAP_BOUND(package, 112, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsBogislands), LocalizedString(s_rmsBogislandsRollover), "Bog_Islands.rms", NULL);
    REGISTER_MAP_BOUND(package, 113, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsMangrovejungle), LocalizedString(s_rmsMangrovejungleRollover), "Mangrove_Jungle.rms", NULL);
    REGISTER_MAP_BOUND(package, 114, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsPacificislands), LocalizedString(s_rmsPacificislandsRollover), "Pacific_Islands.rms", NULL);
    REGISTER_MAP_BOUND(package, 115, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsSandbank), LocalizedString(s_rmsSandbankRollover), "Sandbank.rms", NULL);
    REGISTER_MAP_BOUND(package, 116, MapSettings(0, 0, s_anyPlayerCount, true), LocalizedString(s_rmsWaternomad), LocalizedString(s_rmsWaternomadRollover), "Water_Nomad.rms", NULL);
    REGISTER_MAP_BOUND(package, 107, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmAustralia), LocalizedString("RWM_AUSTRALIA_ROLLOVER"), "real_world_australia.rms", "real_world_australia.scx");
    REGISTER_MAP_BOUND(package, 108, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmIndochina), LocalizedString("RWM_INDOCHINA_ROLLOVER"), "real_world_indochina.rms", "real_world_indochina.scx");
    REGISTER_MAP_BOUND(package, 109, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmIndonesia), LocalizedString("RWM_INDONESIA_ROLLOVER"), "real_world_indonesia.rms", "real_world_indonesia.scx");
    REGISTER_MAP_BOUND(package, 110, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmMalacca), LocalizedString("RWM_MALACCA_ROLLOVER"), "real_world_malacca.rms", "real_world_malacca.scx");
    REGISTER_MAP_BOUND(package, 111, MapSettings(1, 0, s_anyPlayerCount, true), LocalizedString(s_rwmPhilippines), LocalizedString("RWM_PHILIPPINES_ROLLOVER"), "real_world_philippines.rms", "real_world_philippines.scx");
    RegisterMap(package, 117, MapSettings(3, 2, s_anyPlayerCount, false), LocalizedString(s_specialMapJungleislands), LocalizedString(s_specialMapJungleislandsRollover), "special_map_jungleislands.rms", "special_map_jungleislands.scx");
    REGISTER_MAP_BOUND(package, 118, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapHolyline), LocalizedString(s_specialMapHolylineRollover), "special_map_holyline.rms", "special_map_holyline.scx");
    REGISTER_MAP_BOUND(package, 119, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapBorderstones), LocalizedString(s_specialMapBorderstonesRollover), "special_map_borderstones.rms", "special_map_borderstones.scx");
    REGISTER_MAP_BOUND(package, 120, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapYinyang), LocalizedString(s_specialMapYinyangRollover), "special_map_yinyang.rms", "special_map_yinyang.scx");
    REGISTER_MAP_BOUND(package, 121, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapJunglelanes), LocalizedString(s_specialMapJunglelanesRollover), "special_map_junglelanes.rms", "special_map_junglelanes.scx");
    REGISTER_MAP_BOUND(package, 65, MapSettings(3, 0, s_anyPlayerCount, true), LocalizedString(s_specialMapRandom), LocalizedString(s_specialMapRandomRollover), "", NULL);
}

// 0x61d6c0
// The map keeps the package that first brought it.
void RegisterMap(DlcPackage *package, int id, const MapSettings &settings, const LocalizedString &name,
                 const LocalizedString &description, const char *scriptFile, const char *scenarioFile)
{
    ref_ptr<MapInfo> map = g_mapInfos[id];
    if (map.pointer == NULL) {
        map = new MapInfo(package, id, settings, name, description, scriptFile, scenarioFile);
        g_mapInfos[id] = map;
    }
    package->AddMap(map.pointer);
}

// 0x61d7c0
MapInfo *findMapInfoByScript(const char *scriptFile)
{
    for (ref_ptr<MapInfo> &entry : g_mapInfos) {
        ref_ptr<MapInfo> map = entry;
        if (map.pointer != NULL && map.pointer->m_scriptFile != NULL
            && _stricmp(scriptFile, map.pointer->m_scriptFile) == 0)
            return map.pointer;
    }
    return NULL;
}

// 0x61d890
MapInfo *getMapInfo(int id)
{
    return g_mapInfos[id].pointer;
}

// 0x61d8a0
FilePath MapInfo::getScriptFile(const GameDataSet *dataSet) const
{
    return FilePath(StoragePoint::DRS, String("%s\\%s", dataSet->m_dataFolder, m_scriptFile));
}

// The path of a file in a data set's folder, forced inline: getScenarioFile
// then expands FilePath's constructor as the executable does (getScriptFile
// writes it out and drops to 0.82 through this helper).
static __forceinline FilePath pathIn(const GameDataSet *dataSet, const char *name)
{
    return FilePath(StoragePoint::DRS, String("%s\\%s", dataSet->m_dataFolder, name));
}

// 0x61d9a0
// The executable has states 2 (the String) only (ehstates.py);
// pathIn's returned FilePath adds 2 and 3. Written straight in the return
// the constructor is called out of line (0.705): not kept. The
// success tested first and returned straight, the empty path last: 0.691,
// the constructor again out of line; not kept.
// 0.842 with the path built through pathIn (built here,
// FilePath's constructor is called out of line, its String on the
// stack, where the executable expands it as it does in getScriptFile). The
// same calls and stores; the helper's returned temporary adds an
// exception-state flag the executable does not have. The test reversed (0.69)
// or a conditional expression (0.59) do not change it.
FilePath MapInfo::getScenarioFile(const GameDataSet *dataSet) const
{
    if (m_scenarioFile == NULL || *m_scenarioFile == '\0')
        return FilePath();
    return pathIn(dataSet, m_scenarioFile);
}

// 0x61dad0
// The settings are copied before they are asked. The predicates are
// another file's (mapsettings.cpp): seen in this one, the compiler finds
// they keep no pointer to the copy and leaves out the stack cookie the
// executable has (0.70 with them here).
bool MapInfo::isChoosable(int category, int count, bool multiplayer) const
{
    MapSettings settings = m_settings;
    if (settings.allows(multiplayer) && (category == -1 || settings.m_category == category))
        return settings.m_players.matches(count);
    return false;
}
