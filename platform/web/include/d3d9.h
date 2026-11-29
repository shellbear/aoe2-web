// The part of Direct3D 9 (d3d9.h, d3d9types.h, d3d9caps.h) the reconstructed
// game uses, for the browser build: the interfaces it calls, declared with
// the methods it calls (the browser implements them over WebGL), and the
// types and constants it passes. It grows with the reconstruction.
//
// Every interface lists its methods in the order of its virtual table, as the
// SDK's does, so that slot N is the same method in both builds: the methods
// the game calls are pure (the browser's implementation must define them),
// and the slots in front of them that it does not call yet are placeholders
// named after the SDK's method (`unused_<Name>`), which do nothing.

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

#ifndef FAILED
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif
#ifndef SUCCEEDED
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#endif

typedef DWORD D3DCOLOR;

// Of windows.h, which the browser's does not declare yet.
typedef int INT;
#ifndef RECT_DEFINED
#define RECT_DEFINED
typedef struct tagRECT {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT;
#endif

#define D3D_SDK_VERSION 32
#define D3DADAPTER_DEFAULT 0

#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3)                                                                  \
    ((DWORD)(BYTE)(ch0) | ((DWORD)(BYTE)(ch1) << 8) | ((DWORD)(BYTE)(ch2) << 16) | ((DWORD)(BYTE)(ch3) << 24))
#endif

// Every format of the SDK: the draw system tells the bits per pixel of each.
typedef enum _D3DFORMAT {
    D3DFMT_UNKNOWN = 0,
    D3DFMT_R8G8B8 = 20,
    D3DFMT_A8R8G8B8 = 21,
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A1R5G5B5 = 25,
    D3DFMT_A4R4G4B4 = 26,
    D3DFMT_R3G3B2 = 27,
    D3DFMT_A8 = 28,
    D3DFMT_A8R3G3B2 = 29,
    D3DFMT_X4R4G4B4 = 30,
    D3DFMT_A2B10G10R10 = 31,
    D3DFMT_A8B8G8R8 = 32,
    D3DFMT_X8B8G8R8 = 33,
    D3DFMT_G16R16 = 34,
    D3DFMT_A2R10G10B10 = 35,
    D3DFMT_A16B16G16R16 = 36,
    D3DFMT_A8P8 = 40,
    D3DFMT_P8 = 41,
    D3DFMT_L8 = 50,
    D3DFMT_A8L8 = 51,
    D3DFMT_A4L4 = 52,
    D3DFMT_V8U8 = 60,
    D3DFMT_L6V5U5 = 61,
    D3DFMT_X8L8V8U8 = 62,
    D3DFMT_Q8W8V8U8 = 63,
    D3DFMT_V16U16 = 64,
    D3DFMT_A2W10V10U10 = 67,
    D3DFMT_UYVY = MAKEFOURCC('U', 'Y', 'V', 'Y'),
    D3DFMT_R8G8_B8G8 = MAKEFOURCC('R', 'G', 'B', 'G'),
    D3DFMT_YUY2 = MAKEFOURCC('Y', 'U', 'Y', '2'),
    D3DFMT_G8R8_G8B8 = MAKEFOURCC('G', 'R', 'G', 'B'),
    D3DFMT_DXT1 = MAKEFOURCC('D', 'X', 'T', '1'),
    D3DFMT_DXT2 = MAKEFOURCC('D', 'X', 'T', '2'),
    D3DFMT_DXT3 = MAKEFOURCC('D', 'X', 'T', '3'),
    D3DFMT_DXT4 = MAKEFOURCC('D', 'X', 'T', '4'),
    D3DFMT_DXT5 = MAKEFOURCC('D', 'X', 'T', '5'),
    D3DFMT_D16_LOCKABLE = 70,
    D3DFMT_D32 = 71,
    D3DFMT_D15S1 = 73,
    D3DFMT_D24S8 = 75,
    D3DFMT_D24X8 = 77,
    D3DFMT_D24X4S4 = 79,
    D3DFMT_D16 = 80,
    D3DFMT_D32F_LOCKABLE = 82,
    D3DFMT_D24FS8 = 83,
    D3DFMT_D32_LOCKABLE = 84,
    D3DFMT_S8_LOCKABLE = 85,
    D3DFMT_L16 = 81,
    D3DFMT_VERTEXDATA = 100,
    D3DFMT_INDEX16 = 101,
    D3DFMT_INDEX32 = 102,
    D3DFMT_Q16W16V16U16 = 110,
    D3DFMT_MULTI2_ARGB8 = MAKEFOURCC('M', 'E', 'T', '1'),
    D3DFMT_R16F = 111,
    D3DFMT_G16R16F = 112,
    D3DFMT_A16B16G16R16F = 113,
    D3DFMT_R32F = 114,
    D3DFMT_G32R32F = 115,
    D3DFMT_A32B32G32R32F = 116,
    D3DFMT_CxV8U8 = 117,
    D3DFMT_A1 = 118,
    D3DFMT_A2B10G10R10_XR_BIAS = 119,
    D3DFMT_BINARYBUFFER = 199,
    D3DFMT_FORCE_DWORD = 0x7fffffff
} D3DFORMAT;

typedef enum _D3DPOOL {
    D3DPOOL_DEFAULT = 0,
    D3DPOOL_MANAGED = 1,
    D3DPOOL_SYSTEMMEM = 2,
    D3DPOOL_SCRATCH = 3,
    D3DPOOL_FORCE_DWORD = 0x7fffffff
} D3DPOOL;

typedef enum _D3DRESOURCETYPE {
    D3DRTYPE_SURFACE = 1,
    D3DRTYPE_VOLUME = 2,
    D3DRTYPE_TEXTURE = 3,
    D3DRTYPE_VOLUMETEXTURE = 4,
    D3DRTYPE_CUBETEXTURE = 5,
    D3DRTYPE_VERTEXBUFFER = 6,
    D3DRTYPE_INDEXBUFFER = 7,
    D3DRTYPE_FORCE_DWORD = 0x7fffffff
} D3DRESOURCETYPE;

typedef enum _D3DMULTISAMPLE_TYPE {
    D3DMULTISAMPLE_NONE = 0,
    D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff
} D3DMULTISAMPLE_TYPE;

typedef enum _D3DDEVTYPE {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_SW = 3,
    D3DDEVTYPE_NULLREF = 4,
    D3DDEVTYPE_FORCE_DWORD = 0x7fffffff
} D3DDEVTYPE;

typedef enum _D3DSWAPEFFECT {
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_FLIP = 2,
    D3DSWAPEFFECT_COPY = 3,
    D3DSWAPEFFECT_FORCE_DWORD = 0x7fffffff
} D3DSWAPEFFECT;

typedef enum _D3DBACKBUFFER_TYPE {
    D3DBACKBUFFER_TYPE_MONO = 0,
    D3DBACKBUFFER_TYPE_FORCE_DWORD = 0x7fffffff
} D3DBACKBUFFER_TYPE;

typedef enum _D3DPRIMITIVETYPE {
    D3DPT_POINTLIST = 1,
    D3DPT_LINELIST = 2,
    D3DPT_LINESTRIP = 3,
    D3DPT_TRIANGLELIST = 4,
    D3DPT_TRIANGLESTRIP = 5,
    D3DPT_TRIANGLEFAN = 6,
    D3DPT_FORCE_DWORD = 0x7fffffff
} D3DPRIMITIVETYPE;

// A matrix and a viewport (d3d9types.h).
typedef struct _D3DMATRIX {
    union {
        struct {
            float _11, _12, _13, _14;
            float _21, _22, _23, _24;
            float _31, _32, _33, _34;
            float _41, _42, _43, _44;
        };
        float m[4][4];
    };
} D3DMATRIX;

typedef struct _D3DVIEWPORT9 {
    DWORD X;
    DWORD Y;
    DWORD Width;
    DWORD Height;
    float MinZ;
    float MaxZ;
} D3DVIEWPORT9;

// Vertex declarations.
typedef enum _D3DDECLTYPE {
    D3DDECLTYPE_FLOAT1 = 0,
    D3DDECLTYPE_FLOAT2 = 1,
    D3DDECLTYPE_FLOAT3 = 2,
    D3DDECLTYPE_FLOAT4 = 3,
    D3DDECLTYPE_D3DCOLOR = 4,
    D3DDECLTYPE_UNUSED = 17
} D3DDECLTYPE;

typedef enum _D3DDECLMETHOD {
    D3DDECLMETHOD_DEFAULT = 0
} D3DDECLMETHOD;

typedef enum _D3DDECLUSAGE {
    D3DDECLUSAGE_POSITION = 0,
    D3DDECLUSAGE_NORMAL = 3,
    D3DDECLUSAGE_TEXCOORD = 5,
    D3DDECLUSAGE_POSITIONT = 9,
    D3DDECLUSAGE_COLOR = 10
} D3DDECLUSAGE;

typedef struct _D3DVERTEXELEMENT9 {
    WORD Stream;
    WORD Offset;
    BYTE Type;
    BYTE Method;
    BYTE Usage;
    BYTE UsageIndex;
} D3DVERTEXELEMENT9;

#define D3DDECL_END() {0xFF, 0, D3DDECLTYPE_UNUSED, 0, 0, 0}

typedef struct _D3DSURFACE_DESC {
    D3DFORMAT Format;
    D3DRESOURCETYPE Type;
    DWORD Usage;
    D3DPOOL Pool;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD MultiSampleQuality;
    UINT Width;
    UINT Height;
} D3DSURFACE_DESC;

typedef struct _D3DLOCKED_RECT {
    INT Pitch;
    void *pBits;
} D3DLOCKED_RECT;

typedef struct _D3DDISPLAYMODE {
    UINT Width;
    UINT Height;
    UINT RefreshRate;
    D3DFORMAT Format;
} D3DDISPLAYMODE;

typedef struct _D3DPRESENT_PARAMETERS_ {
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    D3DFORMAT BackBufferFormat;
    UINT BackBufferCount;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD MultiSampleQuality;
    D3DSWAPEFFECT SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    D3DFORMAT AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT PresentationInterval;
} D3DPRESENT_PARAMETERS;

typedef struct _D3DVSHADERCAPS2_0 {
    DWORD Caps;
    INT DynamicFlowControlDepth;
    INT NumTemps;
    INT StaticFlowControlDepth;
} D3DVSHADERCAPS2_0;

typedef struct _D3DPSHADERCAPS2_0 {
    DWORD Caps;
    INT DynamicFlowControlDepth;
    INT NumTemps;
    INT StaticFlowControlDepth;
    INT NumInstructionSlots;
} D3DPSHADERCAPS2_0;

typedef struct _D3DCAPS9 {
    D3DDEVTYPE DeviceType;
    UINT AdapterOrdinal;
    DWORD Caps;
    DWORD Caps2;
    DWORD Caps3;
    DWORD PresentationIntervals;
    DWORD CursorCaps;
    DWORD DevCaps;
    DWORD PrimitiveMiscCaps;
    DWORD RasterCaps;
    DWORD ZCmpCaps;
    DWORD SrcBlendCaps;
    DWORD DestBlendCaps;
    DWORD AlphaCmpCaps;
    DWORD ShadeCaps;
    DWORD TextureCaps;
    DWORD TextureFilterCaps;
    DWORD CubeTextureFilterCaps;
    DWORD VolumeTextureFilterCaps;
    DWORD TextureAddressCaps;
    DWORD VolumeTextureAddressCaps;
    DWORD LineCaps;
    DWORD MaxTextureWidth;
    DWORD MaxTextureHeight;
    DWORD MaxVolumeExtent;
    DWORD MaxTextureRepeat;
    DWORD MaxTextureAspectRatio;
    DWORD MaxAnisotropy;
    float MaxVertexW;
    float GuardBandLeft;
    float GuardBandTop;
    float GuardBandRight;
    float GuardBandBottom;
    float ExtentsAdjust;
    DWORD StencilCaps;
    DWORD FVFCaps;
    DWORD TextureOpCaps;
    DWORD MaxTextureBlendStages;
    DWORD MaxSimultaneousTextures;
    DWORD VertexProcessingCaps;
    DWORD MaxActiveLights;
    DWORD MaxUserClipPlanes;
    DWORD MaxVertexBlendMatrices;
    DWORD MaxVertexBlendMatrixIndex;
    float MaxPointSize;
    DWORD MaxPrimitiveCount;
    DWORD MaxVertexIndex;
    DWORD MaxStreams;
    DWORD MaxStreamStride;
    DWORD VertexShaderVersion;
    DWORD MaxVertexShaderConst;
    DWORD PixelShaderVersion;
    float PixelShader1xMaxValue;
    DWORD DevCaps2;
    float MaxNpatchTessellationLevel;
    DWORD Reserved5;
    UINT MasterAdapterOrdinal;
    UINT AdapterOrdinalInGroup;
    UINT NumberOfAdaptersInGroup;
    DWORD DeclTypes;
    DWORD NumSimultaneousRTs;
    DWORD StretchRectFilterCaps;
    D3DVSHADERCAPS2_0 VS20Caps;
    D3DPSHADERCAPS2_0 PS20Caps;
    DWORD VertexTextureFilterCaps;
    DWORD MaxVShaderInstructionsExecuted;
    DWORD MaxPShaderInstructionsExecuted;
    DWORD MaxVertexShader30InstructionSlots;
    DWORD MaxPixelShader30InstructionSlots;
} D3DCAPS9;

#define D3DCREATE_SOFTWARE_VERTEXPROCESSING 0x00000020L
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x00000040L
#define D3DCREATE_MIXED_VERTEXPROCESSING 0x00000080L

#define D3DUSAGE_RENDERTARGET 0x00000001L
#define D3DUSAGE_WRITEONLY 0x00000008L
#define D3DUSAGE_SOFTWAREPROCESSING 0x00000010L
#define D3DUSAGE_DYNAMIC 0x00000200L

#define D3DCLEAR_TARGET 0x00000001L
#define D3DCLEAR_ZBUFFER 0x00000002L
#define D3DCLEAR_STENCIL 0x00000004L

#define D3DPRESENT_INTERVAL_DEFAULT 0x00000000L
#define D3DPRESENT_INTERVAL_ONE 0x00000001L
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000L

#define D3DDEVCAPS_EXECUTESYSTEMMEMORY 0x00000010L
#define D3DDEVCAPS_TLVERTEXSYSTEMMEMORY 0x00000040L
#define D3DDEVCAPS_TEXTUREVIDEOMEMORY 0x00000200L
#define D3DDEVCAPS_DRAWPRIMTLVERTEX 0x00000400L
#define D3DDEVCAPS_HWTRANSFORMANDLIGHT 0x00010000L
#define D3DDEVCAPS_HWRASTERIZATION 0x00080000L
#define D3DCAPS2_DYNAMICTEXTURES 0x20000000L
#define D3DCURSORCAPS_COLOR 0x00000001L
#define D3DPTEXTURECAPS_ALPHA 0x00000004L
#define D3DPMISCCAPS_CULLNONE 0x00000010L
#define D3DPMISCCAPS_BLENDOP 0x00000800L
#define D3DPMISCCAPS_SEPARATEALPHABLEND 0x00020000L
#define D3DVS_VERSION(major, minor) (0xfffe0000 | ((major) << 8) | (minor))
#define D3DPS_VERSION(major, minor) (0xffff0000 | ((major) << 8) | (minor))

#define D3DLOCK_READONLY 0x00000010L

#define D3D_OK ((HRESULT)0)
#define D3DERR_DRIVERINTERNALERROR ((HRESULT)0x88760827L)
#define D3DERR_NOTAVAILABLE ((HRESULT)0x8876086aL)
#define D3DERR_INVALIDCALL ((HRESULT)0x8876086cL)
#define D3DERR_DEVICELOST ((HRESULT)0x88760868L)
#define D3DERR_DEVICENOTRESET ((HRESULT)0x88760869L)

// The device's states the effects set (the game sets none itself), with the
// values the browser's device acts on.
typedef enum _D3DRENDERSTATETYPE {
    D3DRS_ZENABLE = 7,
    D3DRS_FILLMODE = 8,
    D3DRS_ZWRITEENABLE = 14,
    D3DRS_ALPHATESTENABLE = 15,
    D3DRS_SRCBLEND = 19,
    D3DRS_DESTBLEND = 20,
    D3DRS_CULLMODE = 22,
    D3DRS_ZFUNC = 23,
    D3DRS_ALPHAREF = 24,
    D3DRS_ALPHAFUNC = 25,
    D3DRS_ALPHABLENDENABLE = 27,
    D3DRS_COLORWRITEENABLE = 168,
    D3DRS_BLENDOP = 171,
    D3DRS_SEPARATEALPHABLENDENABLE = 206,
    D3DRS_SRCBLENDALPHA = 207,
    D3DRS_DESTBLENDALPHA = 208,
    D3DRS_BLENDOPALPHA = 209,
    D3DRS_FORCE_DWORD = 0x7fffffff
} D3DRENDERSTATETYPE;

typedef enum _D3DSAMPLERSTATETYPE {
    D3DSAMP_ADDRESSU = 1,
    D3DSAMP_ADDRESSV = 2,
    D3DSAMP_ADDRESSW = 3,
    D3DSAMP_BORDERCOLOR = 4,
    D3DSAMP_MAGFILTER = 5,
    D3DSAMP_MINFILTER = 6,
    D3DSAMP_MIPFILTER = 7,
    D3DSAMP_MIPMAPLODBIAS = 8,
    D3DSAMP_MAXMIPLEVEL = 9,
    D3DSAMP_MAXANISOTROPY = 10,
    D3DSAMP_SRGBTEXTURE = 11,
    D3DSAMP_ELEMENTINDEX = 12,
    D3DSAMP_DMAPOFFSET = 13,
    D3DSAMP_FORCE_DWORD = 0x7fffffff
} D3DSAMPLERSTATETYPE;

typedef enum _D3DTEXTUREFILTERTYPE {
    D3DTEXF_NONE = 0,
    D3DTEXF_POINT = 1,
    D3DTEXF_LINEAR = 2,
    D3DTEXF_ANISOTROPIC = 3,
    D3DTEXF_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREFILTERTYPE;

typedef enum _D3DTEXTUREADDRESS {
    D3DTADDRESS_WRAP = 1,
    D3DTADDRESS_MIRROR = 2,
    D3DTADDRESS_CLAMP = 3,
    D3DTADDRESS_BORDER = 4,
    D3DTADDRESS_MIRRORONCE = 5,
    D3DTADDRESS_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREADDRESS;

typedef enum _D3DBLEND {
    D3DBLEND_ZERO = 1,
    D3DBLEND_ONE = 2,
    D3DBLEND_SRCCOLOR = 3,
    D3DBLEND_INVSRCCOLOR = 4,
    D3DBLEND_SRCALPHA = 5,
    D3DBLEND_INVSRCALPHA = 6,
    D3DBLEND_DESTALPHA = 7,
    D3DBLEND_INVDESTALPHA = 8,
    D3DBLEND_DESTCOLOR = 9,
    D3DBLEND_INVDESTCOLOR = 10,
    D3DBLEND_SRCALPHASAT = 11,
    D3DBLEND_FORCE_DWORD = 0x7fffffff
} D3DBLEND;

typedef enum _D3DBLENDOP {
    D3DBLENDOP_ADD = 1,
    D3DBLENDOP_SUBTRACT = 2,
    D3DBLENDOP_REVSUBTRACT = 3,
    D3DBLENDOP_MIN = 4,
    D3DBLENDOP_MAX = 5,
    D3DBLENDOP_FORCE_DWORD = 0x7fffffff
} D3DBLENDOP;

typedef enum _D3DCMPFUNC {
    D3DCMP_NEVER = 1,
    D3DCMP_LESS = 2,
    D3DCMP_EQUAL = 3,
    D3DCMP_LESSEQUAL = 4,
    D3DCMP_GREATER = 5,
    D3DCMP_NOTEQUAL = 6,
    D3DCMP_GREATEREQUAL = 7,
    D3DCMP_ALWAYS = 8,
    D3DCMP_FORCE_DWORD = 0x7fffffff
} D3DCMPFUNC;

typedef enum _D3DCULL {
    D3DCULL_NONE = 1,
    D3DCULL_CW = 2,
    D3DCULL_CCW = 3,
    D3DCULL_FORCE_DWORD = 0x7fffffff
} D3DCULL;

struct IDirect3D9;
struct IDirect3DDevice9;
struct IDirect3DSwapChain9;
struct IDirect3DResource9;
struct IDirect3DBaseTexture9;
struct IDirect3DTexture9;
struct IDirect3DSurface9;
struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct IDirect3DVertexDeclaration9;

struct IDirect3D9 : public IUnknown {
    virtual void WINAPI unused_RegisterSoftwareDevice() {}                            // slot 3
    virtual void WINAPI unused_GetAdapterCount() {}
    virtual void WINAPI unused_GetAdapterIdentifier() {}
    virtual void WINAPI unused_GetAdapterModeCount() {}
    virtual void WINAPI unused_EnumAdapterModes() {}
    virtual HRESULT WINAPI GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE *pMode) = 0;  // slot 8
    virtual void WINAPI unused_CheckDeviceType() {}
    virtual HRESULT WINAPI CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat,
                                             DWORD Usage, D3DRESOURCETYPE RType,
                                             D3DFORMAT CheckFormat) = 0;                // slot 10
    virtual void WINAPI unused_CheckDeviceMultiSampleType() {}
    virtual void WINAPI unused_CheckDepthStencilMatch() {}
    virtual void WINAPI unused_CheckDeviceFormatConversion() {}
    virtual void WINAPI unused_GetDeviceCaps() {}
    virtual void WINAPI unused_GetAdapterMonitor() {}
    virtual HRESULT WINAPI CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow,
                                        DWORD BehaviorFlags, D3DPRESENT_PARAMETERS *pPresentationParameters,
                                        IDirect3DDevice9 **ppReturnedDeviceInterface) = 0;  // slot 16
};

