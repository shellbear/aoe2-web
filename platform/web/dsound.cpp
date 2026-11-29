// DirectSound for the browser build, over Web Audio (docs/reconstruction.md,
// "What to rewrite": the sound output is replaced, the game's use of it is
// the game's own: SoundManager::setupDirectSound, StaticSound::load).
//
// What the game asks of DirectSound: a device with a primary buffer whose
// format it sets and which it plays, and secondary buffers of PCM it locks,
// fills, unlocks and plays, stops, positions, and sets the volume, the pan
// and the frequency of. Here a secondary buffer keeps its bytes; Unlock hands
// them to the page, which makes an AudioBuffer of them, and Play starts an
// AudioBufferSourceNode through a gain and a stereo panner. The primary
// buffer only keeps its format: Web Audio mixes.
//
// Without Web Audio (under Node) the buffers work the same but nothing is
// heard, and a buffer that is played has finished at once
// ("deferred: sound without Web Audio"). A page may only start sound once
// the player has done something on it: the context starts suspended and
// resumes at the first key or click.

#include <dsound.h>

#include <math.h>
#include <string.h>

#include <vector>

#include <emscripten.h>

void Deferred(const char *what);

// DirectSound's interface identifiers, which the game's COM pointers name.
extern "C" const GUID IID_IDirectSound = {0x279afa83, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};
extern "C" const GUID IID_IDirectSound8 = {0xc50a7e93, 0xf395, 0x4834, {0x9e, 0xf6, 0x7f, 0xa9, 0x9d, 0xe5, 0x09, 0x66}};
extern "C" const GUID IID_IDirectSoundBuffer = {0x279afa85, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};

// --- the page's side ------------------------------------------------------------------------

// Whether the page has Web Audio; makes the context the first time, and has
// it resume at the player's first key or click.
EM_JS(int, WebAudioStart, (void), {
    if (Module.webAudio !== undefined)
        return Module.webAudio.context ? 1 : 0;
    Module.webAudio = {context : null, buffers : {}, voices : {}};
    var AudioContextType = typeof AudioContext !== 'undefined' ? AudioContext
                         : (typeof webkitAudioContext !== 'undefined' ? webkitAudioContext : null);
    if (!AudioContextType)
        return 0;
    var context = new AudioContextType();
    Module.webAudio.context = context;
    // Every voice leaves through one node, so that the page's recorder
    // (demo/record.js) can take the game's sound there.
    Module.webAudio.output = context.createGain();
    Module.webAudio.output.connect(context.destination);
    if (typeof document !== 'undefined') {
        var resume = function() {
            if (context.state !== 'running')
                context.resume();
        };
        ['pointerdown', 'mousedown', 'keydown', 'touchend'].forEach(function(name) {
            document.addEventListener(name, resume, true);
        });
    }
    return 1;
});

// Makes the AudioBuffer of a buffer's PCM (8-bit unsigned or 16-bit signed,
// the channels interleaved).
EM_JS(void, WebAudioUpload, (int id, const unsigned char *data, int bytes, int channels, int rate, int bits), {
    var audio = Module.webAudio;
    if (!audio || !audio.context || channels < 1 || bits < 8 || rate < 3000)
        return;
    var frameBytes = channels * (bits >> 3);
    var frames = Math.floor(bytes / frameBytes);
    if (frames < 1) {
        delete audio.buffers[id];
        return;
    }
    var buffer = audio.context.createBuffer(channels, frames, rate);
    for (var c = 0; c < channels; c++) {
        var out = buffer.getChannelData(c);
        if (bits == 16) {
            for (var i = 0; i < frames; i++) {
                var at = data + i * frameBytes + c * 2;
                var value = HEAPU8[at] | (HEAPU8[at + 1] << 8);
                out[i] = (value >= 0x8000 ? value - 0x10000 : value) / 32768;
            }
        } else {
            for (var i = 0; i < frames; i++)
                out[i] = (HEAPU8[data + i * frameBytes + c] - 128) / 128;
        }
    }
    audio.buffers[id] = buffer;
});

