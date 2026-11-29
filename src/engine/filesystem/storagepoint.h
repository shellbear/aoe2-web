// storagepoint.h: the places the game keeps its files in.
//
// Original path: not known; engine/filesystem/storagepoint.h is provisional
// (the Definitive Edition has Engine/FileSystem/storagepoint.cpp for the same
// enumeration). The type name is from RTTI (ReflectEnum<StoragePoint>); the
// names of the values are the texts the reflection registers for them
// (engine/filesystem/storagepoint.cpp), which name the values in the data
// files.

#pragma once

// Unsigned: the file system compares and formats a storage point as an
// unsigned number (`cmp 1; jb` at 0x824dd8).
enum class StoragePoint : unsigned int {
    NONE = 0,
    ROOT = 1,
    TEMP_FILES = 2,
    LOG_FILES = 3,
    MODS = 4,
    SAVEGAMES = 5,
    MP_SAVEGAMES = 6,
    REGRESSION_SAVES = 7,
    PROFILE = 8,
    AI = 9,
    CREDITS = 10,
    CAMPAIGN = 11,
    RETAIL_CAMPAIGNS = 12,
    DAT = 13,
    DRS = 14,
    FONTS = 15,
    MOVIES = 16,
    // 17 is not registered: its name is not known. The file system gives it
    // the directory resources\_packages\.
    SLP = 18,
    SOUND_CIV = 19,
    SOUND_MUSIC = 20,
    SOUND_STREAM = 21,
    SOUND_TERRAIN = 22,
    SCENARIO = 23,
    TERRAIN = 24,
    TEXTURES = 25,
    RANDOM_MAP_SCRIPTS = 26,
    COMMON_STRINGS = 27,
    SHADERS = 28,
    LOC_CAMPAIGN_MEDIA = 29,
    LOC_CAMPAIGN_SOUND = 30,
    LOC_SCENARIO_SOUNDS = 31,
    LOC_TAUNT = 32,
    LOC_STRINGS = 33,
};

// Registers the enumeration with the reflection (0x468c70).
void registerStoragePoint();
