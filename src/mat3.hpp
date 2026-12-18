#ifndef MAT3OP
#define MAT3OP

#include <cstddef>

class Vector3
{
    public:
    float x;
    float y;
    float z;
    Vector3(float x = 0, float y = 0, float z = 0);
};

class Matrix3x3 
{   
private:
    float values[9];
public:
    Matrix3x3(){}

    Matrix3x3(const float& a,const float& b,const float& c,const float& d, const float& e, const float& f, const float& g,const float& h, const float& i);

    static Matrix3x3 Identity();

    float& operator()(size_t row, size_t col);
    const float& operator()(size_t row, size_t col) const;
};

#endif