struct IDirect3DDevice9 : public IUnknown {
    virtual HRESULT WINAPI TestCooperativeLevel() = 0;                                 // slot 3
    virtual void WINAPI unused_GetAvailableTextureMem() {}
    virtual void WINAPI unused_EvictManagedResources() {}
    virtual void WINAPI unused_GetDirect3D() {}
    virtual HRESULT WINAPI GetDeviceCaps(D3DCAPS9 *pCaps) = 0;                         // slot 7
    virtual void WINAPI unused_GetDisplayMode() {}
    virtual void WINAPI unused_GetCreationParameters() {}
    virtual HRESULT WINAPI SetCursorProperties(UINT XHotSpot, UINT YHotSpot,
                                               IDirect3DSurface9 *pCursorBitmap) = 0;   // slot 10
    virtual void WINAPI unused_SetCursorPosition() {}
    virtual BOOL WINAPI ShowCursor(BOOL bShow) = 0;                                    // slot 12
    virtual void WINAPI unused_CreateAdditionalSwapChain() {}
    virtual HRESULT WINAPI GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9 **pSwapChain) = 0;  // slot 14
    virtual void WINAPI unused_GetNumberOfSwapChains() {}
    virtual HRESULT WINAPI Reset(D3DPRESENT_PARAMETERS *pPresentationParameters) = 0;  // slot 16
    virtual HRESULT WINAPI Present(const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride,
                                   const void *pDirtyRegion) = 0;                      // slot 17
    virtual void WINAPI unused_GetBackBuffer() {}
    virtual void WINAPI unused_GetRasterStatus() {}
    virtual void WINAPI unused_SetDialogBoxMode() {}
    virtual void WINAPI unused_SetGammaRamp() {}
    virtual void WINAPI unused_GetGammaRamp() {}
    virtual HRESULT WINAPI CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format,
                                         D3DPOOL Pool, IDirect3DTexture9 **ppTexture,
                                         HANDLE *pSharedHandle) = 0;                   // slot 23
    virtual void WINAPI unused_CreateVolumeTexture() {}
    virtual void WINAPI unused_CreateCubeTexture() {}
    virtual HRESULT WINAPI CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool,
                                              IDirect3DVertexBuffer9 **ppVertexBuffer,
                                              HANDLE *pSharedHandle) = 0;              // slot 26
    virtual HRESULT WINAPI CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                             IDirect3DIndexBuffer9 **ppIndexBuffer,
                                             HANDLE *pSharedHandle) = 0;               // slot 27
    virtual HRESULT WINAPI CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format,
                                              D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
                                              BOOL Lockable, IDirect3DSurface9 **ppSurface,
                                              HANDLE *pSharedHandle) = 0;              // slot 28
    virtual void WINAPI unused_CreateDepthStencilSurface() {}
    virtual HRESULT WINAPI UpdateSurface(IDirect3DSurface9 *pSourceSurface, const RECT *pSourceRect,
                                         IDirect3DSurface9 *pDestinationSurface,
                                         const POINT *pDestPoint) = 0;                 // slot 30
    virtual void WINAPI unused_UpdateTexture() {}
    virtual void WINAPI unused_GetRenderTargetData() {}
    virtual void WINAPI unused_GetFrontBufferData() {}
    virtual void WINAPI unused_StretchRect() {}
    virtual HRESULT WINAPI ColorFill(IDirect3DSurface9 *pSurface, const RECT *pRect, D3DCOLOR color) = 0;  // slot 35
    virtual HRESULT WINAPI CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format,
                                                       D3DPOOL Pool, IDirect3DSurface9 **ppSurface,
                                                       HANDLE *pSharedHandle) = 0;     // slot 36
    virtual HRESULT WINAPI SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9 *pRenderTarget) = 0;  // slot 37
    virtual void WINAPI unused_GetRenderTarget() {}
    virtual void WINAPI unused_SetDepthStencilSurface() {}
    virtual void WINAPI unused_GetDepthStencilSurface() {}
    virtual HRESULT WINAPI BeginScene() = 0;                                           // slot 41
    virtual HRESULT WINAPI EndScene() = 0;                                             // slot 42
    virtual HRESULT WINAPI Clear(DWORD Count, const void *pRects, DWORD Flags, D3DCOLOR Color, float Z,
                                 DWORD Stencil) = 0;                                   // slot 43
    virtual void WINAPI unused_SetTransform() {}
    virtual void WINAPI unused_GetTransform() {}
    virtual void WINAPI unused_MultiplyTransform() {}
    virtual HRESULT WINAPI SetViewport(const D3DVIEWPORT9 *pViewport) = 0;            // slot 47
    virtual void WINAPI unused_GetViewport() {}
    virtual void WINAPI unused_SetMaterial() {}
    virtual void WINAPI unused_GetMaterial() {}
    virtual void WINAPI unused_SetLight() {}
    virtual void WINAPI unused_GetLight() {}
    virtual void WINAPI unused_LightEnable() {}
    virtual void WINAPI unused_GetLightEnable() {}
    virtual void WINAPI unused_SetClipPlane() {}
    virtual void WINAPI unused_GetClipPlane() {}
    virtual void WINAPI unused_SetRenderState() {}
    virtual void WINAPI unused_GetRenderState() {}
    virtual void WINAPI unused_CreateStateBlock() {}
    virtual void WINAPI unused_BeginStateBlock() {}
    virtual void WINAPI unused_EndStateBlock() {}
    virtual void WINAPI unused_SetClipStatus() {}
    virtual void WINAPI unused_GetClipStatus() {}
    virtual void WINAPI unused_GetTexture() {}
    virtual void WINAPI unused_SetTexture() {}
    virtual void WINAPI unused_GetTextureStageState() {}
    virtual void WINAPI unused_SetTextureStageState() {}
    virtual void WINAPI unused_GetSamplerState() {}
    virtual void WINAPI unused_SetSamplerState() {}
    virtual void WINAPI unused_ValidateDevice() {}
    virtual void WINAPI unused_SetPaletteEntries() {}
    virtual void WINAPI unused_GetPaletteEntries() {}
    virtual void WINAPI unused_SetCurrentTexturePalette() {}
    virtual void WINAPI unused_GetCurrentTexturePalette() {}
    virtual void WINAPI unused_SetScissorRect() {}
    virtual void WINAPI unused_GetScissorRect() {}
    virtual void WINAPI unused_SetSoftwareVertexProcessing() {}
    virtual void WINAPI unused_GetSoftwareVertexProcessing() {}
    virtual void WINAPI unused_SetNPatchMode() {}
    virtual void WINAPI unused_GetNPatchMode() {}
    virtual HRESULT WINAPI DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
                                         UINT PrimitiveCount) = 0;                     // slot 81
    virtual HRESULT WINAPI DrawIndexedPrimitive(D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinVertexIndex,
                                                UINT NumVertices, UINT startIndex,
                                                UINT primCount) = 0;                   // slot 82
    virtual void WINAPI unused_DrawPrimitiveUP() {}
    virtual void WINAPI unused_DrawIndexedPrimitiveUP() {}
    virtual void WINAPI unused_ProcessVertices() {}
    virtual HRESULT WINAPI CreateVertexDeclaration(const D3DVERTEXELEMENT9 *pVertexElements,
                                                   IDirect3DVertexDeclaration9 **ppDecl) = 0;  // slot 86
    virtual HRESULT WINAPI SetVertexDeclaration(IDirect3DVertexDeclaration9 *pDecl) = 0;  // slot 87
    virtual void WINAPI unused_GetVertexDeclaration() {}
    virtual void WINAPI unused_SetFVF() {}
    virtual void WINAPI unused_GetFVF() {}
    virtual void WINAPI unused_CreateVertexShader() {}
    virtual void WINAPI unused_SetVertexShader() {}
    virtual void WINAPI unused_GetVertexShader() {}
    virtual void WINAPI unused_SetVertexShaderConstantF() {}
    virtual void WINAPI unused_GetVertexShaderConstantF() {}
    virtual void WINAPI unused_SetVertexShaderConstantI() {}
    virtual void WINAPI unused_GetVertexShaderConstantI() {}
    virtual void WINAPI unused_SetVertexShaderConstantB() {}
    virtual void WINAPI unused_GetVertexShaderConstantB() {}
    virtual HRESULT WINAPI SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9 *pStreamData,
                                           UINT OffsetInBytes, UINT Stride) = 0;       // slot 100
    virtual void WINAPI unused_GetStreamSource() {}
    virtual void WINAPI unused_SetStreamSourceFreq() {}
    virtual void WINAPI unused_GetStreamSourceFreq() {}
    virtual HRESULT WINAPI SetIndices(IDirect3DIndexBuffer9 *pIndexData) = 0;          // slot 104
};