// Plays a buffer from an offset in seconds, through its gain and its pan,
// at a rate (1 for its own frequency); returns 0 when it cannot.
EM_JS(int, WebAudioPlay, (int id, int loop, double offset, double gain, double pan, double rate), {
    var audio = Module.webAudio;
    if (!audio || !audio.context || !audio.buffers[id])
        return 0;
    var context = audio.context;
    var voice = audio.voices[id];
    if (voice) {
        try {
            voice.source.onended = null;
            voice.source.stop();
        } catch (e) {
        }
    }
    var source = context.createBufferSource();
    source.buffer = audio.buffers[id];
    source.loop = loop != 0;
    source.playbackRate.value = rate;
    var gainNode = context.createGain();
    gainNode.gain.value = gain;
    var last = gainNode;
    var panner = null;
    if (context.createStereoPanner) {
        panner = context.createStereoPanner();
        panner.pan.value = pan;
        gainNode.connect(panner);
        last = panner;
    }
    source.connect(gainNode);
    last.connect(audio.output);
    voice = {source : source, gain : gainNode, panner : panner, start : context.currentTime, offset : offset,
             rate : rate, playing : true};
    source.onended = function() {
        voice.playing = false;
    };
    audio.voices[id] = voice;
    source.start(0, Math.max(0, Math.min(offset, source.buffer.duration)));
    return 1;
});

EM_JS(void, WebAudioStop, (int id), {
    var audio = Module.webAudio;
    var voice = audio && audio.voices[id];
    if (!voice)
        return;
    try {
        voice.source.onended = null;
        voice.source.stop();
    } catch (e) {
    }
    voice.playing = false;
});

EM_JS(int, WebAudioIsPlaying, (int id), {
    var audio = Module.webAudio;
    var voice = audio && audio.voices[id];
    return voice && voice.playing ? 1 : 0;
});

// How far the buffer has played, in seconds, wrapped to its length.
EM_JS(double, WebAudioPosition, (int id), {
    var audio = Module.webAudio;
    var voice = audio && audio.voices[id];
    if (!voice || !voice.source.buffer)
        return 0;
    var at = voice.offset + (audio.context.currentTime - voice.start) * voice.rate;
    var length = voice.source.buffer.duration;
    if (length <= 0)
        return 0;
    return voice.source.loop ? at % length : Math.min(at, length);
});

EM_JS(void, WebAudioSet, (int id, double gain, double pan, double rate), {
    var audio = Module.webAudio;
    var voice = audio && audio.voices[id];
    if (!voice)
        return;
    voice.gain.gain.value = gain;
    if (voice.panner)
        voice.panner.pan.value = pan;
    if (voice.rate != rate) {
        voice.offset += (audio.context.currentTime - voice.start) * voice.rate;
        voice.start = audio.context.currentTime;
        voice.rate = rate;
        voice.source.playbackRate.value = rate;
    }
});

EM_JS(void, WebAudioFree, (int id), {
    var audio = Module.webAudio;
    if (!audio)
        return;
    var voice = audio.voices[id];
    if (voice) {
        try {
            voice.source.onended = null;
            voice.source.stop();
        } catch (e) {
        }
        delete audio.voices[id];
    }
    delete audio.buffers[id];
});

// Whether sound can be heard; the first time without it, says so.
static bool HaveWebAudio()
{
    static int state = -1;
    if (state == -1) {
        state = WebAudioStart();
        if (state == 0)
            Deferred("sound without Web Audio");
    }
    return state != 0;
}

static bool SameGuid(const GUID &a, const GUID &b)
{
    return memcmp(&a, &b, sizeof(GUID)) == 0;
}

// --- the buffers ----------------------------------------------------------------------------------

class WebSoundBuffer;

// The bytes and the format of a buffer, which a duplicate shares; the
// version goes up with each Unlock.
struct WebSoundData {
    int references;
    WAVEFORMATEX format;
    std::vector<unsigned char> bytes;
    int version;
};

