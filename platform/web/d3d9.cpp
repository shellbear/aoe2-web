// Direct3D 9 for the browser: the object the draw system makes the device
// with (engine/render/drawsystem.cpp), the device, its swap chain, surfaces,
// textures, vertex buffers and declarations, drawn with WebGL 2 (webgl.js);
// and D3DX's loading of a texture from an image file. d3d9web.h says how
// the pixels are kept, d3dx9effect.cpp has the effects that drive the draws.
//
// The game draws its screens on the processor, into surfaces it locks (the
// UI composition texture, the sprite and attribute buffers), and has the
// device compose them on the back buffer with its effects, a quad of
// transformed vertices each (Paint, CompositeUI, StretchTexture), then
// presents. The terrain is the one mesh it draws in 3D: indexed triangles of
// vertices the Terrain and Water effects' vertex shaders transform, into the
// terrain and attribute surfaces (terrainrenderer.cpp). So the device here
// does what the game asks of the hardware: clears and fills, copies from
// system memory, the draws of those quads and of the mesh with the effects'
// states and shaders (both translated to GLSL in webgl.js), and Present,
// which shows the back buffer on the page's canvas.

#include "d3d9web.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>

// The WebGL context textures are made in: 0 when there is none (under Node,
// or a browser without WebGL 2), counted up each time the page gives a new
// one after losing it.
static int s_generation;

// Reports a feature of Direct3D the game reached and the browser does not
// do, once: Deferred() keeps the text, so it is kept here.
static void DeferredOnce(const std::string &what)
{
    static std::vector<std::string> reported;
    if (std::find(reported.begin(), reported.end(), what) != reported.end())
        return;
    reported.push_back(what);
    Deferred(reported.back().c_str());
}

// --- the pixels -----------------------------------------------------------------------------

static UINT BytesPerPixel(D3DFORMAT format)
{
    return format == D3DFMT_A8 ? 1 : 4;
}

// The formats the device makes surfaces of: 32-bit colours and 8-bit alpha.
static bool Supported(D3DFORMAT format)
{
    return format == D3DFMT_A8R8G8B8 || format == D3DFMT_X8R8G8B8 || format == D3DFMT_A8;
}

WebPixels::WebPixels(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool)
    : width(width), height(height), format(format), usage(usage), pool(pool), bytesPerPixel(BytesPerPixel(format)),
      pitch(width * BytesPerPixel(format)), bits((size_t)width * height * BytesPerPixel(format), 0), texture(0),
      generation(0), memoryNewer(false), textureNewer(false)
{
}

WebPixels::~WebPixels()
{
    if (texture != 0 && generation == s_generation)
        WebGLDeleteTexture(texture);
}

bool WebPixels::ToTexture()
{
    if (s_generation == 0)
        return false;
    bool alphaOnly = format == D3DFMT_A8;
    if (texture == 0 || generation != s_generation) {
        // A texture made in a context that was lost is gone: made again from
        // the memory, which is what is left.
        texture = WebGLCreateTexture(width, height, alphaOnly, bits.data(), pitch);
        generation = s_generation;
        memoryNewer = false;
        textureNewer = false;
        return texture != 0;
    }
    if (memoryNewer) {
        WebGLUpload(texture, 0, 0, width, height, alphaOnly, bits.data(), pitch);
        memoryNewer = false;
    }
    return true;
}

void WebPixels::ToMemory()
{
    if (textureNewer && texture != 0 && generation == s_generation)
        WebGLRead(texture, width, height, bits.data(), pitch);
    textureNewer = false;
}

void WebPixels::Fill(const RECT *rect, D3DCOLOR color)
{
    int left = 0, top = 0, right = width, bottom = height;
    if (rect != NULL) {
        left = std::max<int>(rect->left, 0);
        top = std::max<int>(rect->top, 0);
        right = std::min<int>(rect->right, width);
        bottom = std::min<int>(rect->bottom, height);
    }
    if (left >= right || top >= bottom)
        return;
    // A render target is filled where it is drawn: in WebGL (the rest of it
    // made current there first when the memory is newer).
    bool whole = left == 0 && top == 0 && right == (int)width && bottom == (int)height;
    if ((usage & D3DUSAGE_RENDERTARGET) && format != D3DFMT_A8 && s_generation != 0) {
        if (whole && (texture == 0 || generation != s_generation)) {
            texture = WebGLCreateTexture(width, height, 0, NULL, pitch);
            generation = s_generation;
        }
        else if (!whole)
            ToTexture();
        if (texture != 0 && generation == s_generation) {
            // In the texture's byte order, Direct3D's: blue, green, red, alpha.
            WebGLFill(texture, left, top, right - left, bottom - top, color & 0xff, color >> 8 & 0xff,
                      color >> 16 & 0xff, color >> 24);
            textureNewer = true;
            memoryNewer = false;
            return;
        }
    }
    ToMemory();
    for (int y = top; y < bottom; y++) {
        unsigned char *line = bits.data() + y * pitch;
        if (bytesPerPixel == 1)
            memset(line + left, color >> 24, right - left);
        else
            for (int x = left; x < right; x++)
                memcpy(line + x * 4, &color, 4);
    }
    memoryNewer = true;
}

D3DSURFACE_DESC WebPixels::Description() const
{
    D3DSURFACE_DESC description;
    description.Format = format;
    description.Type = D3DRTYPE_SURFACE;
    description.Usage = usage;
    description.Pool = pool;
    description.MultiSampleType = D3DMULTISAMPLE_NONE;
    description.MultiSampleQuality = 0;
    description.Width = width;
    description.Height = height;
    return description;
}

// --- surfaces and textures ---------------------------------------------------------------------

WebSurface::WebSurface(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool, IUnknown *container)
    : pixels(width, height, format, usage, pool), m_container(container), m_references(container != NULL ? 0 : 1),
      m_locked(false), m_lockFlags(0), m_dc(NULL)
{
}

WebSurface::~WebSurface()
{
    if (m_dc != NULL)
        WebDeleteSurfaceDC(m_dc);
}

HRESULT WINAPI WebSurface::QueryInterface(const GUID &, void **object)
{
    *object = NULL;
    return E_NOTIMPL;
}

// A texture's surface lives as long as the texture: its references are the
// texture's, as in Direct3D.
ULONG WINAPI WebSurface::AddRef()
{
    if (m_container != NULL)
        return m_container->AddRef();
    return ++m_references;
}

ULONG WINAPI WebSurface::Release()
{
    if (m_container != NULL)
        return m_container->Release();
    ULONG left = --m_references;
    if (left == 0)
        delete this;
    return left;
}

HRESULT WINAPI WebSurface::GetDesc(D3DSURFACE_DESC *description)
{
    *description = pixels.Description();
    return D3D_OK;
}

HRESULT WINAPI WebSurface::LockRect(D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags)
{
    if (m_locked || m_dc != NULL)
        return D3DERR_INVALIDCALL;
    pixels.ToMemory();
    unsigned char *bits = pixels.bits.data();
    if (rect != NULL)
        bits += rect->top * pixels.pitch + rect->left * pixels.bytesPerPixel;
    locked->Pitch = pixels.pitch;
    locked->pBits = bits;
    m_locked = true;
    m_lockFlags = flags;
    return D3D_OK;
}

HRESULT WINAPI WebSurface::UnlockRect()
{
    if (!m_locked)
        return D3DERR_INVALIDCALL;
    m_locked = false;
    if (!(m_lockFlags & D3DLOCK_READONLY))
        pixels.memoryNewer = true;
    return D3D_OK;
}

