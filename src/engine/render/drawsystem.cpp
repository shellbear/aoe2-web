// drawsystem.cpp: the draw system (TDrawSystem, drawsystem.h): the Direct3D 9
// device the game draws with, its surfaces (Surface), the effects that compose
// the screen, the palette's texture and the objects that keep resources of the
// device (DeviceResourceUserBase).
//
// Original path: engine/render/drawsystem.cpp, the path the constructor's
// check passes (0x451de2). The file runs from 0x4515e0 to 0x4561b0: in front
// of it lies the draw areas' file (engine/render/drawarea.cpp, which ends with
// Palette::getColour and unique_ptr<Surface>::reset), behind it the small
// file of the requests to hide the mouse pointer (0x4561b0 to 0x456210,
// engine/render/pointerhider.cpp) and the mouse pointer's
// (engine/render/mousepointer.cpp). Its functions lie in the order of their
// decorated names: the template instances first (`??$`: unique_ptr<TDrawArea>'s
// constructor 0x4515e0, kept out of line for the std::array; strings.h's
// Max<unsigned int> 0x4515f0 and Min<int> 0x451610, which HWCopyFrom is the
// first to call), the constructors (the array of the device users', the
// device user's, the surface's and the draw system's), the destructors (the
// array's, the two std::array's kept for unwinding, the counted pointer's,
// then the device user's, the surface's and the draw system's), shared_ptr's
// assignment of the failures (0x452250), the array's operator[] (0x452300),
// the counted pointer's default constructor closure (0x452310), the deleting
// destructors (slot 0 of DeviceResourceUserBase, slot 1 of Palette, slot 2 of
// TDrawSystem), then from 0x4523e0 the methods of Surface, TDrawSystem, the
// array and the hooks' interface by name (upper case first), the lower-case
// ones last (getClientSize to setSize, with the counted pointer's
// getFillAddress and FpsControl's getFrameTime among them).
//
// Written: every function of the file but these, which come from templates,
// headers or the compiler:
//   0x4515e0               unique_ptr<TDrawArea>'s constructor (standard library)
//   0x4515f0, 0x451610     Max<unsigned int> and Min<int> (strings.h; both
//                          exact when listed on explicit instantiations)
//   0x451e70, 0x451ec0     the destructors of std::array<com_ptr<...>, 2> and
//                          std::array<unique_ptr<TDrawArea>, 2>
//   0x451f10, 0x452310     com_ptr's destructor and default constructor
//                          closure (comptr.h)
//   0x452250               shared_ptr<Result::FailureInfo>'s assignment
//   0x453b60               IHookKeyAndCommands's slot 1
//                          (ihookkeyandcommands.h; folded, written in
//                          stat_obj.cpp); its slot 0, 0x453b70, is claimed
//                          below with KEPT_OUT_OF_LINE
//   0x4560b0               com_ptr::getFillAddress (comptr.h)
//   0x4560d0               FpsControl::getFrameTime (fpscontrol.h)
// The deleting destructors of DeviceResourceUserBase (0x452320), Palette
// (0x452350) and TDrawSystem (0x4523b0), the compiler's, are claimed in
// address order.
//
// The names of the methods are ours, chosen to sort where the executable has
// them; the log texts give Surface's ("Surface::HWColorFill",
// "::HWCopyFrom()") and the effects' file names give LoadEffect's argument.
//
// The array of the device users is a TArray (engine/core/tarray.h) of
// pointers that grows by doubling; the linker folded its members with those
// of TArray<unsigned int> (engine/filesystem.cpp), so their addresses are
// listed here on explicit instantiations.
//
// Known differences: TArray's Free and RemoveAt call the empty Destruct in
// the executable (tarray.h); HWColorFill (same 0.88) keeps its fills as loops
// and repeats the Unlock at the end of each branch where the executable fills
// with `rep stos` and has one; TDrawSystem's constructor (0.95) calls
// Result's assignment where the executable expands it.
//
// Direct3D 9 and D3DX are called through the interfaces of <d3d9.h> and
// <d3dx9.h>; the browser implements them over WebGL (platform/web). What this
// file calls, with the slot of each method:
//   IDirect3D9: GetAdapterDisplayMode (8), CheckDeviceFormat (10),
//     CreateDevice (16); Direct3DCreate9.
//   IDirect3DDevice9: TestCooperativeLevel (3), GetDeviceCaps (7),
//     SetCursorProperties (10), ShowCursor (12), GetSwapChain (14), Reset (16),
//     Present (17), CreateTexture (23), CreateVertexBuffer (26),
//     CreateRenderTarget (28), UpdateSurface (30), ColorFill (35),
//     CreateOffscreenPlainSurface (36), SetRenderTarget (37), BeginScene (41),
//     EndScene (42), Clear (43), DrawPrimitive (81),
//     CreateVertexDeclaration (86), SetVertexDeclaration (87),
//     SetStreamSource (100).
//   IDirect3DSwapChain9: GetBackBuffer (5).
//   IDirect3DTexture9: GetLevelDesc (17), GetSurfaceLevel (18), LockRect (19),
//     UnlockRect (20).
//   IDirect3DSurface9: GetDesc (12), LockRect (13), UnlockRect (14),
//     GetDC (15), ReleaseDC (16).
//   IDirect3DVertexBuffer9: Lock (11), Unlock (12).
//   ID3DXEffect: GetDesc (3), GetParameterDesc (4), GetParameter (8),
//     GetParameterByName (9), GetTechniqueByName (13), SetBool (22),
//     SetFloatArray (32), SetTexture (52), SetTechnique (58), Begin (63),
//     BeginPass (64), EndPass (66), End (67), OnLostDevice (69),
//     OnResetDevice (70); D3DXCreateEffectFromFileA.
// No render state is set here: the effects set their own.

#include "engine/render/drawsystem.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <memory>

#include <windows.h>
#include <d3d9.h>
#include <d3dx9.h>

#include "Decomp/Placeholders.h"
#include "engine/core/rect.h"
#include "engine/core/tarray.h"
#include "engine/errorhandler.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/result.h"
#include "engine/strings/stringlist.h"
#include "engine/strings/strings.h"
#include "fpscontrol.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "keptoutofline.h"

// Defined here.

TDrawSystem *g_drawSystem;          // 0xad20b4
IDirect3D9 *g_direct3D;             // 0xad20a8
IDirect3DDevice9 *g_device;         // 0xad20ac
DWORD g_vertexBufferUsage;          // 0xad20b0

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// A corner of the quads the draw system draws: a transformed position and a
// place in the texture (24 bytes).
struct ScreenVertex {
    float x;
    float y;
    float z;
    float rhw;
    float u;
    float v;
};

