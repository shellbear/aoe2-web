// staticsound.cpp: the static sounds (staticsound.h). Partly reconstructed:
// their making, loading, playing and destruction, and the instances of the
// tree's and the list's templates the file holds.
//
// The file runs from 0x46c770 to 0x46d5e0. The compiler emits a file's
// functions in the order of their decorated names: the instance of a
// function template (std::vector<char>::_Resize, 0x46c770), the constructor,
// the destructors (of the list, of the tree, its own and the deleting one),
// the members of the tree's and the list's templates, then the class's
// members in lower case (0x46cf20 to 0x46d5d0). StaticSoundPlayer's file
// lies in front of it (its members end at 0x46c760), the streamed sounds'
// list behind it (engine/sound/streamingsounds.cpp, from 0x46d5e0). Its
// data is the tree of the sounds (0xada238, made by the static initialiser
// 146, 0x410b50, which registers its destructor).
//
// Not written here:
//   0x46c770               std::vector<char>::_Resize, an instance of the
//                          standard library's template for the lambda of
//                          resize(size, value)
// The deleting destructor (0x46caf0, the compiler's) is claimed on the
// destructor's comment.
// isLoaded is the same bytes as StaticSoundPlayer's slot 2, and the linker
// kept that copy (0x46c620).
//
// The players' own functions are not reconstructed (StaticSoundPlayer's unit
// begins at 0x46ab60, with Sound's): the ones StaticSound and its own file
// call are declared in staticsound.h's stub of the class, as stops.

#include "engine/sound/staticsound.h"

#include <stddef.h>
#include <string.h>

#include <vector>

#include <windows.h>
#include <dsound.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"

// A .wav file's first 0x2c bytes: the RIFF header, the format chunk of PCM
// samples and the header of the chunk that follows it.
struct WaveFileHeader {
    char riff[4];                   // +0x0, "RIFF"
    unsigned int riffSize;          // +0x4
    char wave[4];                   // +0x8, "WAVE"
    char format[4];                 // +0xc, "fmt "
    unsigned int formatSize;        // +0x10
    unsigned short formatTag;       // +0x14, 1 for PCM
    unsigned short channels;        // +0x16
    unsigned int samplesPerSecond;  // +0x18
    unsigned int bytesPerSecond;    // +0x1c
    unsigned short blockAlign;      // +0x20
    unsigned short bitsPerSample;   // +0x22
    char chunk[4];                  // +0x24, "data", or "fact" in front of it
    unsigned int chunkSize;         // +0x28
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(WaveFileHeader, formatTag) == 0x14, "");
static_assert(offsetof(WaveFileHeader, chunk) == 0x24, "");
static_assert(sizeof(WaveFileHeader) == 0x2c, "");
#endif

// 0x410b50 (static initialiser 146)
IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder> g_staticSounds;

// 0x46c620 (StaticSoundPlayer's slot 2, the same bytes)
bool StaticSound::isLoaded() const
{
    return m_buffer != NULL;
}

// 0x46c930
StaticSound::StaticSound(const ResourceName &name, unsigned int kind)
    : m_name(name), m_kind(kind), m_bufferPlayer(NULL)
{
    memset(&m_description, 0, sizeof(m_description));
    memset(&m_format, 0, sizeof(m_format));
    g_staticSounds.Insert(this);
    reload();
}

// 0x46ca30
template
IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::~IntrusiveList();

// 0x46ca40
template
IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::~IntrusiveTree();

// 0x46ca50, 0x46caf0 (deleting)
StaticSound::~StaticSound()
{
    g_staticSounds.Remove(this);
}

// 0x46cb20
template
StaticSound *IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::GetFirst();

// 0x46cb60
template
StaticSoundPlayer *IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::GetNext(StaticSoundPlayer *element);

// 0x46cb80
template
StaticSound *IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::GetNext(StaticSound *element);

// 0x46cbc0
template
void IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::Insert(StaticSound *element);

// 0x46ccb0
// InsertHelp: its descent's comparison expanded, the one after the loop
// called (the order's InLoop, intrusivetree.h: 0.918).
// The executable reads the new element's place and number once before the
// loop, where this build reads them in it (the same calls of FromLink).
template
void IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x46cdb0
template
void IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::Remove(StaticSound *element);

// 0x46ce70
template
void IntrusiveList<StaticSoundPlayer, &StaticSoundPlayer::m_link>::RemoveAll();

// 0x46cec0
template
void IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::RemoveAll();

// 0x46cf10
template
IntrusiveTreeLink *IntrusiveTree<StaticSound, &StaticSound::m_treeLink, StaticSoundOrder>::ToLink(StaticSound *element);

// 0x46cf20
// A player of this sound, of the state 1 that play gives and cutPlayers cuts
// (+0x30 of the player), and one more reference to the sound.
ref_ptr<StaticSoundPlayer> StaticSound::createPlayer(int unk)
{
    ref_ptr<StaticSoundPlayer> player(new StaticSoundPlayer(this, unk));
    return player;
}

