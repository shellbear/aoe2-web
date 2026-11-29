// The browser's Direct3D 9 (d3d9.cpp) as its effects (d3dx9effect.cpp) see
// it: the device, its surfaces and textures, and the shaders. D3DX's effects
// drive the device through methods the game itself never calls (render and
// sampler states, textures, shaders); here they are functions on the
// browser's device (WebSetRenderState and the others below), which the
// effect reaches through the IDirect3DDevice9 it was made with.
//
// A surface keeps its pixels in memory, laid out as Direct3D lays them out:
// that is what the game locks and draws on. What the device draws with goes
// to WebGL (webgl.js) as a texture of the same bytes when it is drawn, and a
// render target WebGL drew into is read back when the game locks it. Without
// WebGL (under Node), the device clears and fills in memory, and its draws
// and Present do nothing.

#pragma once

#include <d3d9.h>
#include <d3dx9.h>

#include <string>
#include <vector>

void Deferred(const char *what);

#define S_OK ((HRESULT)0)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_NOTIMPL ((HRESULT)0x80004001L)

// A counted reference to a COM object.
template <typename T>
class WebRef {
public:
    WebRef() : m_object(NULL) {}
    WebRef(T *object) : m_object(object)
    {
        if (m_object != NULL)
            m_object->AddRef();
    }
    WebRef(const WebRef &other) : WebRef(other.m_object) {}
    ~WebRef()
    {
        if (m_object != NULL)
            m_object->Release();
    }
    WebRef &operator=(const WebRef &other)
    {
        if (other.m_object != NULL)
            other.m_object->AddRef();
        if (m_object != NULL)
            m_object->Release();
        m_object = other.m_object;
        return *this;
    }
    T *get() const { return m_object; }
    T *operator->() const { return m_object; }
    operator T *() const { return m_object; }

private:
    T *m_object;
};

// The reference count of the objects that count their own.
template <typename Interface>
class WebUnknown : public Interface {
public:
    WebUnknown() : m_references(1) {}
    virtual ~WebUnknown() {}

    HRESULT WINAPI QueryInterface(const GUID &, void **object) override
    {
        *object = NULL;
        return E_NOTIMPL;
    }
    ULONG WINAPI AddRef() override { return ++m_references; }
    ULONG WINAPI Release() override
    {
        ULONG left = --m_references;
        if (left == 0)
            delete this;
        return left;
    }

private:
    ULONG m_references;
};

// The pixels of a surface: in memory as Direct3D lays them out (A8R8G8B8 as
// the bytes B, G, R, A; A8 as one byte), and their copy in WebGL.
struct WebPixels {
    WebPixels(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool);
    ~WebPixels();

    // The texture made to hold what the surface holds (uploaded when the
    // memory is newer); false without WebGL.
    bool ToTexture();
    // The memory made to hold what the surface holds (read back when WebGL
    // drew into the texture).
    void ToMemory();
    // Fills a rectangle (all of it for null) with a colour: in WebGL when it
    // can draw into the texture, in memory otherwise.
    void Fill(const RECT *rect, D3DCOLOR color);
    D3DSURFACE_DESC Description() const;

    UINT width;
    UINT height;
    D3DFORMAT format;
    DWORD usage;
    D3DPOOL pool;
    UINT bytesPerPixel;
    UINT pitch;
    std::vector<unsigned char> bits;
    int texture;            // webgl.js's texture, 0 for none yet
    int generation;         // of the WebGL context the texture was made in
    bool memoryNewer;       // the memory changed since the texture was written
    bool textureNewer;      // WebGL drew into the texture since the memory was read
};

// A surface: of a texture (whose references it shares), a render target, a
// plain surface or the back buffer.
class WebSurface : public IDirect3DSurface9 {
public:
    WebSurface(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool, IUnknown *container);
    virtual ~WebSurface();

    HRESULT WINAPI QueryInterface(const GUID &, void **object) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI GetDesc(D3DSURFACE_DESC *description) override;
    HRESULT WINAPI LockRect(D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags) override;
    HRESULT WINAPI UnlockRect() override;
    HRESULT WINAPI GetDC(HDC *context) override;
    HRESULT WINAPI ReleaseDC(HDC context) override;

    WebPixels pixels;

private:
    IUnknown *m_container;  // the texture, or null: the surface counts its own references
    ULONG m_references;
    bool m_locked;
    DWORD m_lockFlags;
    HDC m_dc;
};

// A texture: one level (the game makes no others).
class WebTexture final : public IDirect3DTexture9 {
public:
    WebTexture(UINT width, UINT height, D3DFORMAT format, DWORD usage, D3DPOOL pool);