// Their declaration (0xaace04).
static D3DVERTEXELEMENT9 s_screenVertexElements[] = {
    {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITIONT, 0},
    {0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
    D3DDECL_END()};

// 0x4515f0
// strings.h's Max<unsigned int> and Min<int>, which HWCopyFrom is the first
// to call.
template
unsigned int Max<unsigned int>(const unsigned int &first, const unsigned int &second);

// 0x451610
template
int Min<int>(const int &first, const int &second);

// 0x451630
template
TArray<DeviceResourceUserBase *, GrowByDoubling>::TArray();

// 0x451650
DeviceResourceUserBase::DeviceResourceUserBase()
{
    if (g_game->draw_system != NULL)
        g_game->draw_system->RegisterResourceUser(this);
}

// 0x451670
Surface::Surface(const char *name, IDirect3DDevice9 *device, int width, int height, int bitsPerPixel, bool unused1,
                 bool unused2, int type)
{
    m_device = device;
    m_type = type;
    m_format = D3DFMT_UNKNOWN;
    m_memory = NULL;
    m_name = name != NULL ? name : "(Unnamed D3D9 Surface)";
    m_width = width;
    m_height = height;
    m_bitsPerPixel = bitsPerPixel;
    m_lockCount = 0;
    m_dc = NULL;
    m_lockedBits = NULL;
    m_lockedPitch = 0;
    m_colorKey.SetRgb(0);
    m_memoryOnly = false;
    m_inSystemMemory = false;
    m_primary = type == Primary;
    m_valid = false;
    unk_0x6c = false;
    m_isTexture = false;
    m_renderTarget = false;
    if (type != Primary) {
        D3DFORMAT format;
        DWORD usage;
        D3DPOOL pool;
        bool memoryOnly = false;
        switch (m_type) {
        case SystemMemory:
        case SystemMemory5:
        case SystemMemory6:
            pool = D3DPOOL_SYSTEMMEM;
            usage = 0;
            format = D3DFMT_A8R8G8B8;
            break;
        case Texture:
        case Texture8:
            pool = D3DPOOL_MANAGED;
            usage = 0;
            format = D3DFMT_A8R8G8B8;
            break;
        case Alpha:
            format = D3DFMT_A8;
            usage = 0;
            m_memoryOnly = true;
            memoryOnly = true;
            pool = D3DPOOL_SYSTEMMEM;
            break;
        case AlphaTexture:
            format = D3DFMT_A8;
            usage = 0;
            pool = D3DPOOL_MANAGED;
            break;
        case RenderTargetTexture:
        case RenderTarget:
            usage = D3DUSAGE_RENDERTARGET;
            pool = D3DPOOL_DEFAULT;
            format = D3DFMT_A8R8G8B8;
            break;
        default:
            return;
        }
        m_format = format;
        if (m_type == RenderTarget) {
            m_device->CreateRenderTarget(m_width, m_height, m_format, D3DMULTISAMPLE_NONE, 0, TRUE,
                                         m_surface.getFillAddress(), NULL);
            m_renderTarget = true;
        }
        else if (memoryOnly) {
            m_memory = (unsigned char *)malloc(m_width * (TDrawSystem::GetBitsPerPixel(format) >> 3) * m_height);
            m_inSystemMemory = true;
        }
        else if (pool == D3DPOOL_SYSTEMMEM) {
            m_device->CreateOffscreenPlainSurface(m_width, m_height, m_format, D3DPOOL_SYSTEMMEM,
                                                  m_surface.getFillAddress(), NULL);
            m_inSystemMemory = true;
            if (m_surface == NULL) {
                // No surface of the device: plain memory, and the game tells
                // the player once.
                m_memoryOnly = true;
                m_memory = (unsigned char *)malloc(m_width * (TDrawSystem::GetBitsPerPixel(format) >> 3) * m_height);
                m_inSystemMemory = true;
                g_baseGame->dx9_error = 1;
            }
        }
        else {
            m_device->CreateTexture(m_width, m_height, 1, usage, m_format, pool, m_texture.getFillAddress(), NULL);
            m_texture->GetSurfaceLevel(0, m_surface.getFillAddress());
            if (usage != 0)
                m_renderTarget = true;
            m_isTexture = true;
        }
    }
    m_valid = true;
}

// 0x451940
TDrawSystem::TDrawSystem(Result &result)
    : unk_0x4(0), m_instance(NULL), m_window(NULL), m_palette(new Palette()), m_downsampleWidth(640),
      m_downsampleHeight(480), m_frameParity(0), m_systemMemory(0), m_width(0), m_height(0), m_bitsPerPixel(32),
      m_refreshRate(0), m_screenLeft(0), m_screenRight(0), m_screenTop(0), m_screenBottom(0), m_drawType(0),
      m_screenMode(0), m_dynamicTextures(false), m_paletteTexture(), m_paletteDirty(false),
      m_playerPalettesDirty(false), m_vsync(true), m_deviceLost(false), m_shadowAA(true), m_downsample(false)
{
    unk_0x80.SetRgb(0);
    for (int i = 0; i < 16; i++) {
        unsigned int *colours = new unsigned int[256];
        m_playerPalettes[i] = colours;
        for (int j = 0; j < 256; j++)
            colours[j] = 0;
    }
    g_shapeDrawOptions.m_hatch[0] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[1] = 0xff00ff00;
    g_shapeDrawOptions.m_hatch[2] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[3] = 0xff00ff00;
    g_shapeDrawOptions.m_hatchFill[0] = 0;
    g_shapeDrawOptions.m_hatchFill[1] = 0;
    g_shapeDrawOptions.m_hatchFill[2] = 0;
    g_shapeDrawOptions.m_hatchFill[3] = 0;
    TDrawArea::SetDrawSystem(this);
    IDirect3D9 *direct3D = Direct3DCreate9(D3D_SDK_VERSION);
    m_direct3D = direct3D;
    direct3D->Release();
    if (m_direct3D == NULL) {
        result = Result(0, "", 0, "TDrawSystem::Init() - Failed to create D3D9");
        return;
    }
    g_direct3D = m_direct3D;
    D3DDISPLAYMODE mode;
    if (FAILED(m_direct3D->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode))) {
        result = Result(0, "", 0, "Failed to get adapter display mode");
        return;
    }
    m_refreshRate = mode.RefreshRate;
    if (mode.Format != D3DFMT_X8R8G8B8)
        g_errorHandler->Report(4, "Please Set Your Desktop Display to 32-bit color and Restart!", __FILE__,
                               __LINE__); // :357
    g_drawSystem = this;
}

// 0x451e20
template
TArray<DeviceResourceUserBase *, GrowByDoubling>::~TArray();

// 0x451f10
// com_ptr<T>'s destructor (engine/render/comptr.h): the instance kept out of
// line for the array of two textures (one body for every T).
template
com_ptr<IDirect3DTexture9>::~com_ptr();

// 0x451f50, 0x452320 (deleting)
DeviceResourceUserBase::~DeviceResourceUserBase()
{
    if (g_game->draw_system != NULL)
        g_game->draw_system->UnRegisterResourceUser(this);
}

// 0x451f70
Surface::~Surface()
{
    if (!m_primary && m_memory != NULL) {
        free(m_memory);
        m_memory = NULL;
    }
}

// 0x452000, 0x4523b0 (deleting)
TDrawSystem::~TDrawSystem()
{
    g_drawSystem = NULL;
    TDrawArea::SetDrawSystem(NULL);
}

// 0x452300
template
DeviceResourceUserBase *&TArray<DeviceResourceUserBase *, GrowByDoubling>::operator[](unsigned int index);

// 0x452350 (deleting)
// Palette's deleting destructor, the compiler's (the draw system's
// constructor makes the first palette, so this file emits it).
KEPT_OUT_OF_LINE_CALLED(Palette::~Palette);

