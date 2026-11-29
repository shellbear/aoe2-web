// soundmanager.cpp: the sounds of the game (soundmanager.h). Partly
// reconstructed: the manager's creation, destruction and update, the
// getting of a static sound, and the instances of the templates the file
// holds.
//
// The unit runs from 0x46b5b0 to 0x46bfc0, behind sound::Mixer's functions
// (0x46b390, 0x46b510) and in front of StaticSoundTrigger's constructor
// (engine/sound/staticsoundtrigger.cpp); the manager's global is 0xada234.
// In it but written elsewhere: the deleting destructor (0x46b770), which the
// compiler writes. The streamed sound createStreamingSound makes, and the
// stopping of the others, are streamingsounds.h's, not reconstructed yet.
// The name createStreamingSound is ours, chosen to sort in front of
// getStaticSound.
//
// DirectSound itself is the browser's (platform/web/dsound.cpp, over Web
// Audio); the manager's use of it is the game's. The names reloadSounds
// and setupDirectSound are ours, chosen to sort between getStaticSound and
// update.

#include "engine/sound/soundmanager.h"

#include <stddef.h>
#include <string.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/staticsound.h"
#include "engine/sound/streamingsounds.h"

SoundManager *g_soundManager;

// 0x46b5b0
SoundManager::SoundManager() : m_window(NULL), m_streams(NULL)
{
    m_streams = new StreamingSoundList();
}

// 0x46b670
template
IntrusiveList<Sound, &Sound::m_playingLink>::~IntrusiveList();

// 0x46b680
template
IntrusiveList<Sound, &Sound::m_soundLink>::~IntrusiveList();

// 0x46b690, 0x46b770 (deleting)
SoundManager::~SoundManager()
{
    m_playing.RemoveAll();
    for (Sound *sound = m_sounds.GetFirst(); sound != NULL; sound = m_sounds.GetFirst())
        delete sound;
    delete m_streams;
}

// 0x46b7a0
template
StaticSound *IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::Find<ResourceName>(
    const ResourceName &key);

// 0x46b920
template
StaticSound *IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::FromLink(IntrusiveTreeLink *link);

// 0x46b930
template
Sound *IntrusiveList<Sound, &Sound::m_playingLink>::GetNext(Sound *element);

// 0x46b950
template
Sound *IntrusiveList<Sound, &Sound::m_soundLink>::GetNext(Sound *element);

// 0x46b970
template
void IntrusiveList<Sound, &Sound::m_playingLink>::RemoveAll();

// 0x46b9c0
template
void IntrusiveList<Sound, &Sound::m_soundLink>::RemoveAll();

// 0x46ba10
// 0.889: the executable copies the new player's counted pointer into the
// result and then lets go of its own (an increment and a decrement), where
// this build moves it. The original likely returned a counted pointer of
// another type, converted (ref_ptr<StreamingSoundPlayer>), which ref_ptr
// here cannot do.
ref_ptr<Sound> SoundManager::createStreamingSound(ResourceName name, int kind, int unk2)
{
    if (name.m_resourceId == 0 && name.m_filePath.m_fileName.Length() == 0)
        return ref_ptr<Sound>();
    if (m_streams->countPlayers(name, unk2) != 0)
        m_streams->stopPlayers(name, unk2);
    ref_ptr<Sound> sound = new StreamingSoundPlayer(name, kind, unk2);
    return sound;
}

// 0x46bba0
// A sound loaded already is shared, whatever kind it was loaded as.
ref_ptr<StaticSound> SoundManager::getStaticSound(ResourceName name, unsigned int kind)
{
    ref_ptr<StaticSound> sound = g_staticSounds.Find(name);
    if (sound.pointer == NULL)
        sound = new StaticSound(name, kind);
    return sound;
}

// 0x46bca0
// Each sound's slot 5, which loads its sound again into the output.
void SoundManager::reloadSounds()
{
    for (Sound *sound = m_sounds.GetFirst(); sound != NULL; sound = m_sounds.GetNext(sound))
        sound->loadBuffer();
}

// 0x46bcd0
// DirectSound for the window, with the priority to set the format of its
// primary buffer: 44.1 kHz, 16 bits, stereo, played all the time (the
// frequency given is not read). The sounds made before are loaded into it.
// Same 0.93: the executable zeroes the whole of the two descriptions before
// it sets their fields, where this build leaves out the stores the field
// assignments make dead. Both cleared by a byte loop (lever er)
// 0.919: rejected.
Result SoundManager::setupDirectSound(HWND window, unsigned int frequency)
{
    m_window = window;
    IDirectSound8Ptr directSound;
    IDirectSoundBufferPtr primaryBuffer;
    if (FAILED(DirectSoundCreate(NULL, reinterpret_cast<LPDIRECTSOUND *>(&directSound), NULL)))
        return Result(0, "", 0, "Failed to create DirectSound");
    if (FAILED(directSound.GetInterfacePtr()->SetCooperativeLevel(window, DSSCL_PRIORITY)))
        return Result(0, "", 0, "Failed to set DirectSound cooperative level");
    DSBUFFERDESC description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(DSBUFFERDESC);
    description.dwFlags = DSBCAPS_PRIMARYBUFFER;
    description.dwBufferBytes = 0;
    description.lpwfxFormat = NULL;
    if (FAILED(directSound.GetInterfacePtr()->CreateSoundBuffer(&description, &primaryBuffer, NULL)))
        return Result(0, "", 0, "Failed to create DirectSound primary buffer");
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 44100;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.wBitsPerSample / 8 * format.nChannels;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    format.cbSize = 0;
    if (FAILED(primaryBuffer.GetInterfacePtr()->SetFormat(&format)))
        return Result(0, "", 0, "Failed to set DirectSound primary buffer format");
    if (FAILED(primaryBuffer.GetInterfacePtr()->Play(0, 0, DSBPLAY_LOOPING)))
        return Result(0, "", 0, "Failed to play DirectSound primary buffer");
    m_directSound = directSound;
    m_primaryBuffer = primaryBuffer;
    reloadSounds();
    return Result();
}

// 0x46bf70
// A sound that has finished is deleted, whatever counts references to it.
void SoundManager::update(double elapsed)
{
    Sound *sound = m_playing.GetFirst();
    while (sound != NULL) {
        Sound *next = m_playing.GetNext(sound);
        if (!sound->update(elapsed))
            delete sound;
        sound = next;
    }
}
