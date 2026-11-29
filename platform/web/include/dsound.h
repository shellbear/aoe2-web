// The part of DirectSound (dsound.h) the reconstructed game uses, for the
// browser build, as the SDK declares it. platform/web/dsound.cpp implements
// it over Web Audio.

#pragma once

#include <windows.h>

#ifndef DECLARE_IUNKNOWN_DEFINED
#define DECLARE_IUNKNOWN_DEFINED
// The base of every COM interface.
struct IUnknown {
    virtual HRESULT WINAPI QueryInterface(const GUID &riid, void **ppvObject) = 0;
    virtual ULONG WINAPI AddRef() = 0;
    virtual ULONG WINAPI Release() = 0;
};
#endif
typedef IUnknown *LPUNKNOWN;

// What the SDK's windows.h brings in through winerror.h and mmsystem.h (the
// latter packs its structures to 1 byte).
#ifndef FAILED
#define S_OK ((HRESULT)0L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif
#ifndef _WAVEFORMATEX_
#define _WAVEFORMATEX_
#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
} WAVEFORMATEX, *PWAVEFORMATEX, *LPWAVEFORMATEX;
#pragma pack(pop)
#endif
typedef const WAVEFORMATEX *LPCWAVEFORMATEX;

#define DS_OK S_OK
#define DSERR_GENERIC ((HRESULT)0x80004005L)
#define DSERR_INVALIDPARAM ((HRESULT)0x80070057L)
#define DSERR_NOINTERFACE ((HRESULT)0x80004002L)
#define DSERR_UNSUPPORTED ((HRESULT)0x80004001L)

#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM 1
#endif

#define DSSCL_NORMAL 0x00000001
#define DSSCL_PRIORITY 0x00000002
#define DSSCL_EXCLUSIVE 0x00000003
#define DSSCL_WRITEPRIMARY 0x00000004

#define DSBPLAY_LOOPING 0x00000001
#define DSBSTATUS_PLAYING 0x00000001
#define DSBSTATUS_BUFFERLOST 0x00000002
#define DSBSTATUS_LOOPING 0x00000004
#define DSBLOCK_FROMWRITECURSOR 0x00000001
#define DSBLOCK_ENTIREBUFFER 0x00000002

#define DSBFREQUENCY_ORIGINAL 0
#define DSBFREQUENCY_MIN 100
#define DSBFREQUENCY_MAX 200000
#define DSBPAN_LEFT -10000
#define DSBPAN_CENTER 0
#define DSBPAN_RIGHT 10000
#define DSBVOLUME_MIN -10000
#define DSBVOLUME_MAX 0

// A buffer's description (DirectSound 7 and on: with its 3D algorithm).
typedef struct _DSBUFFERDESC {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwBufferBytes;
    DWORD dwReserved;
    LPWAVEFORMATEX lpwfxFormat;
    GUID guid3DAlgorithm;
} DSBUFFERDESC, *LPDSBUFFERDESC;
typedef const DSBUFFERDESC *LPCDSBUFFERDESC;

#define DSBCAPS_PRIMARYBUFFER 0x00000001
#define DSBCAPS_STATIC 0x00000002
#define DSBCAPS_LOCHARDWARE 0x00000004
#define DSBCAPS_LOCSOFTWARE 0x00000008
#define DSBCAPS_CTRL3D 0x00000010
#define DSBCAPS_CTRLFREQUENCY 0x00000020
#define DSBCAPS_CTRLPAN 0x00000040
#define DSBCAPS_CTRLVOLUME 0x00000080

struct IDirectSound;
struct IDirectSoundBuffer;
typedef IDirectSound *LPDIRECTSOUND;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;
typedef struct _DSCAPS DSCAPS, *LPDSCAPS;
typedef struct _DSBCAPS DSBCAPS, *LPDSBCAPS;
typedef const GUID *LPCGUID;
typedef LONG *LPLONG;

// The methods in the order of their slots, as the SDK declares them.
struct IDirectSound : public IUnknown {
    virtual HRESULT WINAPI CreateSoundBuffer(LPCDSBUFFERDESC pcDSBufferDesc, LPDIRECTSOUNDBUFFER *ppDSBuffer,
                                             LPUNKNOWN pUnkOuter) = 0;
    virtual HRESULT WINAPI GetCaps(LPDSCAPS pDSCaps) = 0;
    virtual HRESULT WINAPI DuplicateSoundBuffer(LPDIRECTSOUNDBUFFER pDSBufferOriginal,
                                                LPDIRECTSOUNDBUFFER *ppDSBufferDuplicate) = 0;
    virtual HRESULT WINAPI SetCooperativeLevel(HWND hwnd, DWORD dwLevel) = 0;
    virtual HRESULT WINAPI Compact() = 0;
    virtual HRESULT WINAPI GetSpeakerConfig(LPDWORD pdwSpeakerConfig) = 0;
    virtual HRESULT WINAPI SetSpeakerConfig(DWORD dwSpeakerConfig) = 0;
    virtual HRESULT WINAPI Initialize(LPCGUID pcGuidDevice) = 0;
};

struct IDirectSound8 : public IDirectSound {
    virtual HRESULT WINAPI VerifyCertification(LPDWORD pdwCertified) = 0;
};

struct IDirectSoundBuffer : public IUnknown {
    virtual HRESULT WINAPI GetCaps(LPDSBCAPS pDSBufferCaps) = 0;
    virtual HRESULT WINAPI GetCurrentPosition(LPDWORD pdwCurrentPlayCursor, LPDWORD pdwCurrentWriteCursor) = 0;
    virtual HRESULT WINAPI GetFormat(LPWAVEFORMATEX pwfxFormat, DWORD dwSizeAllocated, LPDWORD pdwSizeWritten) = 0;
    virtual HRESULT WINAPI GetVolume(LPLONG plVolume) = 0;
    virtual HRESULT WINAPI GetPan(LPLONG plPan) = 0;
    virtual HRESULT WINAPI GetFrequency(LPDWORD pdwFrequency) = 0;
    virtual HRESULT WINAPI GetStatus(LPDWORD pdwStatus) = 0;
    virtual HRESULT WINAPI Initialize(LPDIRECTSOUND pDirectSound, LPCDSBUFFERDESC pcDSBufferDesc) = 0;
    virtual HRESULT WINAPI Lock(DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1,
                                LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags) = 0;
    virtual HRESULT WINAPI Play(DWORD dwReserved1, DWORD dwPriority, DWORD dwFlags) = 0;
    virtual HRESULT WINAPI SetCurrentPosition(DWORD dwNewPosition) = 0;
    virtual HRESULT WINAPI SetFormat(LPCWAVEFORMATEX pcfxFormat) = 0;
    virtual HRESULT WINAPI SetVolume(LONG lVolume) = 0;
    virtual HRESULT WINAPI SetPan(LONG lPan) = 0;
    virtual HRESULT WINAPI SetFrequency(DWORD dwFrequency) = 0;
    virtual HRESULT WINAPI Stop() = 0;
    virtual HRESULT WINAPI Unlock(LPVOID pvAudioPtr1, DWORD dwAudioBytes1, LPVOID pvAudioPtr2,
                                  DWORD dwAudioBytes2) = 0;
    virtual HRESULT WINAPI Restore() = 0;
};

#ifdef __cplusplus
extern "C" {
#endif
extern const GUID IID_IDirectSound;
extern const GUID IID_IDirectSound8;
extern const GUID IID_IDirectSoundBuffer;
#ifdef __cplusplus
}
#endif

extern "C" HRESULT WINAPI DirectSoundCreate(LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter);
