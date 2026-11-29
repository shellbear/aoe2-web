// gamesoundeffectsmanager.h: the sounds of the interface and of the game's
// events (clicks, chat, warnings, tributes...), each played by a trigger the
// manager keeps under a number.
//
// Original path: not known; game/sound/ is provisional (the file lies among
// the game's files, between game/settings/ and game/ui/, behind
// GameMusicManager's). The class name is from RTTI
// (Singleton<GameSoundEffectsManager>); the other names are ours.

#pragma once

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class GameSoundEffectsManager;
class SoundTrigger;

// The one there is (0xaf2c50).
extern GameSoundEffectsManager *g_gameSoundEffectsManager;

// Not a class with a pointer member as /sdl counts them (an array does not
// count): a new one is not zeroed before its constructor runs.
class GameSoundEffectsManager {
public:
    // How many sounds there are.
    enum { SoundCount = 51 };

    GameSoundEffectsManager();                                  // 0x62b2c0

    // The trigger of a sound; none for -1.
    ref_ptr<SoundTrigger> GetSound(unsigned int index) const;   // 0x62b580
    static Result create();                                     // 0x62b600
    // Loads the interface's and the game events' sounds (createContent).
    void createInterfaceSounds();                               // 0x62b6b0
    // Plays a sound if it is loaded. The callers pass 0 for the other two
    // arguments, which are not used.
    void cueSound(unsigned int index, int, int);                // 0x62bce0
    static Result destroy();                                    // 0x62bd60

    std::array<ref_ptr<SoundTrigger>, SoundCount> m_sounds;     // +0x0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(GameSoundEffectsManager) == 0xcc, "");
#endif
