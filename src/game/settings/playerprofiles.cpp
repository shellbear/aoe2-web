// playerprofiles.cpp: the player's profiles (playerprofiles.h).
//
// Original path: not known; game/settings/playerprofiles.cpp is provisional.
// The file runs from 0x620ba0 to 0x621ab0. In front of it
// game/settings/playerprofilemanager.cpp ends with
// PlayerProfileManager::loadProfiles (0x620a20), behind which the
// constructor here (`??0`) could not follow in one file; behind it
// game/settings/randommapgroupmanager.cpp starts with the instances of
// std::unordered_map's templates (0x621ab0). The compiler emits a file's
// functions in the order of their decorated names: the function template
// (0x620ba0), the constructor and the deleting destructor, the standard
// library's `?_Reallocate_exactly`, then the members with a small initial,
// whose names here are chosen to fall in that order. Its data: the versions
// of Player.nfp it reads (0xaf2b38), made by the static initialiser 360
// (0x41e700).
//
// Not written here, as they come from templates or from the compiler:
//   0x620cf0               std::vector<ref_ptr<PlayerProfile>>::
//                          _Reallocate_exactly, which reserve() calls
//
// Player.nfp: the version (a float, 5.1 in this build), the unique id of the
// last new profile, the index of the one in use, the number of profiles and
// each profile (PlayerProfile's PlayerProfile::read and write).

#include "game/settings/playerprofiles.h"

#include <stddef.h>

#include <algorithm>
#include <vector>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// Reads a value from a stream, with the text of the check that fails
// (0x432150 is the instance for int, in engine/strings/strings.cpp's span).
template <class T>
typename std::enable_if<!std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);
template <class T>
typename std::enable_if<std::is_class<T>::value, Result>::type
SRead(const char *file, int line, const char *expression, Stream *stream, T *value);

// Defined here.

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x41e700 (static initialiser 360)
// The versions of Player.nfp this build reads (the static initialiser 360).
static std::vector<float> s_supportedVersions = {1.16f, 2.0f, 2.01f, 2.02f, 2.04f, 5.0f, 5.1f};

// Whether a container holds a value.
template <class Container, class Value>
bool contains(const Container &container, const Value &value)
{
    return std::find(container.begin(), container.end(), value) != container.end();
}

// 0x620ba0
template
bool contains(const std::vector<float> &container, const float &value);

// 0x620be0
// No profile is in use yet.
PlayerProfiles::PlayerProfiles() : Settings(NULL)
{
    m_current = -1;
    m_lastUniqueId = 0;
}

// 0x620c80 (deleting)
// The compiler's destructor (not declared), expanded.
KEPT_OUT_OF_LINE_CALLED(PlayerProfiles::~PlayerProfiles);

// 0x620d90
bool PlayerProfiles::addProfile(const char *name)
{
    ++m_lastUniqueId;
    ref_ptr<PlayerProfile> profile = new PlayerProfile(this, name, m_lastUniqueId);
    m_current = m_profiles.size();
    m_profiles.push_back(profile);
    return true;
}

// 0x620ea0
bool PlayerProfiles::isVersionSupported(float version)
{
    return contains(s_supportedVersions, version);
}

// 0x620ec0
// The capacity reserved is that of the profiles already there (the number
// read is not used for it). A profile is read into a new one without a name
// and with the unique id -1. The stream is used through a Stream pointer:
// the binary calls Read through the virtual table. Same 0.95: where the
// compiler stops inlining (the binary calls push_back's fast path inline in
// the loop, this build calls it) and the frame's slots.
Result PlayerProfiles::load(const FilePath &path)
{
    ref_ptr<RgeFile> file;
    float version = 0;
    RESULT_CHECK_ELSE(RgeFile::openRead(&file, path));
    RgeStream stream(file, 0);
    Stream *pS = &stream;
    RESULT_CHECK(pS->Read(&version, sizeof(version)));
    if (!isVersionSupported(version))
        return Result(0, "", 0, "Player profile version %f not supported", version);
    RESULT_CHECK(pS->Read(&m_lastUniqueId, sizeof(m_lastUniqueId)));
    RESULT_CHECK(pS->Read(&m_current, sizeof(m_current)));
    int numPersonInfos = 0;
    RESULT_CHECK(SRead("", 0, "& numPersonInfos", pS, &numPersonInfos));
    m_profiles.reserve(m_profiles.size());
    for (int i = 0; i < numPersonInfos; i++) {
        ref_ptr<PlayerProfile> profile = new PlayerProfile(this, "", -1);
        RESULT_CHECK(profile.pointer->read(version, pS));
        m_profiles.push_back(profile);
    }
    return Result("", 0);
}

// 0x621460
// A first profile has the player's name on Steam and the unique id 0.
// Exact with the emptiness test as `size() <= 0` (lever de; the
// binary divides the length by four and keeps the 0 for the new pointer).
void PlayerProfiles::makeValid()
{
    if (m_profiles.size() <= 0) {
        ref_ptr<PlayerProfile> profile = new PlayerProfile(this, SteamFriends()->GetPersonaName(), 0);
        m_profiles.push_back(profile);
    }
    if (m_current < 0 || m_current >= (int)m_profiles.size())
        m_current = 0;
}

// 0x6215a0
void PlayerProfiles::removeProfile(int index)
{
    m_profiles.erase(m_profiles.begin() + index);
    m_current = m_profiles.size() - 1;
}

// 0x621680
// Same 0.97: the binary calls the success's constructor kept out of line
// (0x4327c0) where this build inlines it, and the frame's slots.
Result PlayerProfiles::save()
{
    ref_ptr<RgeFile> file;
    float version = 5.1f;
    RESULT_CHECK(RgeFile::openWrite(&file, g_playerProfilesPath));
    RgeStream stream(file, 0);
    Stream *pS = &stream;
    RESULT_CHECK(pS->Write(&version, sizeof(version)));
    RESULT_CHECK(pS->Write(&m_lastUniqueId, sizeof(m_lastUniqueId)));
    RESULT_CHECK(pS->Write(&m_current, sizeof(m_current)));
    int count = m_profiles.size();
    RESULT_CHECK(pS->Write(&count, sizeof(count)));
    for (int i = 0; i < (int)m_profiles.size(); i++)
        RESULT_CHECK(m_profiles[i].pointer->write(version, pS));
    return Result("", 0);
}

// The linker kept UnitAIModule's identical getter (0x4dddb0) and
// CommStateJoinGame's identical setter (0x5aefd0).
int PlayerProfiles::getCurrent()
{
    return m_current;
}

void PlayerProfiles::setCurrent(int index)
{
    m_current = index;
}
