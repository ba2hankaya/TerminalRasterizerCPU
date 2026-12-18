#ifndef OBJECTDEF
#define OBJECTDEF

#include "mat4.hpp"
#include <vector>
#include "triangle.hpp"

class Object
{
    private:
    Matrix4x4 localMatrix;

    Matrix4x4 worldMatrix;

    std::vector<Triangle> triangles;


    bool _isDirty = true;

    bool _parentChanged = false;

    public:

    Object();

    void setLocalMatrix(const Matrix4x4& m);

    virtual void UpdateDirty(Object* parent = nullptr);

    bool isDirty() const;

    bool parentChanged() const;

    void addTriangle(const Triangle& t);

    //AI generated, can't bother calculating triangles to make a box
    // Replace the mesh with a box centered at the local origin.
    // Every corner has its own solid (alpha = 1) color, so each face blends
    // four different colors across its surface.
    void createBox(float width = 1, float height = 1, float depth = 1);

    const std::vector<Triangle>& getTriangles() const;

    const Matrix4x4& getLocalMatrix() const;
    const Matrix4x4& getWorldMatrix() const;

    //Ai generated
    private:
    static void validateDimensions(float width, float height, float depth);
};

inline void Object::setLocalMatrix(const Matrix4x4& m)
{
    localMatrix = m;
    _isDirty = true;
}

inline bool Object::isDirty() const
{
    return _isDirty;
}

inline bool Object::parentChanged() const
{
    return _parentChanged;
}

inline void Object::addTriangle(const Triangle& t)
{
    triangles.push_back(t);
}

inline const std::vector<Triangle>& Object::getTriangles() const
{
    return triangles;
}

inline const Matrix4x4& Object::getLocalMatrix() const
{
    return localMatrix;
};

inline const Matrix4x4& Object::getWorldMatrix() const
{
    return worldMatrix;
};

#endif