    HRESULT WINAPI QueryInterface(const GUID &, void **object) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI GetLevelDesc(UINT level, D3DSURFACE_DESC *description) override;
    HRESULT WINAPI GetSurfaceLevel(UINT level, IDirect3DSurface9 **surface) override;
    HRESULT WINAPI LockRect(UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags) override;
    HRESULT WINAPI UnlockRect(UINT level) override;

    WebSurface level;

private:
    ULONG m_references;
};

// A shader of an effect, known by its bytecode: the FNV-1a hash of the
// bytecode names its translation to GLSL in webgl.js, and its constant table
// (CTAB) the registers of its samplers.
struct WebShader {
    struct Sampler {
        std::string name;
        UINT reg;
    };

    WebShader(const DWORD *bytecode, UINT size);
    // One of an effect built in (d3dx9effect.cpp, for a missing .fxo): the
    // shader whose bytecode has this hash, with these samplers.
    WebShader(bool isPixel, DWORD bytecodeHash, const std::vector<Sampler> &registers);

    bool pixel;             // a pixel shader, else a vertex shader
    DWORD hash;
    const char *program;    // the translation's name in webgl.js; null when there is none
    std::vector<Sampler> samplers;
};

// The constants a shader gets: each numeric parameter of the effect, by its
// name: a register of four floats, or the sixteen of a matrix (its rows one
// after the other, as SetMatrix keeps them).
struct WebConstant {
    std::string name;
    float value[16];
    int count;              // 4, or 16 for a matrix
};

// What the device draws with, as an effect's pass sets it (and Begin and
// End save and restore it).
struct WebDeviceState {
    WebDeviceState();

    DWORD renderStates[256];
    DWORD samplerStates[16][14];
    WebRef<IDirect3DBaseTexture9> textures[16];
    WebShader *vertexShader;
    WebShader *pixelShader;
    std::vector<WebConstant> constants;
};

// The browser's device: the effects reach it as IDirect3DDevice9.
class WebDevice;
WebDevice *WebDeviceOf(IDirect3DDevice9 *device);
void WebSetRenderState(WebDevice *device, D3DRENDERSTATETYPE state, DWORD value);
void WebSetSamplerState(WebDevice *device, DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value);
void WebSetTexture(WebDevice *device, DWORD sampler, IDirect3DBaseTexture9 *texture);
void WebSetShader(WebDevice *device, WebShader *shader);
void WebSetConstants(WebDevice *device, const std::vector<WebConstant> &constants);
WebDeviceState WebSaveState(WebDevice *device);
void WebRestoreState(WebDevice *device, const WebDeviceState &state);

// webgl.js: WebGL 2 on the page's canvas.
extern "C" {
int WebGLStart(void);
int WebGLStatus(void);
int WebGLRestart(void);
int WebGLCreateTexture(int width, int height, int alphaOnly, const void *bits, int pitch);
void WebGLUpload(int texture, int x, int y, int width, int height, int alphaOnly, const void *bits, int pitch);
void WebGLRead(int texture, int width, int height, void *bits, int pitch);
void WebGLDeleteTexture(int texture);
void WebGLFill(int texture, int x, int y, int width, int height, int b, int g, int r, int a);
int WebGLUseProgram(const char *name);
void WebGLSampler(const char *name, int unit, int texture, int minFilter, int magFilter, int addressU,
                  int addressV);
void WebGLConstant(const char *name, const float *values, int count);
void WebGLBlend(int enable, int source, int destination, int operation, int separate, int sourceAlpha,
                int destinationAlpha, int operationAlpha, int writeMask);
void WebGLAlphaTest(int enable, int function, int reference);
void WebGLDraw(int target, int width, int height, int primitive, const float *vertices, int count, int cull);
int WebGLCreateBuffer(void);
void WebGLBufferData(int buffer, int indices, const void *bytes, int size);
void WebGLDeleteBuffer(int buffer);
void WebGLDrawMesh(int target, int x, int y, int width, int height, int primitive, int vertices, int stride,
                   int position, int positionSize, int texcoord, int normal, int texcoord1, int indices,
                   int index32, int first, int count, int cull);
void WebGLPresent(int texture, int width, int height);
void WebCursorImage(const void *bits, int width, int height, int pitch, int hotX, int hotY);
void WebCursorShow(int show);
}

// d3d9.cpp: the whole of a file, as fopen finds it.
bool WebReadFile(const char *path, std::vector<unsigned char> &data);

// gdi32.cpp: a device context over a surface's pixels (GetDC).
HDC WebCreateSurfaceDC(void *bits, int pitch, int width, int height, int bitsPerPixel);
void WebDeleteSurfaceDC(HDC context);