class WebSoundBuffer : public IDirectSoundBuffer {
public:
    WebSoundBuffer(bool primary, WebSoundData *data)
        : m_references(1), m_primary(primary), m_data(data), m_id(++s_lastId), m_uploadedVersion(-1), m_volume(0),
          m_pan(0), m_frequency(0), m_position(0), m_looping(false), m_playing(false)
    {
        m_data->references++;
    }

    HRESULT WINAPI QueryInterface(const GUID &riid, void **ppvObject) override
    {
        if (ppvObject == NULL)
            return DSERR_INVALIDPARAM;
        if (SameGuid(riid, IID_IDirectSoundBuffer)) {
            AddRef();
            *ppvObject = this;
            return DS_OK;
        }
        *ppvObject = NULL;
        return DSERR_NOINTERFACE;
    }
    ULONG WINAPI AddRef() override { return ++m_references; }
    ULONG WINAPI Release() override
    {
        ULONG references = --m_references;
        if (references == 0) {
            WebAudioFree(m_id);
            if (--m_data->references == 0)
                delete m_data;
            delete this;
        }
        return references;
    }

    HRESULT WINAPI GetCaps(LPDSBCAPS) override { return DSERR_UNSUPPORTED; }
    HRESULT WINAPI GetCurrentPosition(LPDWORD playCursor, LPDWORD writeCursor) override
    {
        DWORD position = currentPosition();
        if (playCursor != NULL)
            *playCursor = position;
        if (writeCursor != NULL)
            *writeCursor = position;
        return DS_OK;
    }
    HRESULT WINAPI GetFormat(LPWAVEFORMATEX format, DWORD sizeAllocated, LPDWORD sizeWritten) override
    {
        DWORD size = sizeAllocated < sizeof(WAVEFORMATEX) ? sizeAllocated : sizeof(WAVEFORMATEX);
        if (format != NULL)
            memcpy(format, &m_data->format, size);
        if (sizeWritten != NULL)
            *sizeWritten = format != NULL ? size : sizeof(WAVEFORMATEX);
        return DS_OK;
    }
    HRESULT WINAPI GetVolume(LPLONG volume) override
    {
        *volume = m_volume;
        return DS_OK;
    }
    HRESULT WINAPI GetPan(LPLONG pan) override
    {
        *pan = m_pan;
        return DS_OK;
    }
    HRESULT WINAPI GetFrequency(LPDWORD frequency) override
    {
        *frequency = m_frequency != 0 ? m_frequency : m_data->format.nSamplesPerSec;
        return DS_OK;
    }
    HRESULT WINAPI GetStatus(LPDWORD status) override
    {
        if (m_playing && !m_primary && !WebAudioIsPlaying(m_id)) {
            m_playing = false;
            m_position = 0;
        }
        *status = m_playing ? DSBSTATUS_PLAYING | (m_looping ? DSBSTATUS_LOOPING : 0) : 0;
        return DS_OK;
    }
    HRESULT WINAPI Initialize(LPDIRECTSOUND, LPCDSBUFFERDESC) override { return DS_OK; }
    // The buffer is a ring: a part past its end continues at its start.
    HRESULT WINAPI Lock(DWORD offset, DWORD bytes, LPVOID *audio1, LPDWORD bytes1, LPVOID *audio2, LPDWORD bytes2,
                        DWORD flags) override
    {
        DWORD size = m_data->bytes.size();
        if (m_primary || size == 0)
            return DSERR_INVALIDPARAM;
        if (flags & DSBLOCK_FROMWRITECURSOR)
            offset = currentPosition();
        if (flags & DSBLOCK_ENTIREBUFFER)
            bytes = size;
        if (offset >= size || bytes > size)
            return DSERR_INVALIDPARAM;
        DWORD first = bytes < size - offset ? bytes : size - offset;
        *audio1 = m_data->bytes.data() + offset;
        *bytes1 = first;
        if (audio2 != NULL)
            *audio2 = bytes > first ? m_data->bytes.data() : NULL;
        if (bytes2 != NULL)
            *bytes2 = bytes - first;
        return DS_OK;
    }
    HRESULT WINAPI Play(DWORD, DWORD, DWORD flags) override
    {
        m_looping = (flags & DSBPLAY_LOOPING) != 0;
        m_playing = true;
        if (m_primary)
            return DS_OK;
        if (!HaveWebAudio())
            return DS_OK;
        upload();
        if (!WebAudioPlay(m_id, m_looping, positionSeconds(m_position), gain(), pan(), rate()))
            m_playing = false;
        return DS_OK;
    }
    HRESULT WINAPI SetCurrentPosition(DWORD position) override
    {
        m_position = position < m_data->bytes.size() ? position : 0;
        if (m_playing && !m_primary && HaveWebAudio())
            WebAudioPlay(m_id, m_looping, positionSeconds(m_position), gain(), pan(), rate());
        return DS_OK;
    }
    HRESULT WINAPI SetFormat(LPCWAVEFORMATEX format) override
    {
        if (format == NULL)
            return DSERR_INVALIDPARAM;
        m_data->format = *format;
        return DS_OK;
    }
    HRESULT WINAPI SetVolume(LONG volume) override
    {
        m_volume = volume < DSBVOLUME_MIN ? DSBVOLUME_MIN : volume > DSBVOLUME_MAX ? DSBVOLUME_MAX : volume;
        changed();
        return DS_OK;
    }
    HRESULT WINAPI SetPan(LONG pan) override
    {
        m_pan = pan < DSBPAN_LEFT ? DSBPAN_LEFT : pan > DSBPAN_RIGHT ? DSBPAN_RIGHT : pan;
        changed();
        return DS_OK;
    }
    HRESULT WINAPI SetFrequency(DWORD frequency) override
    {
        m_frequency = frequency;
        changed();
        return DS_OK;
    }
    HRESULT WINAPI Stop() override
    {
        if (m_playing && !m_primary) {
            m_position = currentPosition();
            WebAudioStop(m_id);
        }
        m_playing = false;
        return DS_OK;
    }
    // The bytes go to the page the next time the buffer plays.
    HRESULT WINAPI Unlock(LPVOID, DWORD, LPVOID, DWORD) override
    {
        m_data->version++;
        return DS_OK;
    }
    HRESULT WINAPI Restore() override { return DS_OK; }