// 0x4523e0
bool Surface::AcquireDC(HDC *dc, const char *caller)
{
    if (m_surface == NULL || m_lockCount != 0) {
        *dc = NULL;
        return false;
    }
    if (m_dc != NULL) {
        *dc = m_dc;
        return true;
    }
    if (m_surface->GetDC(&m_dc) != D3D_OK) {
        m_dc = NULL;
        *dc = NULL;
        return false;
    }
    *dc = m_dc;
    return true;
}

// 0x452450
void TDrawSystem::AcquireDeviceObjects()
{
    IDirect3DSwapChain9 *swapChain = NULL;
    m_device->GetSwapChain(0, &swapChain);
    if (swapChain != NULL) {
        swapChain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, m_backBuffer.getFillAddress());
    }
    if (m_terrainEffect != NULL)
        m_terrainEffect->OnResetDevice();
    if (m_copyEffect != NULL)
        m_copyEffect->OnResetDevice();
    if (m_overlayEffect != NULL)
        m_overlayEffect->OnResetDevice();
    for (int i = m_resourceUsers.m_count - 1; i >= 0; i--)
        m_resourceUsers[i]->AcquireResources();
    if (m_downsampleArea == nullptr) {
        m_downsampleArea.reset(new TDrawArea(String("Downsample buffer").cString(), false));
        m_downsampleArea->Init(this, m_downsampleWidth, m_downsampleHeight, Surface::RenderTarget, 0);
    }
    for (int i = 0; i < 2; i++) {
        if (m_downsampleCopies[i] == nullptr) {
            m_downsampleCopies[i].reset(new TDrawArea(String("Downsample buffer copy #%d", i + 1).cString(), false));
            m_downsampleCopies[i]->Init(this, m_downsampleWidth, m_downsampleHeight, Surface::SystemMemory5, 0);
        }
    }
    if (m_downsample) {
        for (int i = 0; i < 2; i++) {
            if (m_downsampleTextures[i] == NULL)
                m_device->CreateTexture(m_downsampleTextureWidth, m_downsampleTextureHeight, 1, D3DUSAGE_DYNAMIC,
                                        m_downsampleTextureFormat, D3DPOOL_DEFAULT,
                                        m_downsampleTextures[i].getFillAddress(), NULL);
        }
    }
    CreateTerrainSurfaces();
}

// 0x452770
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Copy(DeviceResourceUserBase *const *source,
                                            DeviceResourceUserBase **destination, unsigned int count);

// 0x4527a0
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Add(DeviceResourceUserBase *const &value);

// 0x4527d0
template
bool TArray<DeviceResourceUserBase *, GrowByDoubling>::CheckSize(unsigned int extra);

// 0x452800
Result TDrawSystem::CheckTextureFormat(D3DFORMAT format)
{
    if (FAILED(m_direct3D->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0,
                                             D3DRTYPE_TEXTURE, format)))
        return Result(0, "", 0, "Failed to CheckTextureFormat");
    return Result("", 0);
}

// 0x4528e0
void TDrawSystem::ClearBackBuffer()
{
    m_device->ColorFill(m_backBuffer, NULL, 0xff0000);
}

// 0x452900
void TDrawSystem::CompositeUI()
{
    m_overlayEffect->SetTexture(m_overlayEffect->GetParameterByName(NULL, "g_Texture"),
                                m_uiArea->m_surface->m_texture);
    m_overlayEffect->SetBool(m_overlayEffect->GetParameterByName(NULL, "g_AlphaBlendEnable"), TRUE);
    m_overlayEffect->SetBool(m_overlayEffect->GetParameterByName(NULL, "g_AlphaTestEnable"), TRUE);
    UINT passes = 0;
    m_overlayEffect->Begin(&passes, 0);
    m_overlayEffect->BeginPass(0);
    m_device->SetStreamSource(0, m_screenQuad, 0, sizeof(ScreenVertex));
    m_device->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
    m_overlayEffect->EndPass();
    m_overlayEffect->End();
}

// 0x452a00
template
DeviceResourceUserBase **TArray<DeviceResourceUserBase *, GrowByDoubling>::Create(unsigned int count);

// 0x452a20
Result TDrawSystem::CreatePaletteTexture()
{
    if (FAILED(m_device->CreateTexture(256, 16, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                                       m_paletteTexture.getFillAddress(), NULL)))
        return Result(0, "", 0, "Failed to create palette texture");
    m_paletteDirty = true;
    m_playerPalettesDirty = true;
    return Result("", 0);
}

// 0x452b30
Surface *TDrawSystem::CreateSurface(const char *name, int width, int height, int bitsPerPixel, bool systemMemory,
                                    int type)
{
    bool inSystemMemory = (m_systemMemory & 1) != 0 ? true : systemMemory;
    return new Surface(name, m_device, width, height, bitsPerPixel, +inSystemMemory, m_dynamicTextures, type);
}

// 0x452bf0
Result TDrawSystem::CreateSurfaces()
{
    if (!m_primaryArea) {
        RECT client;
        GetClientRect(m_window, &client);
        m_primaryArea.reset(new TDrawArea("Primary Surface", false));
        m_primaryArea->Init(this, client.right, client.bottom, Surface::Primary, 0);
    }
    if (!m_uiArea) {
        m_uiArea = std::make_unique<TDrawArea>("UI Composition Buffer", false);
        m_uiArea->Init(this, m_width, m_height, Surface::Texture, 0);
    }
    RESULT_CHECK(CreatePaletteTexture());
    AcquireDeviceObjects();
    return Result("", 0);
}

// 0x452eb0
void TDrawSystem::CreateTerrainSurfaces()
{
    m_terrainSurface =
        std::make_unique<Surface>("Terrain render surface", g_device, m_width, m_height, 32, false, false,
                                  Surface::RenderTargetTexture);
    m_terrainAttributeSurface =
        std::make_unique<Surface>("Terrain attribute surface", g_device, m_width, m_height, 32, false,
                                  false, Surface::RenderTargetTexture);
}

// 0x453070
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Free(DeviceResourceUserBase **data, unsigned int count,
                                            unsigned int capacity);

// 0x4530a0
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Expand(unsigned int extra);

// 0x4530c0
template
int TArray<DeviceResourceUserBase *, GrowByDoubling>::Find(DeviceResourceUserBase *const &value, unsigned int start);

// 0x453100
int TDrawSystem::GetBitsPerPixel(D3DFORMAT format)
{
    switch (format) {
    case D3DFMT_UNKNOWN:
        return 0;
    case D3DFMT_R8G8B8:
        return 24;
    case D3DFMT_R3G3B2:
    case D3DFMT_A8:
    case D3DFMT_A8P8:
    case D3DFMT_P8:
    case D3DFMT_L8:
    case D3DFMT_A4L4:
        return 8;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A8B8G8R8:
    case D3DFMT_X8B8G8R8:
    case D3DFMT_G16R16:
    case D3DFMT_A2R10G10B10:
    case D3DFMT_X8L8V8U8:
    case D3DFMT_Q8W8V8U8:
    case D3DFMT_V16U16:
    case D3DFMT_A2W10V10U10:
    case D3DFMT_D32:
    case D3DFMT_D24S8:
    case D3DFMT_D24X8:
    case D3DFMT_D24X4S4:
    case D3DFMT_D32F_LOCKABLE:
    case D3DFMT_D24FS8:
    case D3DFMT_INDEX32:
    case D3DFMT_G16R16F:
    case D3DFMT_R32F:
        return 32;
    case D3DFMT_A16B16G16R16:
    case D3DFMT_Q16W16V16U16:
    case D3DFMT_A16B16G16R16F:
    case D3DFMT_G32R32F:
        return 64;
    case D3DFMT_A32B32G32R32F:
        return 128;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4:
    case D3DFMT_A8R3G3B2:
    case D3DFMT_X4R4G4B4:
    case D3DFMT_A8L8:
    case D3DFMT_V8U8:
    case D3DFMT_L6V5U5:
    case D3DFMT_D16_LOCKABLE:
    case D3DFMT_D15S1:
    case D3DFMT_D16:
    case D3DFMT_INDEX16:
    case D3DFMT_L16:
    case D3DFMT_R16F:
    case D3DFMT_CxV8U8:
        return 16;
    case D3DFMT_MULTI2_ARGB8:
        return 0;
    default:
        break;
    }
    return 0;
}

