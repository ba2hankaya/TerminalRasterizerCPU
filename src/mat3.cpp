#include "mat3.hpp"
#include <stdexcept>

Vector3::Vector3(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

Matrix3x3::Matrix3x3(const float& a,const float& b,const float& c,const float& d, const float& e, const float& f, const float& g,const float& h, const float& i)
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

Matrix3x3 Matrix3x3::Identity()
{
    return Matrix3x3(
        1, 0, 0,
        0, 1, 0,
        0, 0, 1
    );
}

float& Matrix3x3::operator()(size_t row, size_t col){
    if(row >= 3 || col >= 3)
    {
        throw std::out_of_range("Index out of bounds.");
    }
    return values[row * 3 + col];
}
const float& Matrix3x3::operator()(size_t row, size_t col) const{
    if(row >= 3 || col >= 3)
    {
        throw std::out_of_range("Index out of bounds.");
    }
    return values[row * 3 + col];
}