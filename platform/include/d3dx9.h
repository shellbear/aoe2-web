// The part of Direct3D's utility library, D3DX 9 (the DirectX SDK of June
// 2010, d3dx9_43.dll), the game calls, declared as the SDK's d3dx9tex.h and
// d3dx9effect.h declare it. The SDK is not part of the Windows SDK the
// original compiler gets here, so both builds take it from this file; the
// browser build links an implementation of its own.
//
// The effect's interfaces list their methods in the order of the SDK's
// virtual tables, so that the original compiler calls the same slots as the
// executable: the methods the game calls are pure, and the slots in front of
// them it does not call yet are placeholders named after the SDK's method
// (`unused_<Name>`), which do nothing.

#pragma once

#include <d3d9.h>

#define D3DX_DEFAULT ((UINT)-1)

#define D3DX_FILTER_NONE (1 << 0)

typedef enum _D3DXIMAGE_FILEFORMAT {
    D3DXIFF_BMP = 0,
    D3DXIFF_JPG = 1,
    D3DXIFF_TGA = 2,
    D3DXIFF_PNG = 3,
    D3DXIFF_DDS = 4,
    D3DXIFF_PPM = 5,
    D3DXIFF_DIB = 6,
    D3DXIFF_HDR = 7,
    D3DXIFF_PFM = 8,
    D3DXIFF_FORCE_DWORD = 0x7fffffff
} D3DXIMAGE_FILEFORMAT;

typedef struct _D3DXIMAGE_INFO {
    UINT Width;
    UINT Height;
    UINT Depth;
    UINT MipLevels;
    D3DFORMAT Format;
    D3DRESOURCETYPE ResourceType;
    D3DXIMAGE_FILEFORMAT ImageFileFormat;
} D3DXIMAGE_INFO;

// The math (d3dx9math.h): the types the game uses, with the constructors
// and operators d3dx9math.inl defines inline, and the functions it calls.
typedef struct D3DXVECTOR3 {
    D3DXVECTOR3() {}
    D3DXVECTOR3(FLOAT x, FLOAT y, FLOAT z) : x(x), y(y), z(z) {}
    D3DXVECTOR3 operator-() const { return D3DXVECTOR3(-x, -y, -z); }
    D3DXVECTOR3 operator+(const D3DXVECTOR3 &v) const { return D3DXVECTOR3(x + v.x, y + v.y, z + v.z); }
    FLOAT x, y, z;
} D3DXVECTOR3;

inline FLOAT D3DXVec3Dot(const D3DXVECTOR3 *pV1, const D3DXVECTOR3 *pV2)
{
    return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}

inline D3DXVECTOR3 *D3DXVec3Cross(D3DXVECTOR3 *pOut, const D3DXVECTOR3 *pV1, const D3DXVECTOR3 *pV2)
{
    D3DXVECTOR3 v;
    v.x = pV1->y * pV2->z - pV1->z * pV2->y;
    v.y = pV1->z * pV2->x - pV1->x * pV2->z;
    v.z = pV1->x * pV2->y - pV1->y * pV2->x;
    *pOut = v;
    return pOut;
}

typedef struct D3DXVECTOR4 {
    D3DXVECTOR4() {}
    D3DXVECTOR4(FLOAT x, FLOAT y, FLOAT z, FLOAT w) : x(x), y(y), z(z), w(w) {}
    FLOAT x, y, z, w;
} D3DXVECTOR4;

typedef struct D3DXMATRIX : public D3DMATRIX {
    D3DXMATRIX() {}
} D3DXMATRIX;

#ifdef __cplusplus
extern "C" {
#endif

D3DXVECTOR3 *WINAPI D3DXVec3Normalize(D3DXVECTOR3 *pOut, const D3DXVECTOR3 *pV);
D3DXMATRIX *WINAPI D3DXMatrixMultiply(D3DXMATRIX *pOut, const D3DXMATRIX *pM1, const D3DXMATRIX *pM2);
D3DXMATRIX *WINAPI D3DXMatrixInverse(D3DXMATRIX *pOut, FLOAT *pDeterminant, const D3DXMATRIX *pM);
D3DXMATRIX *WINAPI D3DXMatrixTranslation(D3DXMATRIX *pOut, FLOAT x, FLOAT y, FLOAT z);
D3DXMATRIX *WINAPI D3DXMatrixRotationYawPitchRoll(D3DXMATRIX *pOut, FLOAT Yaw, FLOAT Pitch, FLOAT Roll);
D3DXMATRIX *WINAPI D3DXMatrixOrthoLH(D3DXMATRIX *pOut, FLOAT w, FLOAT h, FLOAT zn, FLOAT zf);

#ifdef __cplusplus
}
#endif