// 0x4531f0
template
unsigned int TArray<DeviceResourceUserBase *, GrowByDoubling>::GetCapacity(unsigned int extra);

// 0x453270
int TDrawSystem::GetDefaultBitsPerPixel(int type)
{
    switch (type) {
    case 0:
        return 0;
    case Surface::SystemMemory:
    case Surface::Primary:
    case Surface::Texture:
    case Surface::SystemMemory5:
    case Surface::SystemMemory6:
    case Surface::Texture8:
    case Surface::RenderTargetTexture:
    case Surface::RenderTarget:
        return 32;
    case Surface::Alpha:
    case Surface::AlphaTexture:
        return 8;
    default:
        return 32;
    }
}

// 0x4532c0
bool Surface::GetInfo(void **bits, int *pitch, int *width, int *height)
{
    if (m_surface == NULL && m_memory == NULL)
        return false;
    if (!m_primary && !m_memoryOnly) {
        m_description = D3DSURFACE_DESC();
        if (m_surface->GetDesc(&m_description) != D3D_OK)
            return false;
    }
    if (bits != NULL)
        *bits = m_lockedBits;
    if (pitch != NULL)
        *pitch = m_lockedPitch;
    if (width != NULL)
        *width = m_width;
    if (height != NULL)
        *height = m_height;
    return true;
}

// 0x453340
bool Surface::HWColorFill(SurfaceColor color, Palette *palette, const RECT *rect)
{
    if (m_primary)
        return true;
    if (((m_surface != NULL && m_device != NULL) || m_memory != NULL) && m_lockCount == 0 && m_dc == NULL) {
        RECT area = {0, 0, m_width, m_height};
        if (rect != NULL)
            area = *rect;
        if (m_renderTarget) {
            D3DCOLOR value;
            if (m_bitsPerPixel == 8)
                value = color.index;
            else
                value = m_bitsPerPixel == 32 ? color.argb : 0;
            return m_device->ColorFill(m_surface, rect != NULL ? &area : NULL, value) == D3D_OK;
        }
        int left = area.left;
        int top = area.top;
        int right = area.right;
        int bottom = area.bottom;
        if (Clip(&left, &top, &right, &bottom, 0, 0, m_width, m_height)) {
            unsigned char *bits = NULL;
            unsigned int pitch = 0;
            if (Lock((void **)&bits, (int *)&pitch, "Surface::HWColorFill")) {
                if (m_bitsPerPixel == 8) {
                    unsigned char *line = bits + pitch * top;
                    for (int y = top; y < bottom; y++) {
                        for (int x = left; x < right; x++)
                            line[x] = color.index;
                        line += pitch;
                    }
                }
                else if (m_bitsPerPixel == 32) {
                    unsigned int value = color.argb;
                    if (color.kind == SurfaceColor::Index)
                        value = palette->m_colours.entries[color.index];
                    unsigned int stride = pitch >> 2;
                    if (right - left == stride) {
                        unsigned int *pixels = (unsigned int *)bits + stride * top + left;
                        for (unsigned int count = (bottom - top) * stride; count != 0; count--)
                            *pixels++ = value;
                    }
                    else {
                        unsigned int *line = (unsigned int *)bits + stride * top;
                        for (int y = top; y < bottom; y++) {
                            unsigned int *pixels = line + left;
                            for (int count = right - left; count != 0; count--)
                                *pixels++ = value;
                            line += stride;
                        }
                    }
                }
                return Unlock("Surface::HWColorFill");
            }
        }
    }
    return false;
}

// 0x4535b0
bool Surface::HWCopyFrom(const RECT *destination, Surface *source, const RECT *sourceRect, unsigned int flags,
                         Palette *palette)
{
    if (m_surface == NULL || m_lockCount != 0 || m_dc != NULL || source == NULL || source->m_surface == NULL
        || source->m_lockCount != 0 || source->m_dc != NULL || destination->left >= m_width
        || destination->right < 0 || destination->top >= m_height || destination->bottom < 0
        || sourceRect->left >= source->m_width || sourceRect->right < 0 || sourceRect->top >= source->m_height
        || sourceRect->bottom < 0 || destination->left < 0 || destination->right > m_width || destination->top < 0
        || destination->bottom > m_height || sourceRect->left < 0 || sourceRect->right > source->m_width
        || sourceRect->top < 0 || sourceRect->bottom > source->m_height)
        return false;
    int sourceHeight = sourceRect->bottom - sourceRect->top;
    int destinationHeight = destination->bottom - destination->top;
    int destinationWidth = destination->right - destination->left;
    int sourceWidth = sourceRect->right - sourceRect->left;
    int width = Min(sourceWidth, destinationWidth);
    int height = Min(sourceHeight, destinationHeight);
    // A plain copy from system memory into the device's memory: the device
    // does it.
    if (!(flags & 1) && m_bitsPerPixel == 32 && source->m_bitsPerPixel == 32
        && m_description.Pool == D3DPOOL_DEFAULT && source->m_description.Pool == D3DPOOL_SYSTEMMEM
        && m_device->UpdateSurface(source->m_surface, sourceRect, m_surface, (const POINT *)destination) == D3D_OK)
        return true;
    unsigned char *sourceBits = NULL;
    int sourcePitch = 0;
    if (!source->Lock((void **)&sourceBits, &sourcePitch, "::HWCopyFrom()") || sourceBits == NULL
        || sourcePitch == 0)
        return false;
    unsigned char *bits = NULL;
    int pitch = 0;
    if (!Lock((void **)&bits, &pitch, "::HWCopyFrom()") || bits == NULL || pitch == 0) {
        source->Unlock("::HWCopyFrom()");
        return false;
    }
    if (!(flags & 1)) {
        if (m_bitsPerPixel == source->m_bitsPerPixel) {
            if (m_bitsPerPixel == 8) {
                unsigned char *from = sourceBits + sourceRect->top * sourcePitch + sourceRect->left;
                unsigned char *to = bits + destination->top * pitch + destination->left;
                for (int y = 0; y < height; y++) {
                    copyBytes((char *)to, (const char *)from, width);
                    to += pitch;
                    from += sourcePitch;
                }
            }
            else if (m_bitsPerPixel == 32) {
                unsigned int *from = (unsigned int *)(sourceBits + sourceRect->top * sourcePitch) + sourceRect->left;
                unsigned int *to = (unsigned int *)(bits + destination->top * pitch) + destination->left;
                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++)
                        to[x] = from[x];
                    to = (unsigned int *)((unsigned char *)to + pitch);
                    from = (unsigned int *)((unsigned char *)from + sourcePitch);
                }
            }
        }
        else if (m_bitsPerPixel == 32 && source->m_bitsPerPixel == 8) {
            int stride = pitch / 4;
            unsigned char *from = sourceBits + sourceRect->top * sourcePitch + sourceRect->left;
            unsigned int *to = (unsigned int *)bits + destination->top * stride + destination->left;
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++)
                    to[x] = palette->m_colours.entries[from[x]];
                from += sourcePitch;
                to += stride;
            }
        }
    }
    else if (m_bitsPerPixel == 8) {
        if (source->m_bitsPerPixel == 8) {
            unsigned char *from = sourceBits + sourceRect->top * sourcePitch + sourceRect->left;
            unsigned char *to = bits + destination->top * pitch + destination->left;
            unsigned char key = m_colorKey.index;
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    if (from[x] != key)
                        to[x] = from[x];
                }
                to += pitch;
                from += sourcePitch;
            }
        }
    }
    else if (m_bitsPerPixel == 32) {
        if (source->m_bitsPerPixel == 32) {
            int sourceStride = sourcePitch / 4;
            int stride = pitch / 4;
            unsigned int *from = (unsigned int *)sourceBits + sourceRect->top * sourceStride + sourceRect->left;
            unsigned int *to = (unsigned int *)bits + destination->top * stride + destination->left;
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    unsigned int pixel = from[x];
                    if ((pixel & 0xff000000) != 0xff000000)
                        to[x] = pixel;
                }
                to += stride;
                from += sourceStride;
            }
        }
        else if (source->m_bitsPerPixel == 8) {
            int stride = pitch / 4;
            unsigned char *from = sourceBits + sourceRect->top * sourcePitch + sourceRect->left;
            unsigned int *to = (unsigned int *)bits + destination->top * stride + destination->left;
            unsigned char key = m_colorKey.index;
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    if (from[x] != key)
                        to[x] = palette->m_colours.entries[from[x]];
                }
                from += sourcePitch;
                to += stride;
            }
        }
    }
    source->Unlock("::HWCopyFrom()");
    Unlock("::HWCopyFrom()");
    return true;
}

