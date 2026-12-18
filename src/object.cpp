#include "object.hpp"
#include <cmath>
#include <stdexcept>

Object::Object() : localMatrix(Matrix4x4::Identity()), worldMatrix(localMatrix)
{
}

void Object::setLocalMatrix(const Matrix4x4& m)
{
    localMatrix = m;
    _isDirty = true;
}

void Object::UpdateDirty(Object* parent)
{
    const bool needsUpdate = _isDirty || (parent && parent->parentChanged());
    _parentChanged = needsUpdate;
    if(needsUpdate)
    {
        worldMatrix = parent ? multiply(parent->getWorldMatrix(), localMatrix) : localMatrix;
        _isDirty = false;
    }
}

bool Object::isDirty()
{
    return _isDirty;
}

bool Object::parentChanged()
{
    return _parentChanged;
}

void Object::addTriangle(const Triangle& t)
{
    triangles.push_back(t);
}

void Object::createBox(float width, float height, float depth)
{
    validateDimensions(width, height, depth);
    const float x = width / 2, y = height / 2, z = depth / 2;
    const Vector4 vertices[] = {
        Vector4(-x, -y, -z, 1), Vector4(x, -y, -z, 1),
        Vector4(x, y, -z, 1), Vector4(-x, y, -z, 1),
        Vector4(-x, -y, z, 1), Vector4(x, -y, z, 1),
        Vector4(x, y, z, 1), Vector4(-x, y, z, 1)
    };
    const Vector4 colors[] = {
        Vector4(1, 0, 0, 1), Vector4(0, 1, 0, 1),
        Vector4(0, 0, 1, 1), Vector4(1, 1, 0, 1),
        Vector4(1, 0, 1, 1), Vector4(0, 1, 1, 1),
        Vector4(1, 1, 1, 1), Vector4(1, 0.5f, 0, 1)
    };
    const int faces[][3] = {
        {0, 3, 2}, {0, 2, 1}, // back
        {4, 5, 6}, {4, 6, 7}, // front
        {0, 4, 7}, {0, 7, 3}, // left
        {1, 2, 6}, {1, 6, 5}, // right
        {0, 1, 5}, {0, 5, 4}, // bottom
        {3, 7, 6}, {3, 6, 2}  // top
    };
    triangles.clear();
    triangles.reserve(12);
    for (const auto& face : faces)
    {
        triangles.emplace_back(vertices[face[0]], vertices[face[1]], vertices[face[2]],
                               colors[face[0]], colors[face[1]], colors[face[2]]);
    }
}

std::vector<Triangle> Object::getTriangles()
{
    return triangles;
}

Matrix4x4 Object::getLocalMatrix()
{
    return localMatrix;
};
Matrix4x4 Object::getWorldMatrix()
{
    return worldMatrix;
};

void Object::validateDimensions(float width, float height, float depth)
{
    if (!(width > 0 && height > 0 && depth > 0) ||
        !std::isfinite(width) || !std::isfinite(height) || !std::isfinite(depth))
    {
        throw std::invalid_argument("Shape dimensions must be finite and positive.");
    }
}
