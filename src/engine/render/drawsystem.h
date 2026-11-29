// drawsystem.h: the draw system (TDrawSystem): the Direct3D 9 device the game
// draws with, the areas it composes the screen from, the palette and its
// texture, and the effects that put them on the screen; the Direct3D surfaces
// the areas draw into (Surface); and the base of the objects that keep
// resources of the device (DeviceResourceUserBase). The game's palette is
// engine/render/palette.h's.
//
// Original path: engine/render/drawsystem.cpp is the path the draw system's
// checks pass (0x451940); that the classes are declared in this header is
// assumed. Class names are from RTTI (TDrawSystem, DeviceResourceUserBase,
// DeviceResourceUser<T>) and from the log texts the surface passes
// ("Surface::HWColorFill"); the names of members and methods are ours, chosen
// to sort where the executable has them (drawsystem.cpp says how). The old
// engine's draw system (RGE, DirectDraw) gave the shape of some: Init with a
// draw type and a screen mode, Paint, the areas.
//
// The device is created over Direct3D 9 and D3DX (d3d9.h, d3dx9.h), which the
// browser build implements over WebGL (platform/web): the methods called here
// are the contract of that implementation (docs, and drawsystem.cpp's header).

#pragma once

#include <stddef.h>

#include <array>
#include <memory>
#include <vector>

#include <windows.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "engine/core/refcounted.h"
#include "engine/core/tarray.h"
#include "engine/reflect/pending.h"
#include "engine/render/comptr.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "ihookkeyandcommands.h"

class TDrawArea;
class TDrawSystem;

// The game's draw system (0xad20b4): the constructor sets it once Direct3D is
// made, the destructor clears it.
extern TDrawSystem *g_drawSystem;
// Direct3D (0xad20a8) and its device (0xad20ac), as the draw system made them:
// other parts of the game create their textures on the device.
extern IDirect3D9 *g_direct3D;
extern IDirect3DDevice9 *g_device;
// The usage the vertex buffers are created with (0xad20b0): 0, or
// D3DUSAGE_SOFTWAREPROCESSING when the device processes vertices in
// software.
extern DWORD g_vertexBufferUsage;

#include "engine/render/palette.h"

// A colour to fill or key a surface with (8 bytes, class name not known):
// a palette index (kind 1) or a colour (kind 3).
struct SurfaceColor {
    enum Kind {
        None = 0,
        Index = 1,
        Rgb = 3
    };

    SurfaceColor() : kind(None) {}
    // A palette index (kind Index); the colour is left as it was. Made in
    // place as an argument (TDrawArea::SetSize, SetTrans).
    SurfaceColor(short kind, unsigned char index) : kind(kind), index(index) {}

    // Makes it a colour; the index is left as it was.
    void SetRgb(unsigned int color)
    {
        kind = Rgb;
        argb = color;
    }

    short kind;                     // +0x0
    unsigned char index;            // +0x2
    unsigned int argb;              // +0x4
};

// An object that keeps resources of the device (DeviceResourceUserBase, by
// RTTI; 4 bytes): the draw system tells it when the device is lost (slot 1)
// and when it is back (slot 2). It is known to the game's draw system from its
// constructor to its destructor.
//
// The names of slots 1 and 2 are ours, chosen to sort where
// DeviceResourceUser<Cursor>'s lie in engine/render/cursor.cpp: slot 2
// (0x44d4d0) in front of Cursor::CreateArea (0x44d4e0), slot 1 (0x44d780)
// behind it and in front of Cursor::ReleaseSurface (0x44d790).
class DeviceResourceUserBase {
public:
    DeviceResourceUserBase();                                       // 0x451650
    virtual ~DeviceResourceUserBase();                              // 0x451f50; slot 0 (0x452320)
    virtual void ReleaseResources() = 0;                            // slot 1, the device is lost
    virtual void AcquireResources() = 0;                            // slot 2, the device is back
};


