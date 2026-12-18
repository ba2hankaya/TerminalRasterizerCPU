#ifndef MAT3OP
#define MAT3OP

#include <cstddef>
#include <stdexcept>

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

    Matrix3x3(float a, float b, float c, float d, float e, float f, float g, float h, float i);

    static Matrix3x3 Identity();

    float& operator()(size_t row, size_t col);
    const float& operator()(size_t row, size_t col) const;
};

inline Vector3::Vector3(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

inline Matrix3x3::Matrix3x3(float a, float b, float c, float d, float e, float f, float g, float h, float i)
{
    values[0] = a;
    values[1] = b;
    values[2] = c;
    values[3] = d;
    values[4] = e;
    values[5] = f;
    values[6] = g;
    values[7] = h;
    values[8] = i;
}

inline Matrix3x3 Matrix3x3::Identity()
{
    return Matrix3x3(
        1, 0, 0,
        0, 1, 0,
        0, 0, 1
    );
}

inline float& Matrix3x3::operator()(size_t row, size_t col){
    if(row >= 3 || col >= 3)
    {
        throw std::out_of_range("Index out of bounds.");
    }
    return values[row * 3 + col];
}
inline const float& Matrix3x3::operator()(size_t row, size_t col) const{
    if(row >= 3 || col >= 3)
    {
        throw std::out_of_range("Index out of bounds.");
    }
    return values[row * 3 + col];
}

#endif
