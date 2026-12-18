#include "triangle.hpp"

Triangle::Triangle(Vector4 v1, Vector4 v2, Vector4 v3, Vector4 color1, Vector4 color2, Vector4 color3)
{
    this->v1 = v1;
    this->v2 = v2;
    this->v3 = v3;
    this->color1 = color1;
    this->color2 = color2;
    this->color3 = color3;
}
Vector4 Triangle::getNormal()
{
    return normal;
}
Vector4 Triangle::x() const
{
    return v1;
}
Vector4 Triangle::y() const
{
    return v2;
}
Vector4 Triangle::z() const
{
    return v3;
}
Vector4 Triangle::getColor1() const
{
    return color1;
}
Vector4 Triangle::getColor2() const
{
    return color2;
}
Vector4 Triangle::getColor3() const
{
    return color3;
}
void Triangle::setColor1(const Vector4& color)
{
    this->color1 = color;
}
void Triangle::setColor2(const Vector4& color)
{
    this->color2 = color;
}
void Triangle::setColor3(const Vector4& color)
{
    this->color3 = color;
}