// A Direct3D 9 surface (Surface, after its log texts; 0x70 bytes, a class
// /sdl zeroes before its constructor): a texture or a plain surface in video
// or system memory, a render target, the back buffer, or a block of system
// memory only, as its type says; locked to draw into, and copied and filled
// with the device's help.
class Surface {
public:
    // The types of surface (the draw area's type, TDrawArea::Init).
    enum Type {
        SystemMemory = 1,           // a plain surface in system memory
        Primary = 2,                // the back buffer: no surface of its own
        Texture = 3,                // a managed texture
        Alpha = 4,                  // 8-bit alpha (A8) in system memory only
        SystemMemory5 = 5,
        SystemMemory6 = 6,
        AlphaTexture = 7,           // a managed A8 texture
        Texture8 = 8,
        RenderTargetTexture = 9,    // a texture to render to
        RenderTarget = 10           // a lockable render target
    };

    Surface(const char *name, IDirect3DDevice9 *device, int width, int height, int bitsPerPixel, bool unused1,
            bool unused2, int type);                                // 0x451670
    ~Surface();                                                     // 0x451f70

    // The device context of the surface, kept until the last release.
    bool AcquireDC(HDC *dc, const char *caller);                    // 0x4523e0
    // The locked bits and pitch, and the size.
    bool GetInfo(void **bits, int *pitch, int *width, int *height); // 0x4532c0
    // Fills a rectangle (all of it for null) with a colour, through the device
    // for a render target and by hand otherwise. True for the primary
    // surface, which has nothing to fill.
    bool HWColorFill(SurfaceColor color, Palette *palette, const RECT *rect);   // 0x453340
    // Copies a rectangle of another surface to one of this, through the device
    // when it can; with flag 1, its transparent colour left out. An 8-bit
    // source is converted with the palette.
    bool HWCopyFrom(const RECT *destination, Surface *source, const RECT *sourceRect, unsigned int flags,
                    Palette *palette);                              // 0x4535b0
    // Whether the surface lives in video memory.
    bool IsVideoMemory();                                           // 0x454140
    bool Lock(void **bits, int *pitch, const char *caller);         // 0x4547a0
    bool ReleaseDC(HDC *dc, const char *caller);                    // 0x454e40
    // The colour the surface's copies leave out.
    bool SetSrcColorKey(const SurfaceColor &color);                 // 0x455410
    bool Unlock(const char *caller);                                // 0x455e10

    IDirect3DDevice9 *m_device;             // +0x0
    int m_type;                             // +0x4
    D3DFORMAT m_format;                     // +0x8
    com_ptr<IDirect3DTexture9> m_texture;   // +0xc
    com_ptr<IDirect3DSurface9> m_surface;   // +0x10
    unsigned char *m_memory;                // +0x14, the bits of a surface in system memory only
    D3DSURFACE_DESC m_description;          // +0x18
    String m_name;                          // +0x38
    int m_width;                            // +0x44
    int m_height;                           // +0x48
    int m_bitsPerPixel;                     // +0x4c
    unsigned int m_lockCount;               // +0x50
    HDC m_dc;                               // +0x54
    void *m_lockedBits;                     // +0x58
    int m_lockedPitch;                      // +0x5c
    SurfaceColor m_colorKey;                // +0x60
    bool m_memoryOnly;                      // +0x68, the bits are m_memory: no surface of the device
    bool m_inSystemMemory;                  // +0x69
    bool m_primary;                         // +0x6a
    bool m_valid;                           // +0x6b, made (any type but the unknown ones)
    bool unk_0x6c;                          // +0x6c
    bool m_isTexture;                       // +0x6d, a texture whose level 0 is m_surface
    bool m_renderTarget;                    // +0x6e
};

