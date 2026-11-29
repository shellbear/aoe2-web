// playerprofilemanager.h: the keeper of the player's profiles, which it
// loads from Player.nfp when the game's content is created.
//
// Original path: game/settings/playerprofilemanager.cpp is a path the
// executable passes (the log messages of 0x620a20); the header's name is
// assumed from it. The class name is from RTTI
// (Singleton<PlayerProfileManager>); the other names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"
#include "game/settings/playerprofiles.h"

// Defined in playerprofilemanager.cpp.

class PlayerProfileManager;

// The one there is (0xaf2b24).
extern PlayerProfileManager *g_playerProfileManager;
// Where the profiles are kept: Player.nfp in the profiles' storage point
// (0xaf2b28).
extern FilePath g_playerProfilesPath;

class PlayerProfileManager {
public:
    // Both inline: the singleton's create and destroy expand them (/sdl
    // zeroes the new object first: that is the compiler).
    PlayerProfileManager() {}
    ~PlayerProfileManager() {}

    static Result create()
    {
        g_playerProfileManager = new PlayerProfileManager();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_playerProfileManager;
        g_playerProfileManager = NULL;
        return Result("", 0);
    }

    // Loads the profiles from Player.nfp; when they cannot be read, starts
    // with new ones and a first profile.
    void loadProfiles();                    // 0x620a20

    ref_ptr<PlayerProfiles> m_profiles;     // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PlayerProfileManager) == 0x4, "");
#endif