// A device context over the surface's memory, for GDI to draw in (text).
HRESULT WINAPI WebSurface::GetDC(HDC *context)
{
    *context = NULL;
    if (m_locked || m_dc != NULL || pixels.format == D3DFMT_A8)
        return D3DERR_INVALIDCALL;
    pixels.ToMemory();
    m_dc = WebCreateSurfaceDC(pixels.bits.data(), pixels.pitch, pixels.width, pixels.height, 32);
    *context = m_dc;
    return D3D_OK;
}

HRESULT WINAPI WebSurface::ReleaseDC(HDC context)
{
    if (context == NULL || context != m_dc)
        return D3DERR_INVALIDCALL;
    WebDeleteSurfaceDC(m_dc);
    m_dc = NULL;
    pixels.memoryNewer = true;
    return D3D_OK;
}

WebTexture::WebTexture(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool)
    : level(width, height, format, usage, pool, this), m_references(1)
{
}

HRESULT WINAPI WebTexture::QueryInterface(const GUID &, void **object)
{
    *object = NULL;
    return E_NOTIMPL;
}

ULONG WINAPI WebTexture::AddRef()
{
    return ++m_references;
}

ULONG WINAPI WebTexture::Release()
{
    ULONG left = --m_references;
    if (left == 0)
        delete this;
    return left;
}

HRESULT WINAPI WebTexture::GetLevelDesc(UINT index, D3DSURFACE_DESC *description)
{
    if (index != 0)
        return D3DERR_INVALIDCALL;
    return level.GetDesc(description);
}

HRESULT WINAPI WebTexture::GetSurfaceLevel(UINT index, IDirect3DSurface9 **surface)
{
    if (index != 0) {
        *surface = NULL;
        return D3DERR_INVALIDCALL;
    }
    level.AddRef();
    *surface = &level;
    return D3D_OK;
}

HRESULT WINAPI WebTexture::LockRect(UINT index, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags)
{
    if (index != 0)
        return D3DERR_INVALIDCALL;
    return level.LockRect(locked, rect, flags);
}

HRESULT WINAPI WebTexture::UnlockRect(UINT index)
{
    if (index != 0)
        return D3DERR_INVALIDCALL;
    return level.UnlockRect();
}

// The pixels of a texture the device was given: always one of these.
static WebPixels *PixelsOf(IDirect3DBaseTexture9 *texture)
{
    return texture != NULL ? &static_cast<WebTexture *>(texture)->level.pixels : NULL;
}

static WebPixels *PixelsOf(IDirect3DSurface9 *surface)
{
    return surface != NULL ? &static_cast<WebSurface *>(surface)->pixels : NULL;
}

// --- files ----------------------------------------------------------------------------------

// The whole of a file the game names (through its own paths, files.cpp),
// read in pieces on the heap: the stack is small.
bool WebReadFile(const char *path, std::vector<unsigned char> &data)
{
    FILE *input = fopen(path, "rb");
    if (input == NULL)
        return false;
    std::vector<unsigned char> piece(65536);
    size_t count;
    while ((count = fread(piece.data(), 1, piece.size(), input)) > 0)
        data.insert(data.end(), piece.begin(), piece.begin() + count);
    fclose(input);
    return true;
}

// --- shaders --------------------------------------------------------------------------------

// The shaders of the game's effects that are translated to GLSL in webgl.js,
// by the FNV-1a hash of their bytecode, each with the program it runs
// (the note beside it says what it does).
static const struct {
    DWORD hash;
    const char *program;
} s_translations[] = {
    {0xcbb34a63, "Transformed"},                           // every effect's vs_2_0: position and uv as they are
    {0x69362d62, "Terrain.Vertex"},                        // Terrain.fxo, every technique but BlendTiles (vs_2_0)
    {0x2586fcde, "Terrain.BlendVertex"},                   // BlendTiles (vs_2_0): and the second uv
    {0x3a11a985, "Terrain.SolidTiles"},                    // ps_2_0
    {0x9160a939, "Terrain.BlendTiles"},
    {0xb2a2fb27, "Terrain.Selected"},
    {0xecb234b8, "Terrain.DebugLightmap"},
    {0x404d5ff0, "Terrain.Wireframe"},
    {0x0f23fdb7, "Terrain.Attributes"},
    {0x9a9057df, "Water.Vertex"},                          // Water.fxo, Default (vs_2_0)
    {0x7a24ea7a, "Water.Default"},                         // ps_2_0
    {0xeb8e5962, "CopyDirect"},                            // CopyDirect.fxo, RenderScene
    {0xe327014f, "UIOverlay"},                             // UIOverlay.fxo, RenderScene
    {0x46db7b5d, "CombineTerrainSprite.Default"},          // ps_3_0
    {0x19c6b5d2, "CombineTerrainSprite.NoShadowAA"},
    {0x68dd0221, "CombineTerrainSprite.AllVisible"},
    {0x40392cea, "CombineTerrainSprite.DebugAttribute"},
};

// The shader's constant table (CTAB, a comment token at its start): the
// samplers it uses, by name and register.
static void ReadSamplers(const DWORD *tokens, UINT count, std::vector<WebShader::Sampler> &samplers)
{
    for (UINT i = 1; i < count;) {
        DWORD token = tokens[i];
        if ((token & 0xffff) != 0xfffe)     // the comments come first
            return;
        UINT length = token >> 16 & 0x7fff;
        const unsigned char *body = (const unsigned char *)(tokens + i + 1);
        UINT size = length * 4;
        if (size >= 28 + 4 && memcmp(body, "CTAB", 4) == 0) {
            const unsigned char *table = body + 4;
            DWORD constants, info;
            memcpy(&constants, table + 12, 4);
            memcpy(&info, table + 16, 4);
            for (DWORD c = 0; c < constants && info + 20 * (c + 1) <= size - 4; c++) {
                DWORD name;
                WORD registerSet, reg;
                memcpy(&name, table + info + 20 * c, 4);
                memcpy(&registerSet, table + info + 20 * c + 4, 2);
                memcpy(&reg, table + info + 20 * c + 6, 2);
                if (registerSet == 3 && name < size - 4)    // D3DXRS_SAMPLER
                    samplers.push_back({std::string((const char *)table + name), reg});
            }
        }
        i += 1 + length;
    }
}

static DWORD Fnv1a(const unsigned char *data, UINT size)
{
    DWORD hash = 0x811c9dc5;
    for (UINT i = 0; i < size; i++)
        hash = (hash ^ data[i]) * 0x01000193;
    return hash;
}

WebShader::WebShader(const DWORD *bytecode, UINT size)
    : pixel((bytecode[0] >> 16) == 0xffff), hash(Fnv1a((const unsigned char *)bytecode, size)), program(NULL)
{
    for (const auto &translation : s_translations)
        if (translation.hash == hash)
            program = translation.program;
    ReadSamplers(bytecode, size / 4, samplers);
}

WebShader::WebShader(bool isPixel, DWORD bytecodeHash, const std::vector<Sampler> &registers)
    : pixel(isPixel), hash(bytecodeHash), program(NULL), samplers(registers)
{
    for (const auto &translation : s_translations)
        if (translation.hash == hash)
            program = translation.program;
}

// --- the vertex buffers and declarations ---------------------------------------------------

// The bytes of a vertex or index buffer, in memory, and their copy in a
// WebGL buffer for the draws a vertex shader transforms: written again when
// the memory was locked for writing since.
struct WebBufferBytes {
    explicit WebBufferBytes(UINT length)
        : bytes(length, 0), buffer(0), generation(0), memoryNewer(true), rangeNewer(true), highest(0)
    {
    }
    ~WebBufferBytes()
    {
        if (buffer != 0 && generation == s_generation)
            WebGLDeleteBuffer(buffer);
    }

