// gamesoundeffectsmanager.cpp: the sounds of the interface and of the game's
// events (gamesoundeffectsmanager.h). The sounds themselves are the engine's
// (the sound manager loads them, a StaticSoundTrigger plays one); only which
// sounds there are, under which numbers, is decided here.
//
// The file runs from 0x62b2c0 to 0x62be30. The compiler emits a file's
// functions in the order of their decorated names: the constructor (`??0`),
// the lambda's operator() (`??R`), then GetSound (upper case), then create,
// createInterfaceSounds, cueSound and destroy (lower case). In front of it lie
// GameMusicManager's functions, ending with its deleting destructor (`??_G`,
// 0x62b1c0), which cannot precede a constructor in one file; behind it,
// SteamLobbyConnectCommandLineHandler's deleting destructor (0x62be30) cannot
// follow `destroy` in one.

#include "game/sound/gamesoundeffectsmanager.h"

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/sound/soundmanager.h"
#include "engine/sound/staticsound.h"
#include "engine/sound/staticsoundtrigger.h"

// Defined here.

GameSoundEffectsManager *g_gameSoundEffectsManager;

// 0x62b2c0
GameSoundEffectsManager::GameSoundEffectsManager()
{
}

// 0x62b580
ref_ptr<SoundTrigger> GameSoundEffectsManager::GetSound(unsigned int index) const
{
    if (index == static_cast<unsigned int>(-1))
        return ref_ptr<SoundTrigger>();
    return m_sounds.at(index);
}

// 0x62b600
Result GameSoundEffectsManager::create()
{
    g_gameSoundEffectsManager = new GameSoundEffectsManager();
    return Result();
}

// 0x62b6b0, 0x62b370 (lambda)
// The chat's sound is added twice; the second, which plays differently,
// replaces the first. The spies' and the treaty's sounds have the same
// resource.
void GameSoundEffectsManager::createInterfaceSounds()
{
    auto add = [this](int index, const char *file, unsigned int id, int playMode, float volume) {
        ref_ptr<StaticSound> sound =
            g_soundManager->getStaticSound(ResourceName(id, FilePath(StoragePoint::NONE, file), 'wav '), 1);
        ref_ptr<SoundTrigger> trigger(new StaticSoundTrigger(sound, playMode, volume, 1.0f));
        m_sounds[index] = trigger;
    };
    add(0, "button1.wav", 50300, 1, 1.0f);
    add(1, "button2.wav", 50301, 1, 1.0f);
    add(2, "chatrcvd.wav", 50302, 1, 1.0f);
    add(28, "button3.wav", 50331, 1, 1.0f);
    add(29, "button4.wav", 50332, 1, 1.0f);
    add(30, "button5.wav", 50333, 1, 1.0f);
    add(31, "button6.wav", 50334, 1, 1.0f);
    add(32, "button7.wav", 50335, 1, 1.0f);
    add(33, "button8.wav", 50336, 1, 1.0f);
    add(34, "button9.wav", 50337, 1, 1.0f);
    add(35, "rollover.wav", 50338, 1, 1.0f);
    add(2, "chatrcvd.wav", 50302, 2, 1.0f);
    add(3, "cantdo.wav", 50303, 1, 1.0f);
    add(4, "tribute.wav", 50304, 2, 1.0f);
    add(5, "resdone.wav", 50305, 1, 1.0f);
    add(6, "pkilled.wav", 50306, 2, 1.0f);
    add(7, "pdropped.wav", 50307, 1, 1.0f);
    add(8, "mstart.wav", 50308, 1, 1.0f);
    add(9, "mdone.wav", 50309, 1, 1.0f);
    add(10, "mkilled.wav", 50310, 1, 1.0f);
    add(11, "artheld.wav", 50311, 1, 1.0f);
    add(12, "artlost.wav", 50312, 1, 1.0f);
    add(13, "convwarn.wav", 50313, 1, 1.0f);
    add(14, "convdone.wav", 50314, 2, 1.0f);
    add(15, "atakwarn.wav", 50315, 1, 1.0f);
    add(16, "enemwarn.wav", 50316, 1, 1.0f);
    add(17, "flare.wav", 50317, 1, 1.0f);
    add(18, "needres.wav", 50318, 1, 1.0f);
    add(19, "housing.wav", 50322, 1, 1.0f);
    add(20, "loosebld.wav", 50323, 1, 1.0f);
    add(21, "takebld.wav", 50324, 1, 1.0f);
    add(22, "archupg.wav", 50325, 1, 1.0f);
    add(23, "fortupg.wav", 50326, 1, 1.0f);
    add(24, "flaresnd.wav", 50327, 1, 1.0f);
    add(25, "farmdied.wav", 50328, 1, 1.0f);
    add(26, "gather.wav", 50329, 1, 1.0f);
    add(27, "resdone2.wav", 50330, 1, 1.0f);
    add(36, "needhous.wav", 50354, 1, 1.0f);
    add(37, "capsheep.wav", 50355, 1, 1.0f);
    add(38, "capgaia.wav", 50356, 1, 1.0f);
    add(39, "townbell.wav", 50357, 1, 1.0f);
    add(40, "townrcal.wav", 50358, 1, 1.0f);
    add(41, "buy.wav", 50360, 1, 1.0f);
    add(42, "sell.wav", 50361, 1, 1.0f);
    add(43, "gatel.wav", 50362, 1, 1.0f);
    add(44, "gateu.wav", 50363, 1, 1.0f);
    add(45, "objctive.wav", 50364, 1, 1.0f);
    add(46, "puprelic.wav", 50365, 1, 1.0f);
    add(47, "wolfwarn.wav", 50366, 1, 1.0f);
    add(48, "spies.wav", 50367, 1, 1.0f);
    add(49, "treaty.wav", 50367, 1, 1.0f);
    add(50, "athiesm.wav", 50368, 1, 1.0f);
}

// 0x62bce0
void GameSoundEffectsManager::cueSound(unsigned int index, int, int)
{
    const ref_ptr<SoundTrigger> &sound = GetSound(index);
    if (sound.pointer != NULL)
        sound.pointer->play();
}

// 0x62bd60
Result GameSoundEffectsManager::destroy()
{
    delete g_gameSoundEffectsManager;
    g_gameSoundEffectsManager = NULL;
    return Result();
}
