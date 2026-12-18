
#ifndef MAT4OP
#define MAT4OP

#include <cstddef>
#include "mat3.hpp"
class Vector4
{
    public:
    float x;
    float y;
    float z;
    float w;
    Vector4(float x = 0, float y = 0, float z = 0, float w = 0);

    Vector4 operator-(const Vector4& other) const;
    Vector4 operator+(const Vector4& other) const;
    Vector4 operator*(float s) const;
};

class Matrix4x4 
{   
private:
    float values[16];
public:
    Matrix4x4(){}

    Matrix4x4(const float& a,const float& b,const float& c,const float& d, const float& e, const float& f, const float& g,const float& h, const float& i, const float& j, const float& k, const float& l, const float& m, const float& n, const float& o, const float& p);

    Matrix4x4(const Matrix3x3& m);

    static Matrix4x4 Identity();

    float& operator()(size_t row, size_t col);
    const float& operator()(size_t row, size_t col) const;
};

#endif