    HRESULT Lock(UINT offset, UINT size, void **data, DWORD flags)
    {
        if (size == 0 && offset <= bytes.size())
            size = (UINT)bytes.size() - offset;     // 0: the rest of the buffer, as Direct3D takes it
        if (offset > bytes.size() || size > bytes.size() - offset) {
            *data = NULL;
            return D3DERR_INVALIDCALL;
        }
        *data = bytes.data() + offset;
        if (!(flags & D3DLOCK_READONLY))
            memoryNewer = rangeNewer = true;
        return D3D_OK;
    }

    // The highest index an index buffer holds, all of it scanned again only
    // after a lock for writing.
    unsigned int Highest(bool index32)
    {
        if (rangeNewer) {
            highest = 0;
            if (index32) {
                for (size_t i = 0; i + 4 <= bytes.size(); i += 4) {
                    unsigned int index;
                    memcpy(&index, bytes.data() + i, 4);
                    highest = std::max(highest, index);
                }
            }
            else {
                for (size_t i = 0; i + 2 <= bytes.size(); i += 2)
                    highest = std::max(highest, (unsigned int)(bytes[i] | bytes[i + 1] << 8));
            }
            rangeNewer = false;
        }
        return highest;
    }

    // The WebGL buffer, up to date; 0 without WebGL.
    int ToBuffer(bool indices)
    {
        if (s_generation == 0)
            return 0;
        if (buffer == 0 || generation != s_generation) {
            buffer = WebGLCreateBuffer();
            generation = s_generation;
            memoryNewer = true;
        }
        if (memoryNewer) {
            WebGLBufferData(buffer, indices, bytes.data(), (int)bytes.size());
            memoryNewer = false;
        }
        return buffer;
    }

    std::vector<unsigned char> bytes;
    int buffer;             // webgl.js's buffer, 0 for none yet
    int generation;         // of the WebGL context it was made in
    bool memoryNewer;
    bool rangeNewer;        // Highest's scan is out of date
    unsigned int highest;
};

class WebVertexBuffer : public WebUnknown<IDirect3DVertexBuffer9> {
public:
    explicit WebVertexBuffer(UINT length) : data(length) {}

    HRESULT WINAPI Lock(UINT offset, UINT size, void **bytes, DWORD flags) override
    {
        return data.Lock(offset, size, bytes, flags);
    }
    HRESULT WINAPI Unlock() override { return D3D_OK; }

    WebBufferBytes data;
};

// An index buffer: its bytes, kept as the vertex buffer's.
class WebIndexBuffer : public WebUnknown<IDirect3DIndexBuffer9> {
public:
    WebIndexBuffer(UINT length, D3DFORMAT format) : data(length), format(format) {}

    HRESULT WINAPI Lock(UINT offset, UINT size, void **bytes, DWORD flags) override
    {
        return data.Lock(offset, size, bytes, flags);
    }
    HRESULT WINAPI Unlock() override { return D3D_OK; }

    WebBufferBytes data;
    D3DFORMAT format;
};

// The layout of a vertex. The device draws transformed vertices (a
// POSITIONT of four floats: x and y in pixels, z, 1/w), with a texture
// coordinate of two floats; or vertices a vertex shader transforms (a
// POSITION of three or four floats, a normal of three, two texture
// coordinates of two: the terrain's).
class WebVertexDeclaration : public WebUnknown<IDirect3DVertexDeclaration9> {
public:
    explicit WebVertexDeclaration(const D3DVERTEXELEMENT9 *elements)
        : position(-1), texcoord(-1), untransformed(-1), untransformedSize(0), normal(-1), texcoord1(-1)
    {
        for (const D3DVERTEXELEMENT9 *element = elements; element->Stream != 0xff; element++) {
            if (element->Stream != 0)
                continue;
            if (element->Usage == D3DDECLUSAGE_POSITIONT && element->Type == D3DDECLTYPE_FLOAT4)
                position = element->Offset;
            else if (element->Usage == D3DDECLUSAGE_POSITION && element->UsageIndex == 0
                     && (element->Type == D3DDECLTYPE_FLOAT3 || element->Type == D3DDECLTYPE_FLOAT4)) {
                untransformed = element->Offset;
                untransformedSize = element->Type == D3DDECLTYPE_FLOAT3 ? 3 : 4;
            }
            else if (element->Usage == D3DDECLUSAGE_NORMAL && element->UsageIndex == 0
                     && element->Type == D3DDECLTYPE_FLOAT3)
                normal = element->Offset;
            else if (element->Usage == D3DDECLUSAGE_TEXCOORD && element->UsageIndex == 0
                     && element->Type == D3DDECLTYPE_FLOAT2)
                texcoord = element->Offset;
            else if (element->Usage == D3DDECLUSAGE_TEXCOORD && element->UsageIndex == 1
                     && element->Type == D3DDECLTYPE_FLOAT2)
                texcoord1 = element->Offset;
        }
    }

    int position;           // the offset of the transformed position, -1 for none
    int texcoord;           // of the first texture coordinate, -1 for none
    int untransformed;      // of the position a vertex shader transforms, -1 for none
    int untransformedSize;  // its floats: 3 or 4
    int normal;             // of the normal, -1 for none
    int texcoord1;          // of the second texture coordinate, -1 for none
};

// --- the device -------------------------------------------------------------------------------