// 0x453b70
// IHookKeyAndCommands::HookKey (slot 0, inline in ihookkeyandcommands.h): the
// copy kept for the draw system's virtual table.
KEPT_OUT_OF_LINE(IHookKeyAndCommands::HookKey);

// 0x453b80
void TDrawSystem::HookResize(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (m_screenMode == 1 && m_primaryArea) {
        RECT client;
        GetClientRect(m_window, &client);
        if (client.right != m_presentParameters.BackBufferWidth
            || client.bottom != m_presentParameters.BackBufferHeight) {
            m_presentParameters.BackBufferWidth = client.right;
            m_presentParameters.BackBufferHeight = client.bottom;
            ResetDevice();
            if (m_device->TestCooperativeLevel() != D3DERR_DEVICELOST) {
                m_primaryArea->SetSize(client.right, client.bottom);
                SetupScreenQuad();
            }
        }
    }
}

// 0x453c10
// 0.939 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
Result TDrawSystem::Init(HINSTANCE instance, HWND window, int palette, int drawType, int screenMode, int width,
                         int height, int systemMemory)
{
    m_instance = instance;
    m_window = window;
    m_drawType = drawType;
    m_screenMode = screenMode;
    m_width = width;
    m_height = height;
    m_systemMemory = systemMemory;
    if (m_direct3D == NULL)
        return Result(0, "", 0, "D3D9 Object Not Created!");
    m_presentParameters.BackBufferWidth = m_width;
    m_presentParameters.BackBufferHeight = m_height;
    m_presentParameters.hDeviceWindow = window;
    m_presentParameters.BackBufferFormat = D3DFMT_A8R8G8B8;
    m_presentParameters.BackBufferCount = 1;
    m_presentParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
    m_presentParameters.MultiSampleQuality = 0;
    m_presentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    m_presentParameters.Windowed = TRUE;
    m_presentParameters.EnableAutoDepthStencil = FALSE;
    m_presentParameters.AutoDepthStencilFormat = D3DFMT_D24X8;
    m_presentParameters.Flags = 0;
    m_presentParameters.FullScreen_RefreshRateInHz = 0;
    m_presentParameters.PresentationInterval = m_vsync ? D3DPRESENT_INTERVAL_DEFAULT : D3DPRESENT_INTERVAL_IMMEDIATE;
    // Vertices processed by the hardware, then mixed, then by software.
    if (FAILED(m_direct3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING,
                                        &m_presentParameters, m_device.getFillAddress()))
        || m_device == NULL) {
        if (FAILED(m_direct3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL,
                                            D3DCREATE_MIXED_VERTEXPROCESSING, &m_presentParameters,
                                            m_device.getFillAddress()))
            || m_device == NULL) {
            g_vertexBufferUsage = D3DUSAGE_SOFTWAREPROCESSING;
            if (FAILED(m_direct3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL,
                                                D3DCREATE_SOFTWARE_VERTEXPROCESSING, &m_presentParameters,
                                                m_device.getFillAddress()))
                || m_device == NULL)
                return Result(0, "", 0, " - Unable to create device. Aborting.");
        }
    }
    g_device = m_device;
    if (FAILED(m_device->GetDeviceCaps(&m_caps)))
        return Result(0, "", 0, "Failed to get DX device caps");
    if (!(m_caps.DevCaps & D3DDEVCAPS_DRAWPRIMTLVERTEX))
        return Result(0, "", 0, "No D3DDEVCAPS_DRAWPRIMTLVERTEX support");
    if (m_caps.MaxVertexIndex <= 0xffff)
        return Result(0, "", 0, "Max VertexIndex no greater than 0x10000");
    m_dynamicTextures = (m_caps.Caps2 & D3DCAPS2_DYNAMICTEXTURES) != 0;
    RESULT_CHECK(CreateSurfaces());
    RESULT_CHECK(LoadEffects());
    SetShadowAA(m_shadowAA);
    m_device->CreateVertexDeclaration(s_screenVertexElements, m_vertexDeclaration.getFillAddress());
    SetupScreenQuad();
    RESULT_CHECK(InitTextureFormats());
    m_deviceLost = false;
    return Result("", 0);
}

// 0x453ff0
Result TDrawSystem::InitTextureFormats()
{
    RESULT_CHECK(CheckTextureFormat(D3DFMT_A8));
    return Result("", 0);
}

// 0x454140
bool Surface::IsVideoMemory()
{
    return !m_inSystemMemory;
}

// 0x454150
Result TDrawSystem::LoadEffect(const char *name, com_ptr<ID3DXEffect> *effect)
{
    String file("%s.fxo", name);
    String path = g_modManager->getFilePath(StoragePoint::SHADERS, file, 0);
    if (FAILED(D3DXCreateEffectFromFileA(m_device, path.cString(), NULL, NULL, 0, NULL, effect->getFillAddress(),
                                         NULL)))
        return Result(0, "", 0, "Failed to create effect: %s", name);
    D3DXEFFECT_DESC description;
    (*effect)->GetDesc(&description);
    for (UINT i = 0; i < description.Parameters; i++) {
        D3DXHANDLE parameter = (*effect)->GetParameter(NULL, i);
        if (parameter != NULL) {
            D3DXPARAMETER_DESC parameterDescription;
            (*effect)->GetParameterDesc(parameter, &parameterDescription);
        }
    }
    return Result("", 0);
}

