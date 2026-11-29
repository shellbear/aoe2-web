// matrix.cpp: see matrix.h. The whole file is written.

#include "matrix.h"

// 0x7d45b0
Matrix Matrix::operator*(const Matrix &other) const
{
    Matrix product;
    D3DXMatrixMultiply(&product, this, &other);
    return product;
}

// 0x7d45d0
Matrix Matrix::inverse() const
{
    Matrix result;
    float determinant;
    D3DXMatrixInverse(&result, &determinant, this);
    return result;
}

// 0x7d4610
Matrix &Matrix::rotate(float yaw, float pitch, float roll)
{
    Matrix rotation;
    rotation.withYawPitchRoll(yaw, pitch, roll);
    D3DXMatrixMultiply(this, &rotation, this);
    return *this;
}

// 0x7d4670
Matrix &Matrix::translate(float x, float y, float z)
{
    Matrix translation;
    translation.withTranslation(x, y, z);
    D3DXMatrixMultiply(this, &translation, this);
    return *this;
}

// 0x7d46d0
D3DVector &D3DVector::unitize()
{
    D3DXVec3Normalize(this, this);
    return *this;
}

// 0x7d46e0
Matrix &Matrix::withTranslation(float x, float y, float z)
{
    D3DXMatrixTranslation(this, x, y, z);
    return *this;
}

// 0x7d4720
Matrix &Matrix::withYawPitchRoll(float yaw, float pitch, float roll)
{
    D3DXMatrixRotationYawPitchRoll(this, yaw, pitch, roll);
    return *this;
}