struct IDirect3DSwapChain9 : public IUnknown {
    virtual void WINAPI unused_Present() {}                                           // slot 3
    virtual void WINAPI unused_GetFrontBufferData() {}
    virtual HRESULT WINAPI GetBackBuffer(UINT iBackBuffer, D3DBACKBUFFER_TYPE Type,
                                         IDirect3DSurface9 **ppBackBuffer) = 0;        // slot 5
};

struct IDirect3DResource9 : public IUnknown {
    virtual void WINAPI unused_GetDevice() {}                                         // slot 3
    virtual void WINAPI unused_SetPrivateData() {}
    virtual void WINAPI unused_GetPrivateData() {}
    virtual void WINAPI unused_FreePrivateData() {}
    virtual void WINAPI unused_SetPriority() {}
    virtual void WINAPI unused_GetPriority() {}
    virtual void WINAPI unused_PreLoad() {}
    virtual void WINAPI unused_GetType() {}                                           // slot 10
};

struct IDirect3DBaseTexture9 : public IDirect3DResource9 {
    virtual void WINAPI unused_SetLOD() {}                                            // slot 11
    virtual void WINAPI unused_GetLOD() {}
    virtual void WINAPI unused_GetLevelCount() {}
    virtual void WINAPI unused_SetAutoGenFilterType() {}
    virtual void WINAPI unused_GetAutoGenFilterType() {}
    virtual void WINAPI unused_GenerateMipSubLevels() {}                              // slot 16
};