// The draw system (TDrawSystem, by RTTI; 0x294 bytes): one for the game's
// window. The game draws its screens into the UI composition area, its world
// into the terrain surfaces; Paint composes them on the back buffer through
// the effects and presents it.
class TDrawSystem : public IHookKeyAndCommands {
public:
    // Makes Direct3D and reads the display's refresh rate; a failure is
    // passed in `result`.
    TDrawSystem(Result &result);                                    // 0x451940
    virtual ~TDrawSystem();                                         // 0x452000; slot 2 (0x4523b0)
    // Reads a palette file (JASC-PAL, 256 colours) into the player palette
    // `index` (1 to 15).
    // ".pal" is put on the file's name. False when the file is not one.
    virtual bool LoadPalette(const char *file, int index);          // slot 3, 0x454550

    // Makes again what a reset of the device dropped: the back buffer, the
    // effects' state, the downsample areas and textures, the device users'
    // resources.
    void AcquireDeviceObjects();                                    // 0x452450
    Result CheckTextureFormat(D3DFORMAT format);                    // 0x452800
    void ClearBackBuffer();                                         // 0x4528e0
    // Draws the UI composition area over the back buffer (UIOverlay).
    void CompositeUI();                                             // 0x452900
    Result CreatePaletteTexture();                                  // 0x452a20
    Surface *CreateSurface(const char *name, int width, int height, int bitsPerPixel, bool systemMemory,
                           int type);                               // 0x452b30
    // The primary area, the UI composition area, the palette texture and
    // the device objects.
    Result CreateSurfaces();                                        // 0x452bf0
    void CreateTerrainSurfaces();                                   // 0x452eb0
    static int GetBitsPerPixel(D3DFORMAT format);                   // 0x453100
    // The bits per pixel a draw area of a type gets by default.
    int GetDefaultBitsPerPixel(int type);                           // 0x453270
    // The window's size changed (the game's window procedure, WM_SIZE).
    void HookResize(HWND window, UINT message, WPARAM wParam, LPARAM lParam);  // 0x453b80
    // Makes the device for the window: a draw type, a screen mode (1 for a
    // window) and the size of the back buffer.
    Result Init(HINSTANCE instance, HWND window, int palette, int drawType, int screenMode, int width,
                int height, int systemMemory);                      // 0x453c10
    Result InitTextureFormats();                                    // 0x453ff0
    Result LoadEffect(const char *name, com_ptr<ID3DXEffect> *effect);  // 0x454150
    Result LoadEffects();                                           // 0x454320
    // Composes and presents a frame: the terrain with the sprites when
    // `terrain` is set, the UI over it, holding the frame to the frame rate.
    // False when the device is lost. The second argument is not read.
    bool Paint(bool terrain, int unused);                           // 0x4548b0
    void RegisterResourceUser(DeviceResourceUserBase *user);        // 0x454e20
    void ReleaseDeviceObjects();                                    // 0x454e90
    void ResetDevice();                                             // 0x4550b0
    // The mouse pointer: the surface of an area, with its hot spot.
    void SetCursor(TDrawArea *area, const POINT *hotSpot);          // 0x4551c0
    // The sprite and attribute buffers the terrain effect composes.
    void SetDrawBuffers(Surface *sprites, Surface *attributes);     // 0x4551f0
    void SetPalette(ref_ptr<Palette> palette);                      // 0x455320
    void SetShadowAA(bool on);                                      // 0x4553d0
    void SetVSync(bool on);                                         // 0x455430
    // Fits the 4:3 screen in the window and writes the quad that shows it.
    void SetupScreenQuad();                                         // 0x4554b0
    bool ShowCursor(bool show);                                     // 0x455920
    // Draws a part of a texture into a rectangle of a render target
    // (CopyDirect). False without a target.
    bool StretchTexture(IDirect3DTexture9 *texture, IDirect3DSurface9 *target, const RECT *rect, float left,
                        float top, float right, float bottom);      // 0x455940
    // A point of the screen to the window and back.
    void ToWindowPoint(POINT *point);                               // 0x455c60
    void ToScreenPoint(POINT *point);                               // 0x455d20
    void UnRegisterResourceUser(DeviceResourceUserBase *user);      // 0x455dd0
    void UpdatePaletteTexture();                                    // 0x455e80
    void UpdateRefreshRate();                                       // 0x455fb0
    // The size of the window's client area, and of the frame's buffer: the
    // interface's ui::Position (Panel::get_screen_size, 0x483eb0, hands its
    // own result's address straight on to getClientSize).
    ui::Position getClientSize();                                   // 0x456060
    ui::Position getSize();                                         // 0x456110
    void setSize(const POINT &size);                                // 0x456130