// Effects (d3dx9effect.h).
typedef LPCSTR D3DXHANDLE;

typedef struct _D3DXMACRO {
    LPCSTR Name;
    LPCSTR Definition;
} D3DXMACRO;

typedef enum _D3DXPARAMETER_CLASS {
    D3DXPC_SCALAR,
    D3DXPC_VECTOR,
    D3DXPC_MATRIX_ROWS,
    D3DXPC_MATRIX_COLUMNS,
    D3DXPC_OBJECT,
    D3DXPC_STRUCT,
    D3DXPC_FORCE_DWORD = 0x7fffffff
} D3DXPARAMETER_CLASS;

typedef enum _D3DXPARAMETER_TYPE {
    D3DXPT_VOID,
    D3DXPT_BOOL,
    D3DXPT_INT,
    D3DXPT_FLOAT,
    D3DXPT_STRING,
    D3DXPT_TEXTURE,
    D3DXPT_FORCE_DWORD = 0x7fffffff
} D3DXPARAMETER_TYPE;

typedef struct _D3DXEFFECT_DESC {
    LPCSTR Creator;
    UINT Parameters;
    UINT Techniques;
    UINT Functions;
} D3DXEFFECT_DESC;

typedef struct _D3DXPARAMETER_DESC {
    LPCSTR Name;
    LPCSTR Semantic;
    D3DXPARAMETER_CLASS Class;
    D3DXPARAMETER_TYPE Type;
    UINT Rows;
    UINT Columns;
    UINT Elements;
    UINT Annotations;
    UINT StructMembers;
    DWORD Flags;
    UINT Bytes;
} D3DXPARAMETER_DESC;

struct ID3DXInclude;
struct ID3DXEffectPool;
struct ID3DXBuffer;
typedef struct ID3DXInclude *LPD3DXINCLUDE;
typedef struct ID3DXEffectPool *LPD3DXEFFECTPOOL;
typedef struct ID3DXBuffer *LPD3DXBUFFER;

struct ID3DXBaseEffect : public IUnknown {
    virtual HRESULT WINAPI GetDesc(D3DXEFFECT_DESC *pDesc) = 0;                       // slot 3
    virtual HRESULT WINAPI GetParameterDesc(D3DXHANDLE hParameter, D3DXPARAMETER_DESC *pDesc) = 0;  // slot 4
    virtual void WINAPI unused_GetTechniqueDesc() {}
    virtual void WINAPI unused_GetPassDesc() {}
    virtual void WINAPI unused_GetFunctionDesc() {}
    virtual D3DXHANDLE WINAPI GetParameter(D3DXHANDLE hParameter, UINT Index) = 0;    // slot 8
    virtual D3DXHANDLE WINAPI GetParameterByName(D3DXHANDLE hParameter, LPCSTR pName) = 0;  // slot 9
    virtual void WINAPI unused_GetParameterBySemantic() {}
    virtual void WINAPI unused_GetParameterElement() {}
    virtual void WINAPI unused_GetTechnique() {}
    virtual D3DXHANDLE WINAPI GetTechniqueByName(LPCSTR pName) = 0;                  // slot 13
    virtual void WINAPI unused_GetPass() {}
    virtual void WINAPI unused_GetPassByName() {}
    virtual void WINAPI unused_GetFunction() {}
    virtual void WINAPI unused_GetFunctionByName() {}
    virtual void WINAPI unused_GetAnnotation() {}
    virtual void WINAPI unused_GetAnnotationByName() {}
    virtual void WINAPI unused_SetValue() {}
    virtual void WINAPI unused_GetValue() {}
    virtual HRESULT WINAPI SetBool(D3DXHANDLE hParameter, BOOL b) = 0;               // slot 22
    virtual void WINAPI unused_GetBool() {}
    virtual void WINAPI unused_SetBoolArray() {}
    virtual void WINAPI unused_GetBoolArray() {}
    virtual HRESULT WINAPI SetInt(D3DXHANDLE hParameter, INT n) = 0;                  // slot 26
    virtual void WINAPI unused_GetInt() {}
    virtual void WINAPI unused_SetIntArray() {}
    virtual void WINAPI unused_GetIntArray() {}
    virtual HRESULT WINAPI SetFloat(D3DXHANDLE hParameter, FLOAT f) = 0;              // slot 30
    virtual void WINAPI unused_GetFloat() {}
    virtual HRESULT WINAPI SetFloatArray(D3DXHANDLE hParameter, const float *pf, UINT Count) = 0;  // slot 32
    virtual void WINAPI unused_GetFloatArray() {}
    virtual HRESULT WINAPI SetVector(D3DXHANDLE hParameter, const D3DXVECTOR4 *pVector) = 0;  // slot 34
    virtual void WINAPI unused_GetVector() {}
    virtual void WINAPI unused_SetVectorArray() {}
    virtual void WINAPI unused_GetVectorArray() {}
    virtual HRESULT WINAPI SetMatrix(D3DXHANDLE hParameter, const D3DXMATRIX *pMatrix) = 0;  // slot 38
    virtual void WINAPI unused_GetMatrix() {}
    virtual void WINAPI unused_SetMatrixArray() {}
    virtual void WINAPI unused_GetMatrixArray() {}
    virtual void WINAPI unused_SetMatrixPointerArray() {}
    virtual void WINAPI unused_GetMatrixPointerArray() {}
    virtual void WINAPI unused_SetMatrixTranspose() {}
    virtual void WINAPI unused_GetMatrixTranspose() {}
    virtual void WINAPI unused_SetMatrixTransposeArray() {}
    virtual void WINAPI unused_GetMatrixTransposeArray() {}
    virtual void WINAPI unused_SetMatrixTransposePointerArray() {}
    virtual void WINAPI unused_GetMatrixTransposePointerArray() {}
    virtual void WINAPI unused_SetString() {}
    virtual void WINAPI unused_GetString() {}
    virtual HRESULT WINAPI SetTexture(D3DXHANDLE hParameter, LPDIRECT3DBASETEXTURE9 pTexture) = 0;  // slot 52
    virtual void WINAPI unused_GetTexture() {}
    virtual void WINAPI unused_GetPixelShader() {}
    virtual void WINAPI unused_GetVertexShader() {}
    virtual void WINAPI unused_SetArrayRange() {}                                     // slot 56
};

