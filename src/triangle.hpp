#ifndef TRIANGLEDEF
#define TRIANGLEDEF

#include "mat4.hpp"

class Triangle
{
    private:
    Vector4 v1;
    Vector4 v2;
    Vector4 v3;
    Vector4 color1;
    Vector4 color2;
    Vector4 color3;
    Vector4 normal;
    public:
    Triangle(const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& color1, const Vector4& color2, const Vector4& color3);
    const Vector4& getNormal() const;
    const Vector4& x() const;
    const Vector4& y() const;
    const Vector4& z() const;
    const Vector4& getColor1() const;
    const Vector4& getColor2() const;
    const Vector4& getColor3() const;
    void setColor1(const Vector4& color);
    void setColor2(const Vector4& color);
    void setColor3(const Vector4& color);
};

inline const Vector4& Triangle::getNormal() const
{
    return normal;
}
inline const Vector4& Triangle::x() const
{
    return v1;
}
inline const Vector4& Triangle::y() const
{
    return v2;
}
inline const Vector4& Triangle::z() const
{
    return v3;
}
inline const Vector4& Triangle::getColor1() const
{
    return color1;
}
inline const Vector4& Triangle::getColor2() const
{
    return color2;
}
inline const Vector4& Triangle::getColor3() const
{
    return color3;
}
inline void Triangle::setColor1(const Vector4& color)
{
    this->color1 = color;
}
inline void Triangle::setColor2(const Vector4& color)
{
    this->color2 = color;
}
inline void Triangle::setColor3(const Vector4& color)
{
    this->color3 = color;
}

#endif