// 0x46d000
// The players that are playing and were made for play (+0x30 is 1) fade out
// over 0.2 seconds and stop.
void StaticSound::cutPlayers()
{
    for (StaticSoundPlayer *player = m_players.GetFirst(); player != NULL; player = m_players.GetNext(player)) {
        if (player->getUnk0x30() == 1) {
            player->setFade(0.2f, 0.2f);
            player->fadeOut();
        }
    }
}

// 0x46d050
String StaticSound::describe()
{
    return String("StaticSound: %s\n", m_name.getDescription().cString());
}

// 0x46d110
int StaticSound::getPlayingCount()
{
    int count = 0;
    for (StaticSoundPlayer *player = m_players.GetFirst(); player != NULL; player = m_players.GetNext(player)) {
        if (player->isPlaying())
            ++count;
    }
    return count;
}

// A read of the file, its Result returned as the executable's flagged
// temporary (lever p).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    return file->Read(data, size);
}

// 0x46d150
// The buffer's format is described by a local: the description keeps its
// address after the function has returned (DirectSound copies the format
// when it makes the buffer). A failure to lock the buffer still counts as
// loaded. The results of the reads past a "fact" chunk are not checked.
// Same 0.874 (the file a one-element array
// `= {NULL}`, levers ag and ba; the two checked reads go through
// readFile): the calls and tests match in order; left, the Results'
// destructors the executable calls out of line and the frame's slots
// (layout only, not chased further). The file's null is
// stored again (lever dx, nullscan; nothing is released).
bool StaticSound::load()
{
    std::vector<char> data;
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    if (!m_name.openFile(file))
        return false;
    WaveFileHeader header;
    if (!readFile(file[0].pointer, static_cast<void *>(&header), sizeof(header)))
        return false;
    if (strncmp(header.riff, "RIFF", 4) != 0 || header.formatTag != 1)
        return false;
    if (strncmp(header.chunk, "data", 4) != 0) {
        if (strncmp(header.chunk, "fact", 4) != 0)
            return false;
        // The fact chunk's 4 bytes, then the header of the data chunk.
        file[0].pointer->Read(&header.chunkSize);
        file[0].pointer->Read(static_cast<void *>(header.chunk), 4);
        file[0].pointer->Read(&header.chunkSize);
    }
    unsigned int size = header.chunkSize;
    data.resize(size, 0);
    if (!readFile(file[0].pointer, static_cast<void *>(data.data()), data.size()))
        return false;

    WAVEFORMATEX format;
    format.wFormatTag = header.formatTag;
    format.nChannels = header.channels;
    format.nSamplesPerSec = header.samplesPerSecond;
    format.nAvgBytesPerSec = header.bytesPerSecond;
    format.nBlockAlign = header.blockAlign;
    format.wBitsPerSample = header.bitsPerSample;
    format.cbSize = 0;
    m_description.dwSize = sizeof(DSBUFFERDESC);
    m_description.dwFlags = DSBCAPS_STATIC | DSBCAPS_LOCSOFTWARE | DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN |
                            DSBCAPS_CTRLVOLUME;
    m_description.dwBufferBytes = size;
    m_description.dwReserved = 0;
    m_description.lpwfxFormat = &format;
    IDirectSound8 *directSound = g_soundManager->m_directSound;
    if (FAILED(directSound->CreateSoundBuffer(&m_description, &m_buffer, NULL)))
        return false;

    void *audio1;
    DWORD bytes1;
    void *audio2;
    DWORD bytes2;
    if (m_buffer.GetInterfacePtr()->Lock(0, size, &audio1, &bytes1, &audio2, &bytes2, 0) == DS_OK) {
        copyBytes(static_cast<char *>(audio1), data.data(), bytes1);
        if (bytes2 != 0)
            copyBytes(static_cast<char *>(audio2), data.data() + bytes1, bytes2);
        m_buffer.GetInterfacePtr()->Unlock(audio1, bytes1, audio2, bytes2);
    }
    return true;
}

// 0x46d500
// The player is a new one of state 1, made after the players that were
// playing were cut or found none to be, and the caller holds it: it is let go
// of, and so stops, when the sound ends.
void StaticSound::play(int playMode, float volume, float unk)
{
    if (playMode == 2) {
        if (getPlayingCount() != 0)
            return;
    } else if (playMode == 1) {
        cutPlayers();
    }
    ref_ptr<StaticSoundPlayer> player = createPlayer(1);
    player.pointer->setVolume(volume);
    player.pointer->setUnk0x10(unk);
    player.pointer->start();
}

// 0x46d5d0
void StaticSound::reload()
{
    if (g_soundManager->m_directSound)
        load();
}