WebDeviceState::WebDeviceState() : vertexShader(NULL), pixelShader(NULL)
{
    // Direct3D's defaults: no blending, no alpha test, every channel written.
    memset(renderStates, 0, sizeof renderStates);
    renderStates[D3DRS_FILLMODE] = 3;                    // D3DFILL_SOLID
    renderStates[D3DRS_ZWRITEENABLE] = TRUE;
    renderStates[D3DRS_SRCBLEND] = D3DBLEND_ONE;
    renderStates[D3DRS_DESTBLEND] = D3DBLEND_ZERO;
    renderStates[D3DRS_CULLMODE] = D3DCULL_CCW;
    renderStates[D3DRS_ZFUNC] = D3DCMP_LESSEQUAL;
    renderStates[D3DRS_ALPHAFUNC] = D3DCMP_ALWAYS;
    renderStates[D3DRS_COLORWRITEENABLE] = 0xf;
    renderStates[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
    renderStates[D3DRS_SRCBLENDALPHA] = D3DBLEND_ONE;
    renderStates[D3DRS_DESTBLENDALPHA] = D3DBLEND_ZERO;
    renderStates[D3DRS_BLENDOPALPHA] = D3DBLENDOP_ADD;
    for (int sampler = 0; sampler < 16; sampler++) {
        memset(samplerStates[sampler], 0, sizeof samplerStates[sampler]);
        samplerStates[sampler][D3DSAMP_ADDRESSU] = D3DTADDRESS_WRAP;
        samplerStates[sampler][D3DSAMP_ADDRESSV] = D3DTADDRESS_WRAP;
        samplerStates[sampler][D3DSAMP_ADDRESSW] = D3DTADDRESS_WRAP;
        samplerStates[sampler][D3DSAMP_MAGFILTER] = D3DTEXF_POINT;
        samplerStates[sampler][D3DSAMP_MINFILTER] = D3DTEXF_POINT;
        samplerStates[sampler][D3DSAMP_MIPFILTER] = D3DTEXF_NONE;
        samplerStates[sampler][D3DSAMP_MAXANISOTROPY] = 1;
    }
}

// The back buffer, one, as the draw system asks for.
class WebSwapChain : public WebUnknown<IDirect3DSwapChain9> {
public:
    WebSwapChain(UINT width, UINT height) : back(NULL) { Resize(width, height); }
    ~WebSwapChain() { back->Release(); }

    HRESULT WINAPI GetBackBuffer(UINT index, D3DBACKBUFFER_TYPE, IDirect3DSurface9 **surface) override
    {
        if (index != 0) {
            *surface = NULL;
            return D3DERR_INVALIDCALL;
        }
        back->AddRef();
        *surface = back;
        return D3D_OK;
    }

    void Resize(UINT width, UINT height)
    {
        if (back != NULL)
            back->Release();
        back = new WebSurface(width, height, D3DFMT_A8R8G8B8, D3DUSAGE_RENDERTARGET, D3DPOOL_DEFAULT, NULL);
    }

    WebSurface *back;
};

class WebDevice : public WebUnknown<IDirect3DDevice9> {
public:
    explicit WebDevice(D3DPRESENT_PARAMETERS *parameters);
    ~WebDevice();

    HRESULT WINAPI TestCooperativeLevel() override;
    HRESULT WINAPI GetDeviceCaps(D3DCAPS9 *caps) override;
    HRESULT WINAPI SetCursorProperties(UINT x, UINT y, IDirect3DSurface9 *bitmap) override;
    BOOL WINAPI ShowCursor(BOOL show) override;
    HRESULT WINAPI GetSwapChain(UINT index, IDirect3DSwapChain9 **swapChain) override;
    HRESULT WINAPI Reset(D3DPRESENT_PARAMETERS *parameters) override;
    HRESULT WINAPI Present(const RECT *, const RECT *, HWND, const void *) override;
    HRESULT WINAPI CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool,
                                 IDirect3DTexture9 **texture, HANDLE *) override;
    HRESULT WINAPI CreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool,
                                      IDirect3DVertexBuffer9 **buffer, HANDLE *) override;
    HRESULT WINAPI CreateIndexBuffer(UINT length, DWORD usage, D3DFORMAT format, D3DPOOL pool,
                                     IDirect3DIndexBuffer9 **buffer, HANDLE *) override;
    HRESULT WINAPI CreateRenderTarget(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE, DWORD,
                                      BOOL lockable, IDirect3DSurface9 **surface, HANDLE *) override;
    HRESULT WINAPI UpdateSurface(IDirect3DSurface9 *source, const RECT *sourceRect, IDirect3DSurface9 *destination,
                                 const POINT *point) override;
    HRESULT WINAPI ColorFill(IDirect3DSurface9 *surface, const RECT *rect, D3DCOLOR color) override;
    HRESULT WINAPI CreateOffscreenPlainSurface(UINT width, UINT height, D3DFORMAT format, D3DPOOL pool,
                                               IDirect3DSurface9 **surface, HANDLE *) override;
    HRESULT WINAPI SetRenderTarget(DWORD index, IDirect3DSurface9 *surface) override;
    HRESULT WINAPI BeginScene() override { return D3D_OK; }
    HRESULT WINAPI EndScene() override { return D3D_OK; }
    HRESULT WINAPI Clear(DWORD count, const void *rects, DWORD flags, D3DCOLOR color, float, DWORD) override;
    HRESULT WINAPI SetViewport(const D3DVIEWPORT9 *viewport) override;
    HRESULT WINAPI DrawPrimitive(D3DPRIMITIVETYPE type, UINT start, UINT primitives) override;
    HRESULT WINAPI DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT baseVertex, UINT minVertex, UINT vertices,
                                        UINT startIndex, UINT primitives) override;
    HRESULT WINAPI CreateVertexDeclaration(const D3DVERTEXELEMENT9 *elements,
                                           IDirect3DVertexDeclaration9 **declaration) override;
    HRESULT WINAPI SetVertexDeclaration(IDirect3DVertexDeclaration9 *declaration) override;
    HRESULT WINAPI SetStreamSource(UINT stream, IDirect3DVertexBuffer9 *buffer, UINT offset, UINT stride) override;
    HRESULT WINAPI SetIndices(IDirect3DIndexBuffer9 *indices) override;

    // The size of the back buffer: as asked, or the window's when 0.
    void SetParameters(const D3DPRESENT_PARAMETERS &parameters);

    WebDeviceState state;

private:
    // The pass's pixel shader's program (with its vertex shader's for a
    // mesh), samplers, constants, blending and alpha test, ready for a draw
    // into the render target; false when it cannot be drawn.
    bool SetUpDraw(const std::string &program);
    // A draw of vertices the vertex shader transforms: of `count` indices
    // from `first` (indexed) or of `count` vertices from `first`.
    HRESULT DrawMesh(D3DPRIMITIVETYPE type, bool indexed, INT baseVertex, UINT first, UINT count);

    D3DPRESENT_PARAMETERS m_parameters;
    WebSwapChain *m_swapChain;
    WebRef<IDirect3DSurface9> m_renderTarget;
    WebRef<IDirect3DVertexDeclaration9> m_declaration;
    WebRef<IDirect3DVertexBuffer9> m_stream;
    WebRef<IDirect3DIndexBuffer9> m_indices;
    D3DVIEWPORT9 m_viewport;
    UINT m_streamOffset;
    UINT m_streamStride;
    BOOL m_cursorShown;
};

WebDevice::WebDevice(D3DPRESENT_PARAMETERS *parameters)
    : m_swapChain(NULL), m_streamOffset(0), m_streamStride(0), m_viewport(), m_cursorShown(FALSE)
{
    SetParameters(*parameters);
    *parameters = m_parameters;
    m_swapChain = new WebSwapChain(m_parameters.BackBufferWidth, m_parameters.BackBufferHeight);
    m_renderTarget = m_swapChain->back;
}

WebDevice::~WebDevice()
{
    m_renderTarget = NULL;
    m_swapChain->Release();
}

void WebDevice::SetParameters(const D3DPRESENT_PARAMETERS &parameters)
{
    m_parameters = parameters;
    if (m_parameters.BackBufferWidth == 0 || m_parameters.BackBufferHeight == 0) {
        RECT client = {0, 0, 0, 0};
        GetClientRect(m_parameters.hDeviceWindow, &client);
        if (m_parameters.BackBufferWidth == 0)
            m_parameters.BackBufferWidth = std::max<LONG>(client.right, 1);
        if (m_parameters.BackBufferHeight == 0)
            m_parameters.BackBufferHeight = std::max<LONG>(client.bottom, 1);
    }
    if (m_parameters.BackBufferFormat == D3DFMT_UNKNOWN)
        m_parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
    if (m_parameters.BackBufferCount == 0)
        m_parameters.BackBufferCount = 1;
}

// The page can take the WebGL context away (the GPU reset, too many
// contexts): the device is lost until the page gives it back, then it wants
// a Reset, as Direct3D's does when the screen changes.
HRESULT WINAPI WebDevice::TestCooperativeLevel()
{
    if (s_generation == 0)
        return D3D_OK;
    switch (WebGLStatus()) {
    case 1:
        return D3DERR_DEVICELOST;
    case 2:
        return D3DERR_DEVICENOTRESET;
    }
    return D3D_OK;
}

