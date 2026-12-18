#include "pipeline.hpp"
#include "operations.hpp"
#include <chrono>

void ApplyMVPToTrianglesAndPassToRasterizer(const std::vector<Triangle>& triangles, const Matrix4x4& mvpMatrix, Rasterizer& rasterizer, int& sizeBuf)
{
    for (const auto& triangle : triangles)
    {
        if(sizeBuf + 6 > Rasterizer::vertexBufferSize)
        {
            return;
        }
        const Vector4& v1 = triangle.x();
        const Vector4& v2 = triangle.y();
        const Vector4& v3 = triangle.z();

        Vector4 transformedV1 = multiply(mvpMatrix, v1);
        Vector4 transformedV2 = multiply(mvpMatrix, v2);
        Vector4 transformedV3 = multiply(mvpMatrix, v3);

        divideByW(transformedV1);
        divideByW(transformedV2);
        divideByW(transformedV3);

        rasterizer.vertexBuffer[sizeBuf + 0] = transformedV1;
        rasterizer.vertexBuffer[sizeBuf + 1] = triangle.getColor1();
        rasterizer.vertexBuffer[sizeBuf + 2] = transformedV2;
        rasterizer.vertexBuffer[sizeBuf + 3] = triangle.getColor2();
        rasterizer.vertexBuffer[sizeBuf + 4] = transformedV3;
        rasterizer.vertexBuffer[sizeBuf + 5] = triangle.getColor3();
        sizeBuf += 6;
    }
}


void frame(SceneGraph& scene, Camera& camera, Rasterizer& rasterizer, FrameStats& stats)
{
    auto transformStart = std::chrono::steady_clock::now();
    scene.updateDirty();
    const std::vector<Object*>& sceneObjects = scene.getAllObjects();
    std::vector<Object*> objects = camera.cullFrustum(sceneObjects);
    const Matrix4x4& viewMatrix = camera.getViewMatrix();
    Matrix4x4 projectionMatrix = camera.getProjectionMatrix();
    int sizeBuf = 0;
    for (const auto& obj : objects)
    {
        const Matrix4x4& modelMatrix = obj->getWorldMatrix();
        Matrix4x4 mvpMatrix = multiply(projectionMatrix, multiply(viewMatrix, modelMatrix));
        ApplyMVPToTrianglesAndPassToRasterizer(obj->getTriangles(), mvpMatrix, rasterizer, sizeBuf);
    }
    rasterizer.NDCtoScreen(sizeBuf);
    stats.transformMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - transformStart).count();
    stats.triangles = sizeBuf / 6;
    rasterizer.DrawAllTriangles(sizeBuf);
}
