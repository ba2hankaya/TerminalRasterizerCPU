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
    Triangle(Vector4 v1, Vector4 v2, Vector4 v3, Vector4 color1, Vector4 color2, Vector4 color3);
    Vector4 getNormal();
    Vector4 x() const;
    Vector4 y() const;
    Vector4 z() const;
    Vector4 getColor1() const;
    Vector4 getColor2() const;
    Vector4 getColor3() const;
    void setColor1(const Vector4& color);
    void setColor2(const Vector4& color);
    void setColor3(const Vector4& color);
};


#endif