struct IDirect3DTexture9 : public IDirect3DBaseTexture9 {
    virtual HRESULT WINAPI GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc) = 0;       // slot 17
    virtual HRESULT WINAPI GetSurfaceLevel(UINT Level, IDirect3DSurface9 **ppSurfaceLevel) = 0;  // slot 18
    virtual HRESULT WINAPI LockRect(UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect,
                                    DWORD Flags) = 0;                                  // slot 19
    virtual HRESULT WINAPI UnlockRect(UINT Level) = 0;                                 // slot 20
};

struct IDirect3DSurface9 : public IDirect3DResource9 {
    virtual void WINAPI unused_GetContainer() {}                                      // slot 11
    virtual HRESULT WINAPI GetDesc(D3DSURFACE_DESC *pDesc) = 0;                        // slot 12
    virtual HRESULT WINAPI LockRect(D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) = 0;  // slot 13
    virtual HRESULT WINAPI UnlockRect() = 0;                                           // slot 14
    virtual HRESULT WINAPI GetDC(HDC *phdc) = 0;                                       // slot 15
    virtual HRESULT WINAPI ReleaseDC(HDC hdc) = 0;                                     // slot 16
};

struct IDirect3DVertexBuffer9 : public IDirect3DResource9 {
    virtual HRESULT WINAPI Lock(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) = 0;  // slot 11
    virtual HRESULT WINAPI Unlock() = 0;                                               // slot 12
};

