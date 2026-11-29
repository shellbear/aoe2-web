// matrix.h: D3DX's matrix and vector with the few operations the terrain's
// renderer (terrainrenderer.cpp) builds its camera with (Matrix, D3DVector).
//
// Original path and names: not known; matrix.h and matrix.cpp are
// provisional, and so are the names (no virtual functions: RTTI does not
// name the classes). The functions lie from 0x7d45b0 to 0x7d4760, between
// mapsize.cpp's and worldplayerkinds.cpp's, in the order of their decorated
// names (operator*, inverse, rotate, translate, D3DVector's unitize,
// withTranslation, withYawPitchRoll), which the names here are chosen to
// keep. Each is a call of D3DX's.

#pragma once

#include <d3dx9.h>

class Matrix : public D3DXMATRIX {
public:
    Matrix() {}

    // The product: this, then other.
    Matrix operator*(const Matrix &other) const;                     // 0x7d45b0
    Matrix inverse() const;                                          // 0x7d45d0
    // A rotation (yaw, pitch, roll, in radians) done first: the matrix
    // becomes the rotation times itself.
    Matrix &rotate(float yaw, float pitch, float roll);              // 0x7d4610
    // A translation done first, the same way.
    Matrix &translate(float x, float y, float z);                    // 0x7d4670
    // The matrix made a translation, or a rotation.
    Matrix &withTranslation(float x, float y, float z);              // 0x7d46e0
    Matrix &withYawPitchRoll(float yaw, float pitch, float roll);    // 0x7d4720
};

class D3DVector : public D3DXVECTOR3 {
public:
    D3DVector() {}
    D3DVector(float x, float y, float z) : D3DXVECTOR3(x, y, z) {}
    D3DVector(const D3DXVECTOR3 &other) : D3DXVECTOR3(other) {}

    // Made a unit vector, in place.
    D3DVector &unitize();                                              // 0x7d46d0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(Matrix) == 0x40, "");
static_assert(sizeof(D3DVector) == 0xc, "");
#endif
