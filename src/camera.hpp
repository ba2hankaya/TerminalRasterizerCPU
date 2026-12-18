#ifndef CAMERADEF
#define CAMERADEF

#include "mat4.hpp"
#include "object.hpp"

class Camera : public Object
{
    private:
    float fov;
    float aspectRatio;
    float nearPlane;
    float farPlane;

    Matrix4x4 viewMatrix;

    bool isObjectInFrustum(const Object& obj) const;

    public:
    Camera(float fov = 90, float aspectRatio = 1.0, float nearPlane = 1, float farPlane = 100.0);

    void UpdateDirty(Object* parent = nullptr) override;

    std::vector<Object*> cullFrustumAndReturnRemaining() const;

    std::vector<Object*> cullFrustum(const std::vector<Object*>& objects) const;

    const Matrix4x4& getViewMatrix() const;

    Matrix4x4 getProjectionMatrix() const;

    void lookAt(const Vector4& target, const Vector4& up = Vector4(0, 1, 0, 0));
};

inline const Matrix4x4& Camera::getViewMatrix() const
{
    return viewMatrix;
}

#endif
