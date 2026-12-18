#include "triangle.hpp"

Triangle::Triangle(const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& color1, const Vector4& color2, const Vector4& color3)
{
    this->v1 = v1;
    this->v2 = v2;
    this->v3 = v3;
    this->color1 = color1;
    this->color2 = color2;
    this->color3 = color3;
}