    // A buffer that shares this one's bytes (DuplicateSoundBuffer).
    WebSoundBuffer *duplicate() { return new WebSoundBuffer(false, m_data); }

private:
    ~WebSoundBuffer() {}

    // Each buffer, a duplicate too, has its own AudioBuffer on the page.
    void upload()
    {
        if (m_uploadedVersion == m_data->version)
            return;
        m_uploadedVersion = m_data->version;
        const WAVEFORMATEX &format = m_data->format;
        WebAudioUpload(m_id, m_data->bytes.data(), m_data->bytes.size(), format.nChannels, format.nSamplesPerSec,
                       format.wBitsPerSample);
    }
    void changed()
    {
        if (m_playing && !m_primary && HaveWebAudio())
            WebAudioSet(m_id, gain(), pan(), rate());
    }
    // Hundredths of a decibel as a factor.
    double gain() const { return pow(10.0, m_volume / 2000.0); }
    // DirectSound's pan attenuates the other side by hundredths of a
    // decibel; a stereo panner's goes from -1 to 1.
    double pan() const
    {
        double other = 1.0 - pow(10.0, -fabs((double)m_pan) / 2000.0);
        return m_pan < 0 ? -other : other;
    }
    double rate() const
    {
        DWORD own = m_data->format.nSamplesPerSec;
        return m_frequency == 0 || own == 0 ? 1.0 : (double)m_frequency / own;
    }
    double positionSeconds(DWORD position) const
    {
        const WAVEFORMATEX &format = m_data->format;
        return format.nAvgBytesPerSec != 0 ? (double)position / format.nAvgBytesPerSec : 0.0;
    }
    DWORD currentPosition()
    {
        if (!m_playing || m_primary || !HaveWebAudio())
            return m_position;
        const WAVEFORMATEX &format = m_data->format;
        DWORD position = (DWORD)(WebAudioPosition(m_id) * format.nAvgBytesPerSec);
        if (format.nBlockAlign != 0)
            position -= position % format.nBlockAlign;
        DWORD size = m_data->bytes.size();
        return size != 0 ? position % size : 0;
    }