    int unk_0x4;                                                    // +0x4
    HINSTANCE m_instance;                                           // +0x8
    HWND m_window;                                                  // +0xc
    ref_ptr<Palette> m_palette;                                     // +0x10
    int unk_0x14;                                                   // +0x14
    std::unique_ptr<TDrawArea> m_uiArea;                            // +0x18, "UI Composition Buffer"
    std::unique_ptr<Surface> m_terrainSurface;                      // +0x1c
    std::unique_ptr<Surface> m_terrainAttributeSurface;             // +0x20
    std::unique_ptr<TDrawArea> m_primaryArea;                       // +0x24, "Primary Surface"
    com_ptr<IDirect3DSurface9> m_backBuffer;                        // +0x28
    int m_downsampleWidth;                                          // +0x2c, 640
    int m_downsampleHeight;                                         // +0x30, 480
    std::unique_ptr<TDrawArea> m_downsampleArea;                    // +0x34
    std::array<std::unique_ptr<TDrawArea>, 2> m_downsampleCopies;   // +0x38
    int m_frameParity;                                              // +0x40, 0 and 1 in turn, a frame each
    com_ptr<IDirect3D9> m_direct3D;                                 // +0x44
    com_ptr<IDirect3DDevice9> m_device;                             // +0x48
    int m_systemMemory;                                             // +0x4c
    int m_width;                                                    // +0x50, of the back buffer
    int m_height;                                                   // +0x54
    int m_bitsPerPixel;                                             // +0x58, 32
    int unk_0x5c;                                                   // +0x5c
    DWORD m_refreshRate;                                            // +0x60, of the display
    int m_screenLeft;                                               // +0x64, where the screen goes in the window
    int m_screenRight;                                              // +0x68
    int m_screenTop;                                                // +0x6c
    int m_screenBottom;                                             // +0x70
    int m_drawType;                                                 // +0x74
    int m_screenMode;                                               // +0x78
    bool m_dynamicTextures;                                         // +0x7c, D3DCAPS2_DYNAMICTEXTURES
    SurfaceColor unk_0x80;                                          // +0x80
    unsigned int *m_playerPalettes[16];                             // +0x88, 256 colours each
    std::vector<void *> unk_0xc8;                                   // +0xc8, nothing here uses it
    D3DCAPS9 m_caps;                                                // +0xd4
    D3DPRESENT_PARAMETERS m_presentParameters;                      // +0x204
    com_ptr<IDirect3DVertexBuffer9> m_screenQuad;                   // +0x23c
    com_ptr<IDirect3DVertexDeclaration9> m_vertexDeclaration;       // +0x240
    com_ptr<ID3DXEffect> m_copyEffect;                              // +0x244, CopyDirect.fxo
    com_ptr<ID3DXEffect> m_terrainEffect;                           // +0x248, CombineTerrainSprite.fxo
    com_ptr<ID3DXEffect> m_overlayEffect;                           // +0x24c, UIOverlay.fxo
    TArray<DeviceResourceUserBase *, GrowByDoubling> m_resourceUsers;  // +0x250
    com_ptr<IDirect3DTexture9> m_paletteTexture;                    // +0x260, 256 x 16
    bool m_paletteDirty;                                            // +0x264
    bool m_playerPalettesDirty;                                     // +0x265
    com_ptr<IDirect3DTexture9> m_spriteTexture;                     // +0x268
    com_ptr<IDirect3DTexture9> m_attributeTexture;                  // +0x26c
    bool m_vsync;                                                   // +0x270
    bool m_deviceLost;                                              // +0x271
    bool m_shadowAA;                                                // +0x272
    std::array<com_ptr<IDirect3DTexture9>, 2> m_downsampleTextures; // +0x274
    bool m_downsample;                                              // +0x27c
    int m_downsampleTextureHeight;                                  // +0x280
    int m_downsampleTextureWidth;                                   // +0x284
    D3DFORMAT m_downsampleTextureFormat;                            // +0x288
    int unk_0x28c;                                                  // +0x28c
    int m_downsampleTexture;                                        // +0x290, which one Paint shows, -1 for none
};