// What a Direct3D 9 card with shader model 3 reports, as much as the draw
// system checks (transformed vertices, 32-bit indices) and reads (dynamic
// textures).
HRESULT WINAPI WebDevice::GetDeviceCaps(D3DCAPS9 *caps)
{
    memset(caps, 0, sizeof *caps);
    caps->DeviceType = D3DDEVTYPE_HAL;
    caps->AdapterOrdinal = D3DADAPTER_DEFAULT;
    caps->Caps2 = D3DCAPS2_DYNAMICTEXTURES;
    caps->PresentationIntervals = D3DPRESENT_INTERVAL_ONE | D3DPRESENT_INTERVAL_IMMEDIATE;
    caps->CursorCaps = D3DCURSORCAPS_COLOR;
    caps->DevCaps = D3DDEVCAPS_EXECUTESYSTEMMEMORY | D3DDEVCAPS_TLVERTEXSYSTEMMEMORY | D3DDEVCAPS_TEXTUREVIDEOMEMORY
                    | D3DDEVCAPS_DRAWPRIMTLVERTEX | D3DDEVCAPS_HWTRANSFORMANDLIGHT | D3DDEVCAPS_HWRASTERIZATION;
    caps->PrimitiveMiscCaps = D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_BLENDOP | D3DPMISCCAPS_SEPARATEALPHABLEND;
    caps->TextureCaps = D3DPTEXTURECAPS_ALPHA;
    caps->MaxTextureWidth = 4096;
    caps->MaxTextureHeight = 4096;
    caps->MaxTextureRepeat = 8192;
    caps->MaxTextureAspectRatio = 4096;
    caps->MaxAnisotropy = 1;
    caps->MaxVertexW = 1e10f;
    caps->MaxTextureBlendStages = 8;
    caps->MaxSimultaneousTextures = 8;
    caps->MaxPointSize = 1.0f;
    caps->MaxPrimitiveCount = 0xffffff;
    caps->MaxVertexIndex = 0xffffff;
    caps->MaxStreams = 16;
    caps->MaxStreamStride = 255;
    caps->VertexShaderVersion = D3DVS_VERSION(3, 0);
    caps->MaxVertexShaderConst = 256;
    caps->PixelShaderVersion = D3DPS_VERSION(3, 0);
    caps->PixelShader1xMaxValue = 65504.0f;
    caps->NumberOfAdaptersInGroup = 1;
    caps->NumSimultaneousRTs = 1;
    caps->MaxVShaderInstructionsExecuted = 65535;
    caps->MaxPShaderInstructionsExecuted = 65535;
    caps->MaxVertexShader30InstructionSlots = 512;
    caps->MaxPixelShader30InstructionSlots = 512;
    return D3D_OK;
}

// The mouse pointer the device draws: the page's cursor, made from the
// surface's picture (32-bit, its alpha the transparency).
HRESULT WINAPI WebDevice::SetCursorProperties(UINT x, UINT y, IDirect3DSurface9 *bitmap)
{
    WebPixels *pixels = PixelsOf(bitmap);
    if (pixels == NULL || pixels->format != D3DFMT_A8R8G8B8 || x >= pixels->width || y >= pixels->height)
        return D3DERR_INVALIDCALL;
    pixels->ToMemory();
    WebCursorImage(pixels->bits.data(), pixels->width, pixels->height, pixels->pitch, x, y);
    return D3D_OK;
}

BOOL WINAPI WebDevice::ShowCursor(BOOL show)
{
    BOOL shown = m_cursorShown;
    m_cursorShown = show;
    WebCursorShow(show);
    return shown;
}

HRESULT WINAPI WebDevice::GetSwapChain(UINT index, IDirect3DSwapChain9 **swapChain)
{
    if (index != 0) {
        *swapChain = NULL;
        return D3DERR_INVALIDCALL;
    }
    m_swapChain->AddRef();
    *swapChain = m_swapChain;
    return D3D_OK;
}

// A new back buffer of the size asked for; the device's states back to
// their defaults. After a lost context, a new one: the textures are made
// again from their memory as they are next drawn with.
HRESULT WINAPI WebDevice::Reset(D3DPRESENT_PARAMETERS *parameters)
{
    if (s_generation != 0) {
        int status = WebGLStatus();
        if (status == 1)
            return D3DERR_DEVICELOST;
        if (status == 2)
            s_generation = WebGLRestart();
    }
    SetParameters(*parameters);
    *parameters = m_parameters;
    m_swapChain->Resize(m_parameters.BackBufferWidth, m_parameters.BackBufferHeight);
    m_renderTarget = m_swapChain->back;
    m_declaration = NULL;
    m_stream = NULL;
    m_indices = NULL;
    state = WebDeviceState();
    return D3D_OK;
}