    static int s_lastId;

    ULONG m_references;
    bool m_primary;
    WebSoundData *m_data;
    int m_id;
    int m_uploadedVersion;
    LONG m_volume;
    LONG m_pan;
    DWORD m_frequency;
    DWORD m_position;
    bool m_looping;
    bool m_playing;
};

int WebSoundBuffer::s_lastId;

// --- the device -------------------------------------------------------------------------------------

class WebDirectSound : public IDirectSound8 {
public:
    WebDirectSound() : m_references(1) {}

    HRESULT WINAPI QueryInterface(const GUID &riid, void **ppvObject) override
    {
        if (ppvObject == NULL)
            return DSERR_INVALIDPARAM;
        if (SameGuid(riid, IID_IDirectSound) || SameGuid(riid, IID_IDirectSound8)) {
            AddRef();
            *ppvObject = this;
            return DS_OK;
        }
        *ppvObject = NULL;
        return DSERR_NOINTERFACE;
    }
    ULONG WINAPI AddRef() override { return ++m_references; }
    ULONG WINAPI Release() override
    {
        ULONG references = --m_references;
        if (references == 0)
            delete this;
        return references;
    }

    // A primary buffer has no bytes; a secondary one gets its size and
    // format from the description.
    HRESULT WINAPI CreateSoundBuffer(LPCDSBUFFERDESC description, LPDIRECTSOUNDBUFFER *buffer,
                                     LPUNKNOWN) override
    {
        if (description == NULL || buffer == NULL)
            return DSERR_INVALIDPARAM;
        *buffer = NULL;
        WebSoundData *data = new WebSoundData();
        data->references = 0;
        data->version = 0;
        memset(&data->format, 0, sizeof(data->format));
        bool primary = (description->dwFlags & DSBCAPS_PRIMARYBUFFER) != 0;
        if (!primary) {
            if (description->lpwfxFormat == NULL || description->dwBufferBytes == 0) {
                delete data;
                return DSERR_INVALIDPARAM;
            }
            data->format = *description->lpwfxFormat;
            data->bytes.assign(description->dwBufferBytes, 0);
        }
        *buffer = new WebSoundBuffer(primary, data);
        return DS_OK;
    }
    HRESULT WINAPI GetCaps(LPDSCAPS) override { return DSERR_UNSUPPORTED; }
    HRESULT WINAPI DuplicateSoundBuffer(LPDIRECTSOUNDBUFFER original, LPDIRECTSOUNDBUFFER *duplicate) override
    {
        if (original == NULL || duplicate == NULL)
            return DSERR_INVALIDPARAM;
        *duplicate = static_cast<WebSoundBuffer *>(original)->duplicate();
        return DS_OK;
    }
    HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) override { return DS_OK; }
    HRESULT WINAPI Compact() override { return DS_OK; }
    HRESULT WINAPI GetSpeakerConfig(LPDWORD config) override
    {
        if (config != NULL)
            *config = 0;
        return DS_OK;
    }
    HRESULT WINAPI SetSpeakerConfig(DWORD) override { return DS_OK; }
    HRESULT WINAPI Initialize(LPCGUID) override { return DS_OK; }
    HRESULT WINAPI VerifyCertification(LPDWORD certified) override
    {
        if (certified != NULL)
            *certified = 0;
        return DS_OK;
    }

private:
    ~WebDirectSound() {}

    ULONG m_references;
};

// The device: one for each call, with Web Audio behind it when the page has
// it.
extern "C" HRESULT WINAPI DirectSoundCreate(LPCGUID, LPDIRECTSOUND *directSound, LPUNKNOWN)
{
    if (directSound == NULL)
        return DSERR_INVALIDPARAM;
    HaveWebAudio();
    *directSound = new WebDirectSound();
    return DS_OK;
}