struct ID3DXEffect : public ID3DXBaseEffect {
    virtual void WINAPI unused_GetPool() {}                                           // slot 57
    virtual HRESULT WINAPI SetTechnique(D3DXHANDLE hTechnique) = 0;                   // slot 58
    virtual void WINAPI unused_GetCurrentTechnique() {}
    virtual void WINAPI unused_ValidateTechnique() {}
    virtual void WINAPI unused_FindNextValidTechnique() {}
    virtual void WINAPI unused_IsParameterUsed() {}
    virtual HRESULT WINAPI Begin(UINT *pPasses, DWORD Flags) = 0;                     // slot 63
    virtual HRESULT WINAPI BeginPass(UINT Pass) = 0;                                  // slot 64
    virtual HRESULT WINAPI CommitChanges() = 0;                                       // slot 65
    virtual HRESULT WINAPI EndPass() = 0;                                             // slot 66
    virtual HRESULT WINAPI End() = 0;                                                 // slot 67
    virtual void WINAPI unused_GetDevice() {}
    virtual HRESULT WINAPI OnLostDevice() = 0;                                        // slot 69
    virtual HRESULT WINAPI OnResetDevice() = 0;                                       // slot 70
};

typedef struct ID3DXEffect *LPD3DXEFFECT;

#ifdef __cplusplus
extern "C" {
#endif

HRESULT WINAPI D3DXCreateEffectFromFileA(LPDIRECT3DDEVICE9 pDevice, LPCSTR pSrcFile, const D3DXMACRO *pDefines,
                                         LPD3DXINCLUDE pInclude, DWORD Flags, LPD3DXEFFECTPOOL pPool,
                                         LPD3DXEFFECT *ppEffect, LPD3DXBUFFER *ppCompilationErrors);

HRESULT WINAPI D3DXCreateTextureFromFileExA(LPDIRECT3DDEVICE9 pDevice, LPCSTR pSrcFile, UINT Width, UINT Height,
                                            UINT MipLevels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                            DWORD Filter, DWORD MipFilter, D3DCOLOR ColorKey,
                                            D3DXIMAGE_INFO *pSrcInfo, PALETTEENTRY *pPalette,
                                            LPDIRECT3DTEXTURE9 *ppTexture);

#ifdef __cplusplus
}
#endif
