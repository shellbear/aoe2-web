// playerprofiles.h: the player's profiles, which PlayerProfileManager loads
// from Player.nfp (in the storage point PROFILE) and which write themselves
// back there: the profiles, the one in use and the number the next new one
// gets.
//
// Original path: not known; game/settings/playerprofiles.h is provisional.
// The class name is from RTTI (PlayerProfiles, a Settings). "numPersonInfos"
// is the name the check of its reading passes; every other name is ours,
// chosen to sort as the compiler emitted the functions
// (game/settings/playerprofiles.cpp).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/settings/playerprofile.h"

class PlayerProfiles : public Settings {
public:
    // 0x620be0. The deleting destructor (0x620c80) is the compiler's.
    PlayerProfiles();

    // 0x620d90: adds a profile of a name, which becomes the one in use.
    bool addProfile(const char *name);
    // 0x620ea0: whether a version of the file can be read.
    bool isVersionSupported(float version);
    // 0x620ec0: reads the profiles from a file.
    Result load(const FilePath &path);
    // 0x621460: makes a first profile when there is none, and the first the
    // one in use when the one in use is not a profile.
    void makeValid() override;
    // 0x6215a0: removes a profile; the last becomes the one in use.
    void removeProfile(int index);
    // 0x621680: writes the profiles to Player.nfp.
    Result save() override;

    // The index of the one in use, and the one in use chosen (the linker
    // folded them with other classes' identical getter and setter: 0x4dddb0,
    // 0x5aefd0).
    int getCurrent();
    void setCurrent(int index);

    int m_lastUniqueId;                                 // +0xc, of the last new profile
    int m_current;                                      // +0x10, the index of the one in use
    std::vector<ref_ptr<PlayerProfile>> m_profiles;     // +0x14
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PlayerProfiles, m_lastUniqueId) == 0xc, "");
static_assert(offsetof(PlayerProfiles, m_current) == 0x10, "");
static_assert(offsetof(PlayerProfiles, m_profiles) == 0x14, "");
static_assert(sizeof(PlayerProfiles) == 0x20, "");
#endif