// 0x454320
Result TDrawSystem::LoadEffects()
{
    RESULT_CHECK(LoadEffect("CopyDirect", &m_copyEffect));
    RESULT_CHECK(LoadEffect("CombineTerrainSprite", &m_terrainEffect));
    RESULT_CHECK(LoadEffect("UIOverlay", &m_overlayEffect));
    return Result("", 0);
}

// 0x454550
bool TDrawSystem::LoadPalette(const char *file, int index)
{
    if (file == NULL || *file == 0 || (unsigned int)(index - 1) > 14)
        return false;
    String path(file);
    SetExtension(path, ".pal");
    StringList lines;
    if (!lines.Load(path.cString(), StoragePoint::DAT))
        return false;
    if (lines.m_Strings.size() < 0x103)
        return false;
    StringList words;
    for (int i = 0; i < 256; i++) {
        if (!words.ExtractWords(*lines.get(i + 3), false, false) || words.m_Strings.size() != 3)
            return false;
        unsigned int red = words.get(0)->ToInt(-1);
        unsigned int green = words.get(1)->ToInt(-1);
        unsigned int blue = words.get(2)->ToInt(-1);
        if (red > 255 || green > 255 || blue > 255)
            return false;
        m_playerPalettes[index][i] = 0xff000000 | red << 16 | green << 8 | blue;
    }
    m_playerPalettesDirty = true;
    return true;
}

// 0x4547a0
bool Surface::Lock(void **bits, int *pitch, const char *caller)
{
    *bits = NULL;
    *pitch = 0;
    if (m_lockCount != 0) {
        m_lockCount++;
        *bits = m_lockedBits;
        *pitch = m_lockedPitch;
        return true;
    }
    if (m_dc != NULL)
        return false;
    D3DLOCKED_RECT locked;
    if (m_memoryOnly) {
        m_lockedBits = m_memory;
        locked.Pitch = m_width;
    }
    else {
        m_lockedBits = NULL;
        m_lockedPitch = 0;
        if (m_surface->LockRect(&locked, NULL, 0) != D3D_OK)
            return false;
        m_lockedBits = locked.pBits;
    }
    m_lockedPitch = locked.Pitch;
    m_lockCount++;
    *bits = m_lockedBits;
    *pitch = m_lockedPitch;
    return true;
}

// 0x454880
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Move(DeviceResourceUserBase *const *source,
                                            DeviceResourceUserBase **destination, unsigned int count);

// 0x4548b0
bool TDrawSystem::Paint(bool terrain, int unused)
{
    m_frameParity = 1 - m_frameParity;
    HRESULT state = m_device->TestCooperativeLevel();
    if (state == D3DERR_DRIVERINTERNALERROR || state == D3DERR_DEVICELOST)
        return false;
    if (state == D3DERR_DEVICENOTRESET) {
        m_deviceLost = true;
        ResetDevice();
    }
    else if (m_deviceLost) {
        ResetDevice();
    }
    if (m_paletteDirty || m_playerPalettesDirty)
        UpdatePaletteTexture();
    m_device->BeginScene();
    m_device->SetRenderTarget(0, m_backBuffer);
    m_device->Clear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_device->SetStreamSource(0, m_screenQuad, 0, sizeof(ScreenVertex));
    if (terrain) {
        m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_TerrainTexture"),
                                    m_terrainSurface->m_texture);
        m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_TerrainAttributeTexture"),
                                    m_terrainAttributeSurface->m_texture);
        m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_SpriteTexture"), m_spriteTexture);
        m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_AttributeTexture"),
                                    m_attributeTexture);
        m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_PaletteTexture"),
                                    m_paletteTexture);
        UINT passes = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        m_device->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
        m_terrainEffect->EndPass();
        m_terrainEffect->End();
    }
    CompositeUI();
    m_device->EndScene();
    if (m_downsample && m_downsampleTexture != -1) {
        // The downsampled picture in the top right corner, its 4:3 middle.
        // The executable divides 120 by 160 at run time (/fp:strict): 0.75 exactly.
        float aspect = 120.0f / 160.0f;
        RECT rect = {m_width - 160, 33, m_width - 1, 152};
        int height = m_downsampleTextureHeight;
        int width = m_downsampleTextureWidth;
        int bottomLimit = height - 1;
        int rightLimit = width - 1;
        float fitWidth = (float)height / aspect;
        int left, top, right, bottom;
        if ((float)width > fitWidth) {     // the executable's sense (lever be)
            left = (int)((float)(width / 2) - fitWidth / 2.0f);
            top = 0;
            bottom = bottomLimit;
            right = (int)(fitWidth / 2.0f + (float)(width / 2) - 1.0f);
        }
        else {
            left = 0;
            top = (int)((float)(height / 2) - ((float)width * aspect) / 2.0f);
            bottom = (int)(((float)width * aspect) / 2.0f + (float)(height / 2) - 1.0f);
            right = rightLimit;
        }
        StretchTexture(m_downsampleTextures[m_downsampleTexture], m_backBuffer, &rect,
                       (float)left / (float)rightLimit, (float)top / (float)bottomLimit,
                       (float)right / (float)rightLimit, (float)bottom / (float)bottomLimit);
    }
    // Holds the frame to the frame rate: the game's update runs in the time
    // left when it is due, then the rest is slept and waited out.
    double elapsed = g_fpsControl->getSecondsSinceDraw();
    LARGE_INTEGER drawEnd = g_fpsControl->m_now;
    if (g_fpsControl->m_gameScreenShown && elapsed < g_fpsControl->m_frameTime) {
        double left = g_fpsControl->m_frameTime - elapsed;
        int milliseconds = (int)(left * 1000.0);
        if (milliseconds > 1) {
            double tick = g_fpsControl->getSecondsSinceTick();
            if (g_game->comm_handler->m_commandLog.m_replaying
                || (tick >= g_fpsControl->m_tickTime && left >= g_fpsControl->m_averageUpdateWork + g_fpsControl->m_averageTickWork)) {
                g_game->update();
                elapsed = g_fpsControl->getSecondsSinceDraw();
                left = (g_fpsControl->getFrameTime() - elapsed) * 1000.0;
                milliseconds = (int)left;
            }
            if (milliseconds > 1 && !m_vsync)
                Sleep(milliseconds - 1);
        }
        if (!m_vsync) {
            while (g_fpsControl->getFrameTime() > g_fpsControl->getSecondsSinceDraw()) {
            }
        }
    }
    if (!m_vsync)
        g_fpsControl->showFrame(drawEnd);
    if (m_device->Present(NULL, NULL, NULL, NULL) == D3DERR_DEVICELOST) {
        m_deviceLost = true;
        return false;
    }
    if (m_vsync)
        g_fpsControl->showFrame(drawEnd);
    return true;
}

// 0x454e20
void TDrawSystem::RegisterResourceUser(DeviceResourceUserBase *user)
{
    m_resourceUsers.Add(user);
}