struct IDirect3DIndexBuffer9 : public IDirect3DResource9 {
    virtual HRESULT WINAPI Lock(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) = 0;  // slot 11
    virtual HRESULT WINAPI Unlock() = 0;                                               // slot 12
};

struct IDirect3DVertexDeclaration9 : public IUnknown {
};

typedef struct IDirect3D9 *LPDIRECT3D9;
typedef struct IDirect3DDevice9 *LPDIRECT3DDEVICE9;
typedef struct IDirect3DBaseTexture9 *LPDIRECT3DBASETEXTURE9;
typedef struct IDirect3DTexture9 *LPDIRECT3DTEXTURE9;
typedef struct IDirect3DSurface9 *LPDIRECT3DSURFACE9;
typedef struct IDirect3DVertexBuffer9 *LPDIRECT3DVERTEXBUFFER9;
typedef struct IDirect3DIndexBuffer9 *LPDIRECT3DINDEXBUFFER9;

#ifdef __cplusplus
extern "C" {
#endif

IDirect3D9 *WINAPI Direct3DCreate9(UINT SDKVersion);

#ifdef __cplusplus
}
#endif

#if defined(_COM_SMARTPTR_TYPEDEF)
_COM_SMARTPTR_TYPEDEF(IDirect3DTexture9, __uuidof(IDirect3DTexture9));
_COM_SMARTPTR_TYPEDEF(IDirect3DSurface9, __uuidof(IDirect3DSurface9));
#endif