// A device user that hands the two events to the object that owns it
// (DeviceResourceUser<T>, by RTTI; 0xc bytes, DeviceResourceUser<Cursor>'s
// table 0x9afcf4): T::ReleaseSurface and T::CreateArea. Its constructor adds
// it to the draw system it is given as well, and its destructor takes it out
// of that one, so that a user made for the game's draw system is in its list
// twice. All inline; the destructor is kept out of line for unwinding
// (Cursor's, 0x44d220), as are both slots (0x44d780 and 0x44d4d0, jumps to
// the owner's functions).
template <class T>
class DeviceResourceUser : public DeviceResourceUserBase {
public:
    DeviceResourceUser(TDrawSystem *drawSystem, T *owner) : m_drawSystem(drawSystem), m_owner(owner)
    {
        drawSystem->RegisterResourceUser(this);
    }
    virtual ~DeviceResourceUser() { m_drawSystem->UnRegisterResourceUser(this); }
    virtual void ReleaseResources() { m_owner->ReleaseSurface(); }
    virtual void AcquireResources() { m_owner->CreateArea(); }

    TDrawSystem *m_drawSystem;          // +0x4
    T *m_owner;                         // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(Palette) == 0x40c, "");
static_assert(sizeof(SurfaceColor) == 0x8, "");
static_assert(offsetof(Surface, m_description) == 0x18, "");
static_assert(offsetof(Surface, m_name) == 0x38, "");
static_assert(offsetof(Surface, m_colorKey) == 0x60, "");
static_assert(offsetof(Surface, m_renderTarget) == 0x6e, "");
static_assert(sizeof(Surface) == 0x70, "");
static_assert(offsetof(TDrawSystem, m_palette) == 0x10, "");
static_assert(offsetof(TDrawSystem, m_uiArea) == 0x18, "");
static_assert(offsetof(TDrawSystem, m_downsampleCopies) == 0x38, "");
static_assert(offsetof(TDrawSystem, m_device) == 0x48, "");
static_assert(offsetof(TDrawSystem, m_drawType) == 0x74, "");
static_assert(offsetof(TDrawSystem, unk_0x80) == 0x80, "");
static_assert(offsetof(TDrawSystem, m_playerPalettes) == 0x88, "");
static_assert(offsetof(TDrawSystem, m_caps) == 0xd4, "");
static_assert(offsetof(TDrawSystem, m_presentParameters) == 0x204, "");
static_assert(offsetof(TDrawSystem, m_screenQuad) == 0x23c, "");
static_assert(offsetof(TDrawSystem, m_resourceUsers) == 0x250, "");
static_assert(offsetof(TDrawSystem, m_paletteTexture) == 0x260, "");
static_assert(offsetof(TDrawSystem, m_vsync) == 0x270, "");
static_assert(offsetof(TDrawSystem, m_downsampleTextures) == 0x274, "");
static_assert(offsetof(TDrawSystem, m_downsampleTexture) == 0x290, "");
static_assert(sizeof(TDrawSystem) == 0x294, "");
#endif