// Shows the back buffer on the canvas, stretched to the canvas's size as
// Direct3D stretches it to the window's. It does not wait for the screen:
// the page shows the canvas when the game next yields (window.cpp).
HRESULT WINAPI WebDevice::Present(const RECT *, const RECT *, HWND, const void *)
{
    if (s_generation != 0 && WebGLStatus() == 1)
        return D3DERR_DEVICELOST;
    WebPixels &back = m_swapChain->back->pixels;
    if (back.ToTexture())
        WebGLPresent(back.texture, back.width, back.height);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format,
                                        D3DPOOL pool, IDirect3DTexture9 **texture, HANDLE *)
{
    *texture = NULL;
    if (width == 0 || height == 0 || !Supported(format))
        return D3DERR_INVALIDCALL;
    if (levels != 1 && (width > 1 || height > 1))
        DeferredOnce("textures with mipmaps (one level is made)");
    *texture = new WebTexture(width, height, format, usage, pool);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateVertexBuffer(UINT length, DWORD, DWORD, D3DPOOL, IDirect3DVertexBuffer9 **buffer,
                                             HANDLE *)
{
    *buffer = new WebVertexBuffer(length);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateIndexBuffer(UINT length, DWORD, D3DFORMAT format, D3DPOOL,
                                            IDirect3DIndexBuffer9 **buffer, HANDLE *)
{
    if (format != D3DFMT_INDEX16 && format != D3DFMT_INDEX32) {
        *buffer = NULL;
        return D3DERR_INVALIDCALL;
    }
    *buffer = new WebIndexBuffer(length, format);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateRenderTarget(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE, DWORD,
                                             BOOL, IDirect3DSurface9 **surface, HANDLE *)
{
    *surface = NULL;
    if (width == 0 || height == 0 || format == D3DFMT_A8 || !Supported(format))
        return D3DERR_INVALIDCALL;
    *surface = new WebSurface(width, height, format, D3DUSAGE_RENDERTARGET, D3DPOOL_DEFAULT, NULL);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateOffscreenPlainSurface(UINT width, UINT height, D3DFORMAT format, D3DPOOL pool,
                                                      IDirect3DSurface9 **surface, HANDLE *)
{
    *surface = NULL;
    if (width == 0 || height == 0 || !Supported(format))
        return D3DERR_INVALIDCALL;
    *surface = new WebSurface(width, height, format, 0, pool, NULL);
    return D3D_OK;
}

// Copies a rectangle of a surface in system memory into one in the
// device's: straight into its texture when that is as new as its memory,
// into its memory otherwise.
HRESULT WINAPI WebDevice::UpdateSurface(IDirect3DSurface9 *source, const RECT *sourceRect,
                                        IDirect3DSurface9 *destination, const POINT *point)
{
    WebPixels *from = PixelsOf(source);
    WebPixels *to = PixelsOf(destination);
    if (from == NULL || to == NULL || from->format != to->format)
        return D3DERR_INVALIDCALL;
    RECT rect = {0, 0, (LONG)from->width, (LONG)from->height};
    if (sourceRect != NULL)
        rect = *sourceRect;
    POINT at = {0, 0};
    if (point != NULL)
        at = *point;
    if (rect.left < 0 || rect.top < 0 || rect.right > (LONG)from->width || rect.bottom > (LONG)from->height
        || rect.left >= rect.right || rect.top >= rect.bottom || at.x < 0 || at.y < 0
        || at.x + rect.right - rect.left > (LONG)to->width || at.y + rect.bottom - rect.top > (LONG)to->height)
        return D3DERR_INVALIDCALL;
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    from->ToMemory();
    const unsigned char *bits = from->bits.data() + rect.top * from->pitch + rect.left * from->bytesPerPixel;
    if (to->texture != 0 && to->generation == s_generation && s_generation != 0 && !to->memoryNewer) {
        WebGLUpload(to->texture, at.x, at.y, width, height, to->format == D3DFMT_A8, bits, from->pitch);
        to->textureNewer = true;
        return D3D_OK;
    }
    to->ToMemory();
    for (int y = 0; y < height; y++)
        memcpy(to->bits.data() + (at.y + y) * to->pitch + at.x * to->bytesPerPixel, bits + y * from->pitch,
               width * from->bytesPerPixel);
    to->memoryNewer = true;
    return D3D_OK;
}

HRESULT WINAPI WebDevice::ColorFill(IDirect3DSurface9 *surface, const RECT *rect, D3DCOLOR color)
{
    WebPixels *pixels = PixelsOf(surface);
    if (pixels == NULL)
        return D3DERR_INVALIDCALL;
    pixels->Fill(rect, color);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::SetRenderTarget(DWORD index, IDirect3DSurface9 *surface)
{
    if (index != 0) {
        DeferredOnce("more than one render target");
        return D3DERR_INVALIDCALL;
    }
    WebPixels *pixels = PixelsOf(surface);
    if (pixels == NULL || !(pixels->usage & D3DUSAGE_RENDERTARGET))
        return D3DERR_INVALIDCALL;
    m_renderTarget = surface;
    // As Direct3D does: the viewport becomes the whole of the new target.
    m_viewport.X = 0;
    m_viewport.Y = 0;
    m_viewport.Width = pixels->width;
    m_viewport.Height = pixels->height;
    m_viewport.MinZ = 0.0f;
    m_viewport.MaxZ = 1.0f;
    return D3D_OK;
}

// Only the colour: the device has no depth or stencil buffer (the draw
// system asks for none).
HRESULT WINAPI WebDevice::Clear(DWORD count, const void *rects, DWORD flags, D3DCOLOR color, float, DWORD)
{
    if (!(flags & D3DCLEAR_TARGET))
        return D3D_OK;
    WebPixels *target = PixelsOf(m_renderTarget.get());
    if (rects == NULL || count == 0)
        target->Fill(NULL, color);
    for (DWORD i = 0; rects != NULL && i < count; i++)
        target->Fill(static_cast<const RECT *>(rects) + i, color);   // D3DRECT: x1, y1, x2, y2
    return D3D_OK;
}

static UINT VertexCount(D3DPRIMITIVETYPE type, UINT primitives)
{
    switch (type) {
    case D3DPT_POINTLIST:
        return primitives;
    case D3DPT_LINELIST:
        return primitives * 2;
    case D3DPT_LINESTRIP:
        return primitives + 1;
    case D3DPT_TRIANGLELIST:
        return primitives * 3;
    case D3DPT_TRIANGLESTRIP:
    case D3DPT_TRIANGLEFAN:
        return primitives + 2;
    default:
        return 0;
    }
}

// Reports a shader the pass set that has no translation to GLSL yet, once.
static void Untranslated(const WebShader *shader)
{
    char text[112];
    snprintf(text, sizeof text, "a %s shader not translated to GLSL yet (bytecode hash 0x%08x)",
             shader->pixel ? "pixel" : "vertex", (unsigned int)shader->hash);
    DeferredOnce(text);
}

bool WebDevice::SetUpDraw(const std::string &program)
{
    WebPixels *target = PixelsOf(m_renderTarget.get());
    if (!target->ToTexture() || !WebGLUseProgram(program.c_str()))
        return false;
    for (const WebShader::Sampler &sampler : state.pixelShader->samplers) {
        if (sampler.reg >= 16)
            continue;
        WebPixels *pixels = PixelsOf(state.textures[sampler.reg].get());
        int texture = pixels != NULL && pixels->ToTexture() ? pixels->texture : 0;
        const DWORD *states = state.samplerStates[sampler.reg];
        WebGLSampler(sampler.name.c_str(), sampler.reg, texture, states[D3DSAMP_MINFILTER],
                     states[D3DSAMP_MAGFILTER], states[D3DSAMP_ADDRESSU], states[D3DSAMP_ADDRESSV]);
    }
    for (const WebConstant &constant : state.constants)
        WebGLConstant(constant.name.c_str(), constant.value, constant.count);
    const DWORD *rs = state.renderStates;
    WebGLBlend(rs[D3DRS_ALPHABLENDENABLE], rs[D3DRS_SRCBLEND], rs[D3DRS_DESTBLEND], rs[D3DRS_BLENDOP],
               rs[D3DRS_SEPARATEALPHABLENDENABLE], rs[D3DRS_SRCBLENDALPHA], rs[D3DRS_DESTBLENDALPHA],
               rs[D3DRS_BLENDOPALPHA], rs[D3DRS_COLORWRITEENABLE]);
    WebGLAlphaTest(rs[D3DRS_ALPHATESTENABLE], rs[D3DRS_ALPHAFUNC], rs[D3DRS_ALPHAREF] & 0xff);
    return true;
}

// One draw, with what the effect's pass set: its pixel shader's translation,
// the textures and sampler states of its samplers, the constants, the
// blending and the alpha test; into the render target. Transformed vertices
// are drawn as they are (their vertex shader is not run, as in Direct3D);
// the others go through the vertex shader's translation (DrawMesh).
HRESULT WINAPI WebDevice::DrawPrimitive(D3DPRIMITIVETYPE type, UINT start, UINT primitives)
{
    WebVertexDeclaration *declaration = static_cast<WebVertexDeclaration *>(m_declaration.get());
    WebVertexBuffer *stream = static_cast<WebVertexBuffer *>(m_stream.get());
    UINT count = VertexCount(type, primitives);
    if (declaration == NULL || stream == NULL || count == 0)
        return D3DERR_INVALIDCALL;
    if ((m_streamOffset + (start + count) * m_streamStride) > stream->data.bytes.size())
        return D3DERR_INVALIDCALL;
    if (declaration->position < 0)
        return DrawMesh(type, false, 0, start, count);
    WebShader *shader = state.pixelShader;
    if (shader == NULL) {
        DeferredOnce("drawing without a pixel shader (fixed-function texture stages)");
        return D3D_OK;
    }
    if (shader->program == NULL) {
        Untranslated(shader);
        return D3D_OK;
    }
    if (!SetUpDraw(shader->program))
        return D3D_OK;
    WebPixels *target = PixelsOf(m_renderTarget.get());
    // The vertices as x, y, z, 1/w, u, v.
    std::vector<float> vertices(count * 6, 0.0f);
    const unsigned char *data = stream->data.bytes.data() + m_streamOffset + start * m_streamStride;
    for (UINT i = 0; i < count; i++, data += m_streamStride) {
        memcpy(&vertices[i * 6], data + declaration->position, 16);
        if (declaration->texcoord >= 0)
            memcpy(&vertices[i * 6 + 4], data + declaration->texcoord, 8);
    }
    WebGLDraw(target->texture, target->width, target->height, type, vertices.data(), count,
              state.renderStates[D3DRS_CULLMODE]);
    target->textureNewer = true;
    return D3D_OK;
}

// The viewport: where the draws a vertex shader transforms go in the render
// target (SetRenderTarget makes it the whole target).
HRESULT WINAPI WebDevice::SetViewport(const D3DVIEWPORT9 *viewport)
{
    if (viewport == NULL)
        return D3DERR_INVALIDCALL;
    m_viewport = *viewport;
    return D3D_OK;
}

// Indexed draws come from the terrain's mesh (terrainrenderer.cpp), whose
// vertices its effects' vertex shaders transform.
HRESULT WINAPI WebDevice::DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT baseVertex, UINT, UINT, UINT startIndex,
                                               UINT primitives)
{
    WebIndexBuffer *indices = static_cast<WebIndexBuffer *>(m_indices.get());
    UINT count = VertexCount(type, primitives);
    if (m_declaration.get() == NULL || m_stream.get() == NULL || indices == NULL || count == 0)
        return D3DERR_INVALIDCALL;
    UINT size = indices->format == D3DFMT_INDEX32 ? 4 : 2;
    if ((startIndex + count) * size > indices->data.bytes.size())
        return D3DERR_INVALIDCALL;
    return DrawMesh(type, true, baseVertex, startIndex, count);
}

// The vertices from the stream (the base vertex added to each index), each
// through the vertex shader's translation into the viewport, then the pixel
// shader's: the vertex buffer and index buffer go to WebGL as they are.
HRESULT WebDevice::DrawMesh(D3DPRIMITIVETYPE type, bool indexed, INT baseVertex, UINT first, UINT count)
{
    WebVertexDeclaration *declaration = static_cast<WebVertexDeclaration *>(m_declaration.get());
    WebVertexBuffer *stream = static_cast<WebVertexBuffer *>(m_stream.get());
    WebIndexBuffer *indices = static_cast<WebIndexBuffer *>(m_indices.get());
    if (declaration->untransformed < 0) {
        DeferredOnce("drawing vertices without a position");
        return D3D_OK;
    }
    if (state.vertexShader == NULL || state.pixelShader == NULL) {
        DeferredOnce("drawing vertices without shaders (fixed-function transform and texture stages)");
        return D3D_OK;
    }
    if (state.vertexShader->program == NULL || state.pixelShader->program == NULL) {
        Untranslated(state.vertexShader->program == NULL ? state.vertexShader : state.pixelShader);
        return D3D_OK;
    }
    if (s_generation == 0)
        return D3D_OK;
    if (!SetUpDraw(std::string(state.vertexShader->program) + "+" + state.pixelShader->program))
        return D3D_OK;
    int vertices = stream->data.ToBuffer(false);
    int indexBuffer = indexed ? indices->data.ToBuffer(true) : 0;
    if (vertices == 0 || (indexed && indexBuffer == 0))
        return D3D_OK;
    // The stream's offset and the base vertex move where the vertices start.
    int offset = (int)m_streamOffset + (indexed ? baseVertex * (int)m_streamStride : 0);
    auto at = [offset](int element) { return element >= 0 ? element + offset : -1; };
    bool index32 = indexed && indices->format == D3DFMT_INDEX32;
    if (indexed) {
        // Indices past the vertex buffer: WebGL refuses the whole draw
        // ("Vertex buffer is not big enough"), where Direct3D draws it and
        // a vertex out of the buffer reads as zeros. The terrain's selection
        // frame asks for one with no frame chosen (view.cpp's g_viewFrame
        // all -1: one tile at -1, -1, every index below the buffer), every
        // frame. A triangle whose vertices all read as zeros has no area and
        // draws nothing, so those triangles are left out; the rest are drawn
        // through an index buffer of their own.
        long long end = 0;      // the bytes a vertex's attributes reach
        if (declaration->untransformed >= 0)
            end = std::max(end, (long long)declaration->untransformed + declaration->untransformedSize * 4);
        if (declaration->texcoord >= 0)
            end = std::max(end, (long long)declaration->texcoord + 8);
        if (declaration->normal >= 0)
            end = std::max(end, (long long)declaration->normal + 12);
        if (declaration->texcoord1 >= 0)
            end = std::max(end, (long long)declaration->texcoord1 + 8);
        long long size = (long long)stream->data.bytes.size();
        auto inside = [&](unsigned int index) {
            long long at = offset + (long long)index * m_streamStride;
            return at >= 0 && at + end <= size;
        };
        if (offset < 0 || !inside(indices->data.Highest(index32))) {
            const unsigned char *bytes = indices->data.bytes.data();
            auto indexAt = [&](UINT i) {
                if (!index32)
                    return (unsigned int)(bytes[i * 2] | bytes[i * 2 + 1] << 8);
                unsigned int index;
                memcpy(&index, bytes + i * 4, 4);
                return index;
            };
            if (type != D3DPT_TRIANGLELIST) {
                DeferredOnce("indices past the vertex buffer in a draw other than a triangle list");
                return D3D_OK;
            }
            std::vector<unsigned int> kept;
            for (UINT i = first; i + 3 <= first + count; i += 3) {
                unsigned int a = indexAt(i), b = indexAt(i + 1), c = indexAt(i + 2);
                bool inA = inside(a), inB = inside(b), inC = inside(c);
                if (inA && inB && inC) {
                    kept.push_back(a);
                    kept.push_back(b);
                    kept.push_back(c);
                }
                else if (inA || inB || inC)
                    DeferredOnce("a triangle with some of its vertices past the vertex buffer (left out: Direct3D "
                                 "draws it to the origin)");
            }
            if (kept.empty())
                return D3D_OK;
            static int s_keptBuffer = 0, s_keptGeneration = 0;
            if (s_keptBuffer == 0 || s_keptGeneration != s_generation) {
                s_keptBuffer = WebGLCreateBuffer();
                s_keptGeneration = s_generation;
            }
            WebGLBufferData(s_keptBuffer, 1, kept.data(), (int)(kept.size() * 4));
            indexBuffer = s_keptBuffer;
            index32 = true;
            first = 0;
            count = (UINT)kept.size();
        }
    }
    WebPixels *target = PixelsOf(m_renderTarget.get());
    WebGLDrawMesh(target->texture, m_viewport.X, m_viewport.Y, m_viewport.Width, m_viewport.Height, type, vertices,
                  m_streamStride, at(declaration->untransformed), declaration->untransformedSize,
                  at(declaration->texcoord), at(declaration->normal), at(declaration->texcoord1), indexBuffer,
                  index32, first, count, state.renderStates[D3DRS_CULLMODE]);
    target->textureNewer = true;
    return D3D_OK;
}

HRESULT WINAPI WebDevice::CreateVertexDeclaration(const D3DVERTEXELEMENT9 *elements,
                                                  IDirect3DVertexDeclaration9 **declaration)
{
    *declaration = new WebVertexDeclaration(elements);
    return D3D_OK;
}

HRESULT WINAPI WebDevice::SetVertexDeclaration(IDirect3DVertexDeclaration9 *declaration)
{
    m_declaration = declaration;
    return D3D_OK;
}

HRESULT WINAPI WebDevice::SetStreamSource(UINT stream, IDirect3DVertexBuffer9 *buffer, UINT offset, UINT stride)
{
    if (stream != 0) {
        DeferredOnce("vertex streams other than the first");
        return D3DERR_INVALIDCALL;
    }
    m_stream = buffer;
    m_streamOffset = offset;
    m_streamStride = stride;
    return D3D_OK;
}

HRESULT WINAPI WebDevice::SetIndices(IDirect3DIndexBuffer9 *indices)
{
    m_indices = indices;
    return D3D_OK;
}

// What d3dx9effect.cpp sets: d3d9web.h.
WebDevice *WebDeviceOf(IDirect3DDevice9 *device)
{
    return static_cast<WebDevice *>(device);
}

void WebSetRenderState(WebDevice *device, D3DRENDERSTATETYPE state, DWORD value)
{
    if ((unsigned int)state < 256)
        device->state.renderStates[state] = value;
}

void WebSetSamplerState(WebDevice *device, DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value)
{
    if (sampler < 16 && (unsigned int)type < 14)
        device->state.samplerStates[sampler][type] = value;
}

void WebSetTexture(WebDevice *device, DWORD sampler, IDirect3DBaseTexture9 *texture)
{
    if (sampler < 16)
        device->state.textures[sampler] = texture;
}

void WebSetShader(WebDevice *device, WebShader *shader)
{
    if (shader == NULL || shader->pixel)
        device->state.pixelShader = shader;
    if (shader == NULL || !shader->pixel)
        device->state.vertexShader = shader;
}

void WebSetConstants(WebDevice *device, const std::vector<WebConstant> &constants)
{
    device->state.constants = constants;
}

WebDeviceState WebSaveState(WebDevice *device)
{
    return device->state;
}

void WebRestoreState(WebDevice *device, const WebDeviceState &state)
{
    device->state = state;
}

// --- Direct3D -----------------------------------------------------------------------------------

// The display: the screen the game is told of (GetSystemMetrics), 32-bit,
// 60 Hz.
class WebDirect3D : public WebUnknown<IDirect3D9> {
public:
    HRESULT WINAPI GetAdapterDisplayMode(UINT adapter, D3DDISPLAYMODE *mode) override
    {
        if (adapter != D3DADAPTER_DEFAULT)
            return D3DERR_INVALIDCALL;
        mode->Width = GetSystemMetrics(SM_CXSCREEN);
        mode->Height = GetSystemMetrics(SM_CYSCREEN);
        mode->RefreshRate = 60;
        mode->Format = D3DFMT_X8R8G8B8;
        return D3D_OK;
    }
    HRESULT WINAPI CheckDeviceFormat(UINT adapter, D3DDEVTYPE, D3DFORMAT, DWORD usage, D3DRESOURCETYPE type,
                                     D3DFORMAT format) override
    {
        if (adapter != D3DADAPTER_DEFAULT || !Supported(format))
            return D3DERR_NOTAVAILABLE;
        if ((usage & D3DUSAGE_RENDERTARGET) && format == D3DFMT_A8)
            return D3DERR_NOTAVAILABLE;
        if (type != D3DRTYPE_TEXTURE && type != D3DRTYPE_SURFACE)
            return D3DERR_NOTAVAILABLE;
        return D3D_OK;
    }
    // Any kind of vertex processing: the first the draw system asks for.
    // The page's WebGL is started with the first device.
    HRESULT WINAPI CreateDevice(UINT adapter, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *parameters,
                                IDirect3DDevice9 **device) override
    {
        *device = NULL;
        if (adapter != D3DADAPTER_DEFAULT || parameters == NULL)
            return D3DERR_INVALIDCALL;
        if (s_generation == 0 && WebGLStart())
            s_generation = 1;
        if (s_generation == 0)
            Deferred("drawing without WebGL 2 (no canvas): the device draws nothing");
        *device = new WebDevice(parameters);
        return D3D_OK;
    }
};

extern "C" IDirect3D9 *WINAPI Direct3DCreate9(UINT version)
{
    if (version != D3D_SDK_VERSION)
        return NULL;
    return new WebDirect3D();
}

// --- D3DX: a texture from an image file ------------------------------------------------------

// Emscripten's stb_image (-sSTB_IMAGE): PNG, JPEG, BMP, TGA and others,
// decoded at once as Windows' D3DX does.
extern "C" unsigned char *stbi_load_from_memory(const unsigned char *buffer, int length, int *width, int *height,
                                                int *channels, int wanted);
extern "C" void stbi_image_free(void *data);

#define D3DX_DEFAULT_NONPOW2 ((UINT)-2)
#define D3DXERR_INVALIDDATA ((HRESULT)0x88760b59L)

// The kind of an image file, from its first bytes.
static D3DXIMAGE_FILEFORMAT FileFormat(const std::vector<unsigned char> &data)
{
    static const unsigned char png[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    if (data.size() >= 8 && memcmp(data.data(), png, 8) == 0)
        return D3DXIFF_PNG;
    if (data.size() >= 2 && data[0] == 0xff && data[1] == 0xd8)
        return D3DXIFF_JPG;
    if (data.size() >= 2 && data[0] == 'B' && data[1] == 'M')
        return D3DXIFF_BMP;
    if (data.size() >= 4 && memcmp(data.data(), "DDS ", 4) == 0)
        return D3DXIFF_DDS;
    return D3DXIFF_TGA;
}

static UINT PowerOfTwo(UINT value)
{
    UINT power = 1;
    while (power < value)
        power <<= 1;
    return power;
}

// Reads an image file into a new texture of one level. A size of 0 or
// D3DX_DEFAULT is the file's rounded up to a power of two (D3DX_DEFAULT_NONPOW2
// keeps it); the picture goes at the top left of the texture, unscaled (the
// game asks for no filter), the rest of the texture transparent black. The
// colour key, when there is one, becomes transparent black.
extern "C" HRESULT WINAPI D3DXCreateTextureFromFileExA(LPDIRECT3DDEVICE9, LPCSTR file, UINT width, UINT height,
                                                       UINT, DWORD usage, D3DFORMAT format, D3DPOOL pool,
                                                       DWORD filter, DWORD, D3DCOLOR colorKey,
                                                       D3DXIMAGE_INFO *info, PALETTEENTRY *,
                                                       LPDIRECT3DTEXTURE9 *texture)
{
    *texture = NULL;
    std::vector<unsigned char> data;
    if (!WebReadFile(file, data))
        return D3DERR_INVALIDCALL;
    int fileWidth = 0, fileHeight = 0, channels = 0;
    unsigned char *rgba = stbi_load_from_memory(data.data(), (int)data.size(), &fileWidth, &fileHeight, &channels, 4);
    if (rgba == NULL)
        return D3DXERR_INVALIDDATA;
    if (info != NULL) {
        memset(info, 0, sizeof *info);
        info->Width = fileWidth;
        info->Height = fileHeight;
        info->Depth = 1;
        info->MipLevels = 1;
        info->Format = channels == 2 || channels == 4 ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
        info->ResourceType = D3DRTYPE_TEXTURE;
        info->ImageFileFormat = FileFormat(data);
    }
    if (width == 0 || width == D3DX_DEFAULT)
        width = PowerOfTwo(fileWidth);
    else if (width == D3DX_DEFAULT_NONPOW2)
        width = fileWidth;
    if (height == 0 || height == D3DX_DEFAULT)
        height = PowerOfTwo(fileHeight);
    else if (height == D3DX_DEFAULT_NONPOW2)
        height = fileHeight;
    if (format == D3DFMT_UNKNOWN || format == (D3DFORMAT)D3DX_DEFAULT)
        format = D3DFMT_A8R8G8B8;
    // The terrain's blend masks (L8) and the water's normal maps (V8U8) are
    // kept as 32-bit textures: the luminance in red, green and blue (the
    // file's red), the normal's two components in red and green as the file
    // has them (not made signed: the browser's water effect reads them so).
    bool luminance = format == D3DFMT_L8;
    if (format == D3DFMT_L8 || format == D3DFMT_V8U8)
        format = D3DFMT_A8R8G8B8;
    if (format != D3DFMT_A8R8G8B8 && format != D3DFMT_X8R8G8B8) {
        stbi_image_free(rgba);
        DeferredOnce("image files read into textures of formats other than 32-bit");
        return D3DERR_INVALIDCALL;
    }
    if ((filter & 0xff) != D3DX_FILTER_NONE && ((int)width != fileWidth || (int)height != fileHeight))
        DeferredOnce("scaling an image file to its texture (it is copied at its size)");
    WebTexture *made = new WebTexture(width, height, format, usage, pool);
    WebPixels &pixels = made->level.pixels;
    int copyWidth = std::min<int>(fileWidth, width);
    int copyHeight = std::min<int>(fileHeight, height);
    for (int y = 0; y < copyHeight; y++) {
        const unsigned char *from = rgba + (size_t)y * fileWidth * 4;
        unsigned char *to = pixels.bits.data() + y * pixels.pitch;
        for (int x = 0; x < copyWidth; x++, from += 4, to += 4) {
            D3DCOLOR color = (D3DCOLOR)from[3] << 24 | (D3DCOLOR)from[0] << 16 | (D3DCOLOR)from[1] << 8 | from[2];
            if (luminance)
                color = 0xff000000 | (D3DCOLOR)from[0] << 16 | (D3DCOLOR)from[0] << 8 | from[0];
            if (colorKey != 0 && color == colorKey)
                color = 0;
            memcpy(to, &color, 4);
        }
    }
    stbi_image_free(rgba);
    pixels.memoryNewer = true;
    *texture = made;
    return D3D_OK;
}