// 0x454e40
bool Surface::ReleaseDC(HDC *dc, const char *caller)
{
    HDC value = *dc;
    if (value != NULL && value != m_dc)
        return false;
    *dc = NULL;
    if (m_surface == NULL || m_lockCount != 0)
        return false;
    if (m_dc != NULL) {
        HRESULT released = m_surface->ReleaseDC(m_dc);
        m_dc = NULL;
        if (released != D3D_OK)
            return false;
    }
    return true;
}

// 0x454e90
void TDrawSystem::ReleaseDeviceObjects()
{
    m_terrainSurface.reset();
    m_terrainAttributeSurface.reset();
    for (int i = 0; i < (int)m_resourceUsers.m_count; i++)
        m_resourceUsers[i]->ReleaseResources();
    if (m_copyEffect != NULL)
        m_copyEffect->OnLostDevice();
    if (m_terrainEffect != NULL)
        m_terrainEffect->OnLostDevice();
    if (m_overlayEffect != NULL)
        m_overlayEffect->OnLostDevice();
    m_backBuffer = NULL;
    m_downsampleArea.reset();
    m_downsampleCopies[0].reset();
    m_downsampleCopies[1].reset();
    m_downsampleTextures.fill(NULL);
}

// 0x455030
template
bool TArray<DeviceResourceUserBase *, GrowByDoubling>::Remove(DeviceResourceUserBase *const &value);

// 0x455060
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::RemoveAt(unsigned int index);

// 0x4550b0
void TDrawSystem::ResetDevice()
{
    ReleaseDeviceObjects();
    if (m_device->Reset(&m_presentParameters) != D3DERR_DEVICELOST) {
        AcquireDeviceObjects();
        UpdateRefreshRate();
        m_deviceLost = false;
    }
}

// 0x4550f0
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::Resize(unsigned int capacity);

// 0x4551c0
void TDrawSystem::SetCursor(TDrawArea *area, const POINT *hotSpot)
{
    if (m_device != NULL && area != NULL)
        m_device->SetCursorProperties(hotSpot->x, hotSpot->y, area->m_surface->m_surface);
}

// 0x4551f0
void TDrawSystem::SetDrawBuffers(Surface *sprites, Surface *attributes)
{
    m_spriteTexture = NULL;
    m_attributeTexture = NULL;
    if (sprites != NULL)
        m_spriteTexture = sprites->m_texture;
    if (attributes != NULL)
        m_attributeTexture = attributes->m_texture;
    D3DSURFACE_DESC description;
    m_attributeTexture->GetLevelDesc(0, &description);
    float size[2] = {(float)description.Width, (float)description.Height};
    m_terrainEffect->SetFloatArray(m_terrainEffect->GetParameterByName(NULL, "g_SpriteBufferSize"), size, 2);
}

// 0x455320
void TDrawSystem::SetPalette(ref_ptr<Palette> palette)
{
    m_palette = std::move(palette);
}

// 0x4553d0
void TDrawSystem::SetShadowAA(bool on)
{
    m_shadowAA = on;
    m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName(on ? "Default" : "NoShadowAA"));
}

// 0x455410
bool Surface::SetSrcColorKey(const SurfaceColor &color)
{
    m_colorKey = color;
    return true;
}

// 0x455430
void TDrawSystem::SetVSync(bool on)
{
    if (on != m_vsync) {
        m_vsync = on;
        m_presentParameters.PresentationInterval = on ? D3DPRESENT_INTERVAL_DEFAULT : D3DPRESENT_INTERVAL_IMMEDIATE;
        m_deviceLost = true;
    }
    if (m_vsync)
        g_fpsControl->setFrameTime(1.0 / (m_refreshRate + 10));
    else
        g_fpsControl->setFrameRateFromOptions();
}

// 0x4554b0
void TDrawSystem::SetupScreenQuad()
{
    // The game's screens are 4:3.
    float screenAspect = 4.0f / 3.0f;
    int windowWidth = m_primaryArea->m_width;
    int windowHeight = m_primaryArea->m_height;
    m_screenLeft = 0;
    m_screenRight = windowWidth;
    m_screenTop = 0;
    m_screenBottom = windowHeight;
    float windowAspect = (float)windowWidth / (float)windowHeight;
    float aspect = (float)m_width / (float)m_height;
    if (windowAspect > aspect) {
        int width = (int)floor((float)windowHeight * aspect + 0.5f);
        m_screenLeft = windowWidth / 2 - width / 2;
        m_screenRight = windowWidth / 2 + width / 2;
    }
    else if (windowAspect < aspect) {
        int middle = windowWidth / 2;
        if (screenAspect > windowAspect) {     // the executable's sense (lever be)
            int width = (int)floor(aspect / screenAspect * (float)windowWidth + 0.5f);
            m_screenLeft = middle - width / 2;
            m_screenRight = width / 2 + middle;
            int height = (int)floor((float)width / aspect + 0.5f);
            m_screenTop = windowHeight / 2 - height / 2;
            m_screenBottom = windowHeight / 2 + height / 2;
        }
        else {
            int width = (int)floor((float)windowHeight * aspect + 0.5f);
            m_screenLeft = middle - width / 2;
            m_screenRight = width / 2 + middle;
        }
    }
    if (m_screenQuad == NULL)
        m_device->CreateVertexBuffer(6 * sizeof(ScreenVertex), g_vertexBufferUsage, 0, D3DPOOL_MANAGED,
                                     m_screenQuad.getFillAddress(), NULL);
    void *data = NULL;
    m_screenQuad->Lock(0, 0, &data, 0);
    ScreenVertex *vertices = (ScreenVertex *)data;
    vertices[0].x = (float)m_screenLeft - 0.5f;
    vertices[0].y = (float)m_screenTop - 0.5f;
    vertices[0].z = 0.0f;
    vertices[0].rhw = 1.0f;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].x = (float)m_screenRight - 0.5f;
    vertices[1].y = (float)m_screenTop - 0.5f;
    vertices[1].z = 0.0f;
    vertices[1].rhw = 1.0f;
    vertices[1].u = 1.0f;
    vertices[1].v = 0.0f;
    vertices[2].x = (float)m_screenLeft - 0.5f;
    vertices[2].y = (float)m_screenBottom - 0.5f;
    vertices[2].z = 0.0f;
    vertices[2].rhw = 1.0f;
    vertices[2].u = 0.0f;
    vertices[2].v = 1.0f;
    vertices[3].x = (float)m_screenRight - 0.5f;
    vertices[3].y = (float)m_screenTop - 0.5f;
    vertices[3].z = 0.0f;
    vertices[3].rhw = 1.0f;
    vertices[3].u = 1.0f;
    vertices[3].v = 0.0f;
    vertices[4].x = (float)m_screenRight - 0.5f;
    vertices[4].y = (float)m_screenBottom - 0.5f;
    vertices[4].z = 0.0f;
    vertices[4].rhw = 1.0f;
    vertices[4].u = 1.0f;
    vertices[4].v = 1.0f;
    vertices[5].x = (float)m_screenLeft - 0.5f;
    vertices[5].y = (float)m_screenBottom - 0.5f;
    vertices[5].z = 0.0f;
    vertices[5].rhw = 1.0f;
    vertices[5].u = 0.0f;
    vertices[5].v = 1.0f;
    m_screenQuad->Unlock();
}

// 0x455860
template
void TArray<DeviceResourceUserBase *, GrowByDoubling>::ShiftDown(unsigned int start, unsigned int count);

