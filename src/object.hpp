#ifndef OBJECTDEF
#define OBJECTDEF

#include "mat4.hpp"
#include <vector>
#include "triangle.hpp"
#include "operations.hpp"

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

    bool isDirty();

    bool parentChanged();

    void addTriangle(const Triangle& t);

    //AI generated, can't bother calculating triangles to make a box
    // Replace the mesh with a box centered at the local origin.
    // Every corner has its own solid (alpha = 1) color, so each face blends
    // four different colors across its surface.
    void createBox(float width = 1, float height = 1, float depth = 1);

    std::vector<Triangle> getTriangles();

    Matrix4x4 getLocalMatrix();
    Matrix4x4 getWorldMatrix();

    //Ai generated
    private:
    static void validateDimensions(float width, float height, float depth);
};


#endif
