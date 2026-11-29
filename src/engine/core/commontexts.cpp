// commontexts.cpp: the first object file's globals, static initialisers 6 to
// 124 (0x40d340 to 0x40fd40): texts of the localization (keys and numbers) of
// many screens and three player icons, each its own copy.
//
// Original path: not known (provisional). The object has no code of its own:
// after the C runtime's initialisers 1 to 5, these come first, and engine/core's
// code begins right behind them (g_isRepainting, 125, is errors.cpp's). Its data
// run from 0xaab000 to 0xaab8fc (the texts) and 0xace550 to 0xace578 (the icons).
// That shape fits the object made from the precompiled header: the copies the
// other files keep (filescreen.cpp's and the like) have the same keys.
//
// Nothing in the executable reads any of these (a search of the instructions
// for each address finds only their initialisers and destructors), so they
// only run at start-up and exit. Names: the key itself where there is one, as
// the addresses sort by those; the number otherwise.

#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"

// 0x40e2e0 (static initialiser 6)
static LocalizedString s_text11213(11213);   // "Custom Campaign"
// 0x40e330 (static initialiser 7)
static LocalizedString IDS_GAME_MODE_RETAIL_CAMPAIGN("IDS_GAME_MODE_RETAIL_CAMPAIGN");
// 0x40d3a0 (static initialiser 8)
static LocalizedString IDS_BROWSER_REFRESHING_GAME_LIST("IDS_BROWSER_REFRESHING_GAME_LIST");
// 0x40f380 (static initialiser 9)
static LocalizedString IDS_MPS_VERSION_COLUMN_LABEL("IDS_MPS_VERSION_COLUMN_LABEL");
// 0x40f320 (static initialiser 10)
static LocalizedString IDS_MPS_SCENARIO_COLUMN_LABEL("IDS_MPS_SCENARIO_COLUMN_LABEL");
// 0x40f260 (static initialiser 11)
static LocalizedString IDS_MPS_NO_PLAYERS("IDS_MPS_NO_PLAYERS");
// 0x40f200 (static initialiser 12)
static LocalizedString MODMGR_HEADER_FILES("MODMGR_HEADER_FILES");
// 0x40d5e0 (static initialiser 13)
static LocalizedString s_text9201(9201);   // "Age of Empires II"
// 0x40f740 (static initialiser 14)
static LocalizedString IDS_SCENARIO_CREATE_DIALOG_DESCRIPTION("IDS_SCENARIO_CREATE_DIALOG_DESCRIPTION");
// 0x40f500 (static initialiser 15)
static LocalizedString IDS_REQUIRED_PACKAGE("IDS_REQUIRED_PACKAGE");
// 0x40f850 (static initialiser 16)
static LocalizedString IDS_SLIDE_SHOW_BUTTON_NEXT("IDS_SLIDE_SHOW_BUTTON_NEXT");
// 0x40f910 (static initialiser 17)
static LocalizedString s_text4010(4010);   // "Skip"
// 0x40f800 (static initialiser 18)
static LocalizedString s_text9306(9306);   // "Back"
// 0x40f8b0 (static initialiser 19)
static LocalizedString IDS_SLIDE_SHOW_BUTTON_PREVIOUS("IDS_SLIDE_SHOW_BUTTON_PREVIOUS");
// 0x40d460 (static initialiser 20)
static LocalizedString IDS_CAMPAIGN_EDITOR_EXISTING_CAMPAIGN("IDS_CAMPAIGN_EDITOR_EXISTING_CAMPAIGN");
// 0x40d400 (static initialiser 21)
static LocalizedString IDS_CAMPAIGN_EDITOR_ERROR_s_NOT_VALID_CAMAPIGN_EXTENSION_s_IS_THE_NEW_TYPE("IDS_CAMPAIGN_EDITOR_ERROR_s_NOT_VALID_CAMAPIGN_EXTENSION_s_IS_THE_NEW_TYPE");
// 0x40d4c0 (static initialiser 22)
static LocalizedString IDS_CAMPAIGN_EDITOR_NEW_CAMPAIGN("IDS_CAMPAIGN_EDITOR_NEW_CAMPAIGN");
// 0x40d520 (static initialiser 23)
static LocalizedString IDS_CAMPAIGN_EDITOR_s_WAS_SUCCESSFULLY_SAVED("IDS_CAMPAIGN_EDITOR_s_WAS_SUCCESSFULLY_SAVED");
// 0x40db60 (static initialiser 24)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_GAM("IDS_FILE_EXTENSION_DESCRIPTION_GAM");
// 0x40dc20 (static initialiser 25)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_GAX("IDS_FILE_EXTENSION_DESCRIPTION_GAX");
// 0x40dbc0 (static initialiser 26)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_GAX2("IDS_FILE_EXTENSION_DESCRIPTION_GAX2");
// 0x40d9e0 (static initialiser 27)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2SPGAME("IDS_FILE_EXTENSION_DESCRIPTION_AOE2SPGAME");
// 0x40dc80 (static initialiser 28)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MGS("IDS_FILE_EXTENSION_DESCRIPTION_MGS");
// 0x40dec0 (static initialiser 29)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MSX("IDS_FILE_EXTENSION_DESCRIPTION_MSX");
// 0x40de60 (static initialiser 30)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MSX2("IDS_FILE_EXTENSION_DESCRIPTION_MSX2");
// 0x40d860 (static initialiser 31)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPGAME("IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPGAME");
// 0x40dda0 (static initialiser 32)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MGX_RECORDED_GAME("IDS_FILE_EXTENSION_DESCRIPTION_MGX_RECORDED_GAME");
// 0x40dce0 (static initialiser 33)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MGX2_RECORDED_GAME("IDS_FILE_EXTENSION_DESCRIPTION_MGX2_RECORDED_GAME");
// 0x40d920 (static initialiser 34)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2RECORD_RECORDED_GAME("IDS_FILE_EXTENSION_DESCRIPTION_AOE2RECORD_RECORDED_GAME");
// 0x40de00 (static initialiser 35)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MGX_RECORDED_GAME_MULTI_PLAYER("IDS_FILE_EXTENSION_DESCRIPTION_MGX_RECORDED_GAME_MULTI_PLAYER");
// 0x40dd40 (static initialiser 36)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_MGX2_RECORDED_GAME_MULTI_PLAYER("IDS_FILE_EXTENSION_DESCRIPTION_MGX2_RECORDED_GAME_MULTI_PLAYER");
// 0x40e0a0 (static initialiser 37)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_TMSX_TEMP_RECORDED_GAME_MULTI_PLAYER("IDS_FILE_EXTENSION_DESCRIPTION_TMSX_TEMP_RECORDED_GAME_MULTI_PLAYER");
// 0x40e040 (static initialiser 38)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_TMSX2_TEMP_RECORDED_GAME_MULTI_PLAYER("IDS_FILE_EXTENSION_DESCRIPTION_TMSX2_TEMP_RECORDED_GAME_MULTI_PLAYER");
// 0x40d8c0 (static initialiser 39)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPTEMP_TEMP_RECORDED_GAME_MULTI_PLAYER("IDS_FILE_EXTENSION_DESCRIPTION_AOE2MPTEMP_TEMP_RECORDED_GAME_MULTI_PLAYER");
// 0x40df20 (static initialiser 40)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_SCN("IDS_FILE_EXTENSION_DESCRIPTION_SCN");
// 0x40dfe0 (static initialiser 41)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_SCX("IDS_FILE_EXTENSION_DESCRIPTION_SCX");
// 0x40df80 (static initialiser 42)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_SCX2("IDS_FILE_EXTENSION_DESCRIPTION_SCX2");
// 0x40d980 (static initialiser 43)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2SCENARIO("IDS_FILE_EXTENSION_DESCRIPTION_AOE2SCENARIO");
// 0x40d7a0 (static initialiser 44)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPITON_RMS("IDS_FILE_EXTENSION_DESCRIPITON_RMS");
// 0x40d740 (static initialiser 45)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPITON_RMS2("IDS_FILE_EXTENSION_DESCRIPITON_RMS2");
// 0x40d680 (static initialiser 46)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPITON_DEF("IDS_FILE_EXTENSION_DESCRIPITON_DEF");
// 0x40d6e0 (static initialiser 47)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPITON_INC("IDS_FILE_EXTENSION_DESCRIPITON_INC");
// 0x40da40 (static initialiser 48)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_CPN("IDS_FILE_EXTENSION_DESCRIPTION_CPN");
// 0x40db00 (static initialiser 49)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_CPX("IDS_FILE_EXTENSION_DESCRIPTION_CPX");
// 0x40daa0 (static initialiser 50)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_CPX2("IDS_FILE_EXTENSION_DESCRIPTION_CPX2");
// 0x40d800 (static initialiser 51)
static LocalizedString IDS_FILE_EXTENSION_DESCRIPTION_AOE2CAMPAIGN("IDS_FILE_EXTENSION_DESCRIPTION_AOE2CAMPAIGN");
// 0x40f620 (static initialiser 52)
static LocalizedString IDS_SAVE_SCREEN_ERROR_s_ID_NOT_VALID_EXTENSION_FOR_s_FILES_s_IS_THE_NEW_TYPE("IDS_SAVE_SCREEN_ERROR_s_ID_NOT_VALID_EXTENSION_FOR_s_FILES_s_IS_THE_NEW_TYPE");
// 0x40f5c0 (static initialiser 53)
static LocalizedString IDS_SAVE_SCREEN_ERROR_PLEASE_ENTER_A_FILENAME("IDS_SAVE_SCREEN_ERROR_PLEASE_ENTER_A_FILENAME");
// 0x40f6e0 (static initialiser 54)
static LocalizedString IDS_SAVE_SCREEN_TITLE_SAVE_s("IDS_SAVE_SCREEN_TITLE_SAVE_s");
// 0x40e280 (static initialiser 55)
static LocalizedString IDS_FILE_TYPE_DESCRIPTION_SINGLE_PLAYER_SAVE_GAME("IDS_FILE_TYPE_DESCRIPTION_SINGLE_PLAYER_SAVE_GAME");
// 0x40e160 (static initialiser 56)
static LocalizedString IDS_FILE_TYPE_DESCRIPTION_MULTI_PLAYER_SAVE_GAME("IDS_FILE_TYPE_DESCRIPTION_MULTI_PLAYER_SAVE_GAME");
// 0x40e220 (static initialiser 57)
static LocalizedString IDS_FILE_TYPE_DESCRIPTION_SCENARIO("IDS_FILE_TYPE_DESCRIPTION_SCENARIO");
// 0x40e1c0 (static initialiser 58)
static LocalizedString IDS_FILE_TYPE_DESCRIPTION_RMS("IDS_FILE_TYPE_DESCRIPTION_RMS");
// 0x40e100 (static initialiser 59)
static LocalizedString IDS_FILE_TYPE_DESCRIPTION_CAMPAIGN("IDS_FILE_TYPE_DESCRIPTION_CAMPAIGN");
// 0x40f560 (static initialiser 60)
static LocalizedString IDS_SAVE_SCREEN_DO_YOU_WANT_TO_OVERWRITE_EXISTING_stype_FILE_sfilenme("IDS_SAVE_SCREEN_DO_YOU_WANT_TO_OVERWRITE_EXISTING_stype_FILE_sfilenme");
// 0x40f680 (static initialiser 61)
static LocalizedString IDS_SAVE_SCREEN_FILE_NAME_LABEL("IDS_SAVE_SCREEN_FILE_NAME_LABEL");
// 0x40f140 (static initialiser 62)
static LocalizedString IDS_LOAD_SCREEN_LOAD_stypename("IDS_LOAD_SCREEN_LOAD_stypename");
// 0x40f0e0 (static initialiser 63)
static LocalizedString IDS_LOAD_SCREEN_LIST_LABEL_stypename_FILES("IDS_LOAD_SCREEN_LIST_LABEL_stypename_FILES");
// 0x40f1a0 (static initialiser 64)
static LocalizedString IDS_LOAD_SCREEN_MESSAGE__FAILED_TO_LOAD_stypename_FILE_sfilename("IDS_LOAD_SCREEN_MESSAGE__FAILED_TO_LOAD_stypename_FILE_sfilename");
// 0x40f080 (static initialiser 65)
static LocalizedString IDS_LOAD_SCREEN_DETAIL_LIST_LABEL_stypename("IDS_LOAD_SCREEN_DETAIL_LIST_LABEL_stypename");
// 0x40f440 (static initialiser 66)
static LocalizedString IDS_MP_GAME_FIELD_GAME_TITLE("IDS_MP_GAME_FIELD_GAME_TITLE");
// 0x40f3e0 (static initialiser 67)
static LocalizedString IDS_MP_GAME_FIELD_GAME_CREATION_TIME("IDS_MP_GAME_FIELD_GAME_CREATION_TIME");
// 0x40f4a0 (static initialiser 68)
static LocalizedString IDS_MP_GAME_FIELD_MY_PLAYER_NAME("IDS_MP_GAME_FIELD_MY_PLAYER_NAME");
// 0x40f960 (static initialiser 69)
static LocalizedString IDS_STEAM_UI_YOU_MUST_INSTALL_OR_PURCHACE_THE_FOLLOWING_DLCS("IDS_STEAM_UI_YOU_MUST_INSTALL_OR_PURCHACE_THE_FOLLOWING_DLCS");
// 0x40d630 (static initialiser 70)
static LocalizedString s_text9418(9418);   // "Are you sure you want to delete the file n'%s'?"
// 0x40e610 (static initialiser 71)
static LocalizedString s_text13513(13513);   // "Difficulty"
// 0x40e7b0 (static initialiser 72)
static LocalizedString s_text9691(9691);   // "Map Type"
// 0x40e760 (static initialiser 73)
static LocalizedString s_text13512(13512);   // "Map Size"
// 0x40eef0 (static initialiser 74)
static LocalizedString s_text169604(169604);   // "Visibility"
// 0x40f030 (static initialiser 75)
static LocalizedString s_text9755(9755);   // "Normal"
// 0x40efe0 (static initialiser 76)
static LocalizedString s_text9756(9756);   // "Explored"
// 0x40ef90 (static initialiser 77)
static LocalizedString s_text9757(9757);   // "All Visible"
// 0x40ef40 (static initialiser 78)
static LocalizedString s_text9758(9758);   // "No Fog"
// 0x40ea80 (static initialiser 79)
static LocalizedString s_text4320(4320);   // "Victory Condition"
// 0x40eb70 (static initialiser 80)
static LocalizedString s_text9742(9742);   // "Default"
// 0x40eb20 (static initialiser 81)
static LocalizedString s_text4321(4321);   // "Conquest"
// 0x40ec10 (static initialiser 82)
static LocalizedString s_text4322(4322);   // "Exploration"
// 0x40ed50 (static initialiser 83)
static LocalizedString s_text4323(4323);
// 0x40ead0 (static initialiser 84)
static LocalizedString s_text4324(4324);   // "Relics"
// 0x40ebc0 (static initialiser 85)
static LocalizedString s_text4325(4325);
// 0x40ec60 (static initialiser 86)
static LocalizedString s_text4326(4326);
// 0x40eea0 (static initialiser 87)
static LocalizedString s_text4329(4329);   // "Time Limit"
// 0x40eda0 (static initialiser 88)
static LocalizedString s_text4330(4330);   // "Score"
// 0x40edf0 (static initialiser 89)
static LocalizedString s_text4332(4332);   // "Standard"
// 0x40ed00 (static initialiser 90)
static LocalizedString s_text9228(9228);   // "Regicide"
// 0x40ecb0 (static initialiser 91)
static LocalizedString s_text4333(4333);   // "Last Man Standing"
// 0x40ee40 (static initialiser 92)
static LocalizedString SUDDEN_DEATH_MODE("SUDDEN_DEATH_MODE");
// 0x40ea30 (static initialiser 93)
static LocalizedString s_text9760(9760);   // "Scenario"
// 0x40e850 (static initialiser 94)
static LocalizedString s_text10653(10653);   // "Random Map"
// 0x40e6b0 (static initialiser 95)
static LocalizedString s_text13538(13538);   // "Ranked"
// 0x40e5c0 (static initialiser 96)
static LocalizedString s_text13528(13528);   // "Allow Spectators"
// 0x40e800 (static initialiser 97)
static LocalizedString s_text10340(10340);   // "Number of Players"
// 0x40e660 (static initialiser 98)
static LocalizedString s_text13517(13517);   // "Game Speed"
// 0x40e700 (static initialiser 99)
static LocalizedString IDS_GAME_OPTIONS_FIELD_LIMITED_CIV_POOL("IDS_GAME_OPTIONS_FIELD_LIMITED_CIV_POOL");
// 0x40e940 (static initialiser 100)
static LocalizedString s_text13514(13514);   // "Resources"
// 0x40e8a0 (static initialiser 101)
static LocalizedString s_text4327(4327);   // "Standard"
// 0x40e990 (static initialiser 102)
static LocalizedString s_text9736(9736);   // "Low"
// 0x40e9e0 (static initialiser 103)
static LocalizedString s_text9737(9737);   // "Medium"
// 0x40e8f0 (static initialiser 104)
static LocalizedString s_text9738(9738);   // "High"
// 0x40e390 (static initialiser 105)
static LocalizedString s_text13515(13515);   // "Starting Age"
// 0x40e430 (static initialiser 106)
static LocalizedString s_text4327_106(4327);   // "Standard"
// 0x40e520 (static initialiser 107)
static LocalizedString s_text4201(4201);   // "Dark Age"
// 0x40e570 (static initialiser 108)
static LocalizedString s_text4202(4202);   // "Feudal Age"
// 0x40e3e0 (static initialiser 109)
static LocalizedString s_text4203(4203);   // "Castle Age"
// 0x40e480 (static initialiser 110)
static LocalizedString s_text4204(4204);   // "Imperial Age"
// 0x40e4d0 (static initialiser 111)
static LocalizedString s_text4205(4205);   // "Post-Imperial Age"
// 0x40f7a0 (static initialiser 112)
static LocalizedString IDS_SCENARIO_EDITOR_FIELD_PLAYER_NAME("IDS_SCENARIO_EDITOR_FIELD_PLAYER_NAME");
// 0x40fc30 (static initialiser 113)
static LocalizedString REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES("REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES");
// 0x40fc90 (static initialiser 114)
static LocalizedString REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES_ROLLOVER("REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES_ROLLOVER");
// 0x40f9c0 (static initialiser 115)
static LocalizedString s_text1203(1203);   // "Loading"
// 0x40fcf0 (static initialiser 116)
static LocalizedString s_text1203_116(1203);   // "Loading"
// 0x40fb20 (static initialiser 117)
static LocalizedString ORIG_AI_TAG("ORIG_AI_TAG");
// 0x40fac0 (static initialiser 118)
static LocalizedString NEW_AI_TAG("NEW_AI_TAG");
// 0x40d340 (static initialiser 119)
static LocalizedString CUSTOM_AI_TAG("CUSTOM_AI_TAG");
// 0x40f2c0 (static initialiser 120)
static LocalizedString IDS_MPS_NO_START_ONE_SCENARIO_PLAYER("IDS_MPS_NO_START_ONE_SCENARIO_PLAYER");
// 0x40d580 (static initialiser 121)
static LocalizedString IDS_COMM_DISCONNECTED("IDS_COMM_DISCONNECTED");
// 0x40fa10 (static initialiser 124)
static FilePath s_playerIconMirror(StoragePoint::TEXTURES, "ui\\mirror-icon-16x16.png");
// 0x40fb80 (static initialiser 122)
static FilePath s_playerIconRandom(StoragePoint::TEXTURES, "ui\\random-icon-16x16.png");
// 0x40fd40 (static initialiser 123)
static FilePath s_playerIconSpectator(StoragePoint::TEXTURES, "ui\\spectator-icon-16x16.png");