// 0x455920
bool TDrawSystem::ShowCursor(bool show)
{
    return m_device->ShowCursor(show) != FALSE;
}

// 0x455940
bool TDrawSystem::StretchTexture(IDirect3DTexture9 *texture, IDirect3DSurface9 *target, const RECT *rect, float left,
                                 float top, float right, float bottom)
{
    if (target == NULL)
        return false;
    m_device->BeginScene();
    m_device->SetRenderTarget(0, target);
    IDirect3DVertexBuffer9 *quad = NULL;
    m_device->CreateVertexBuffer(6 * sizeof(ScreenVertex), g_vertexBufferUsage, 0, D3DPOOL_MANAGED, &quad, NULL);
    void *data = NULL;
    quad->Lock(0, 0, &data, 0);
    ScreenVertex *vertices = (ScreenVertex *)data;
    vertices[0].x = (float)rect->left - 0.5f;
    vertices[0].y = (float)rect->top - 0.5f;
    vertices[0].z = 0.0f;
    vertices[0].rhw = 1.0f;
    vertices[0].u = left;
    vertices[0].v = top;
    vertices[1].x = (float)rect->right - 0.5f;
    vertices[1].y = (float)rect->top - 0.5f;
    vertices[1].z = 0.0f;
    vertices[1].rhw = 1.0f;
    vertices[1].u = right;
    vertices[1].v = top;
    vertices[2].x = (float)rect->left - 0.5f;
    vertices[2].y = (float)rect->bottom - 0.5f;
    vertices[2].z = 0.0f;
    vertices[2].rhw = 1.0f;
    vertices[2].u = left;
    vertices[2].v = bottom;
    vertices[3].x = (float)rect->right - 0.5f;
    vertices[3].y = (float)rect->top - 0.5f;
    vertices[3].z = 0.0f;
    vertices[3].rhw = 1.0f;
    vertices[3].u = right;
    vertices[3].v = top;
    vertices[4].x = (float)rect->right - 0.5f;
    vertices[4].y = (float)rect->bottom - 0.5f;
    vertices[4].z = 0.0f;
    vertices[4].rhw = 1.0f;
    vertices[4].u = right;
    vertices[4].v = bottom;
    vertices[5].x = (float)rect->left - 0.5f;
    vertices[5].y = (float)rect->bottom - 0.5f;
    vertices[5].z = 0.0f;
    vertices[5].rhw = 1.0f;
    vertices[5].u = left;
    vertices[5].v = bottom;
    quad->Unlock();
    m_device->SetStreamSource(0, quad, 0, sizeof(ScreenVertex));
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_copyEffect->SetTexture(m_copyEffect->GetParameterByName(NULL, "g_Texture"), texture);
    m_copyEffect->SetBool(m_copyEffect->GetParameterByName(NULL, "g_AlphaEnable"), TRUE);
    UINT passes = 0;
    m_copyEffect->Begin(&passes, 0);
    m_copyEffect->BeginPass(0);
    m_device->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
    m_copyEffect->EndPass();
    m_copyEffect->End();
    m_device->EndScene();
    return true;
}

// 0x455c60
void TDrawSystem::ToWindowPoint(POINT *point)
{
    point->x = (int)floor((float)point->x / (float)m_width * (float)(m_screenRight - m_screenLeft)
                          + (float)m_screenLeft + 0.5f);
    point->y = (int)floor((float)point->y / (float)m_height * (float)(m_screenBottom - m_screenTop)
                          + (float)m_screenTop + 0.5f);
}

// 0x455d20
void TDrawSystem::ToScreenPoint(POINT *point)
{
    point->x = (int)floor((float)(point->x - m_screenLeft) / (float)(m_screenRight - m_screenLeft) * (float)m_width
                          + 0.5f);
    point->y = (int)floor((float)(point->y - m_screenTop) / (float)(m_screenBottom - m_screenTop) * (float)m_height
                          + 0.5f);
}

// 0x455dd0
void TDrawSystem::UnRegisterResourceUser(DeviceResourceUserBase *user)
{
    m_resourceUsers.Remove(user);
}

// 0x455e10
bool Surface::Unlock(const char *caller)
{
    if (m_surface == NULL && m_memory == NULL)
        return false;
    if (m_lockCount > 1) {
        m_lockCount--;
        return true;
    }
    if (m_lockCount == 0)
        return true;
    if (m_memoryOnly) {
        m_lockedBits = NULL;
        m_lockCount--;
        m_lockedPitch = 0;
        return true;
    }
    HRESULT unlocked = m_surface->UnlockRect();
    m_lockCount--;
    m_lockedBits = NULL;
    m_lockedPitch = 0;
    if (unlocked != D3D_OK)
        return false;
    return true;
}

// 0x455e80
void TDrawSystem::UpdatePaletteTexture()
{
    D3DLOCKED_RECT locked;
    m_paletteTexture->LockRect(0, &locked, NULL, 0);
    if (m_paletteDirty) {
        unsigned int *line = (unsigned int *)locked.pBits;
        for (int i = 0; i < 256; i++)
            line[i] = m_palette.pointer->m_colours.entries[i];
    }
    if (m_playerPalettesDirty) {
        for (int player = 1; player < 16; player++) {
            unsigned int *line = (unsigned int *)((unsigned char *)locked.pBits + locked.Pitch * player);
            for (int i = 0; i < 256; i++)
                line[i] = m_playerPalettes[player][i];
        }
    }
    m_paletteTexture->UnlockRect(0);
    m_paletteDirty = false;
    m_playerPalettesDirty = false;
}

// 0x455fb0
void TDrawSystem::UpdateRefreshRate()
{
    HMONITOR monitor = MonitorFromWindow(g_baseGame->prog_window, MONITOR_DEFAULTTONEAREST);
    MONITORINFOEXW information;
    information.cbSize = sizeof(information);
    if (GetMonitorInfoW(monitor, &information)) {
        DEVMODEW mode;
        if (EnumDisplaySettingsW(information.szDevice, ENUM_CURRENT_SETTINGS, &mode)
            && mode.dmDisplayFrequency != m_refreshRate) {
            m_refreshRate = mode.dmDisplayFrequency;
            if (m_vsync)
                g_fpsControl->setFrameTime(1.0 / (m_refreshRate + 10));
        }
    }
}

// 0x456060
ui::Position TDrawSystem::getClientSize()
{
    RECT client;
    GetClientRect(m_window, &client);
    return ui::Position(client.right - client.left, client.bottom - client.top);
}

// 0x4560b0
// com_ptr<T>::getFillAddress, the instance kept out of line for Surface's
// constructor.
template
IDirect3DSurface9 **com_ptr<IDirect3DSurface9>::getFillAddress();

// 0x4560d0
// FpsControl::getFrameTime (inline in fpscontrol.h), kept out of line here.
KEPT_OUT_OF_LINE(FpsControl::getFrameTime);

// 0x456110
ui::Position TDrawSystem::getSize()
{
    return ui::Position(m_width, m_height);
}

// 0x456130
void TDrawSystem::setSize(const POINT &size)
{
    if (m_width != size.x || m_height != size.y) {
        m_width = size.x;
        m_height = size.y;
        m_uiArea->SetSize(m_width, m_height);
        m_terrainSurface.reset();
        m_terrainAttributeSurface.reset();
        CreateTerrainSurfaces();
        SetupScreenQuad();
    }
}
