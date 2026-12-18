#include "mat3.hpp"
#include "mat4.hpp"
#include "object.hpp"
#include "operations.hpp"
#include "quaternion.hpp"
#include "scene_graph.hpp"
#include "camera.hpp"
#include <cmath>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <string>
#include <unistd.h>
#include "rasterizer.hpp"
#include "triangle.hpp"
#include <chrono>
#include <thread>
#include <utility>
#include <sys/ioctl.h>

struct FrameStats
{
    double transformMs = 0;
    int triangles = 0;
};

void frame(SceneGraph& scene, Camera& camera, Rasterizer& rasterizer, FrameStats& stats);
std::pair<int, int> getTerminalSize();

static volatile std::sig_atomic_t running = 1;
static void onSignal(int) { running = 0; }

int main()
{
    using namespace std::chrono;

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    int fps = 60;
    const microseconds frame_duration(1000000 / fps); 
    auto next_frame = steady_clock::now();

    std::pair<int, int> ttySize = getTerminalSize();

    int target_lines = ttySize.first;
    int target_cols = ttySize.second;

    long long unsigned int current_frame = 0;

    Rasterizer rasterizer(target_cols,target_lines);

    float ratio_of_terminal_pixel = 1.0;

    SceneGraph scene;
    Camera camera(90, target_cols/float(target_lines) * ratio_of_terminal_pixel, 1, 100);
    scene.addObject(&camera, -1);

    Object o;
    o.setLocalMatrix(translation(Vector3(0, 0, 1.3)));

    Object box; 
    box.createBox(1,1,1);

    scene.addObject(&o, -1);
    scene.addObject( &box, 1);

    FrameStats stats;
    int statFrames = 0;
    double statFrameMs = 0, statTransformMs = 0, statRasterMs = 0, statPresentMs = 0;
    auto statWindowStart = steady_clock::now();

    while (running) {
        auto frameStart = steady_clock::now();
        box.setLocalMatrix(multiply(rotation(EulerAngles( 3.14/2 * sin(current_frame/240.0), 3.14/4 * sin(current_frame/120.0) , 3.14/4 * sin(current_frame/120.0))),translation(Vector3(0,0,0))));
        next_frame += frame_duration;
        frame(scene, camera, rasterizer, stats);
        auto workEnd = steady_clock::now();

        // Average over 0.25 s windows so the numbers stay readable.
        statFrameMs += duration<double, std::milli>(workEnd - frameStart).count();
        statTransformMs += stats.transformMs;
        statRasterMs += rasterizer.GetRasterMs();
        statPresentMs += rasterizer.GetPresentMs();
        ++statFrames;
        double windowSeconds = duration<double>(workEnd - statWindowStart).count();
        if (windowSeconds >= 0.25)
        {
            char line[32];
            std::vector<std::string> lines;
            snprintf(line, sizeof(line), "fps    %6.1f", statFrames / windowSeconds);
            lines.push_back(line);
            snprintf(line, sizeof(line), "frame  %6.2f ms", statFrameMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "xform  %6.2f ms", statTransformMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "raster %6.2f ms", statRasterMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "output %6.2f ms", statPresentMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "tris   %6d", stats.triangles);
            lines.push_back(line);
            snprintf(line, sizeof(line), "res    %3dx%-3d", target_cols, target_lines);
            lines.push_back(line);
            rasterizer.SetOverlay(lines);
            statFrames = 0;
            statFrameMs = statTransformMs = statRasterMs = statPresentMs = 0;
            statWindowStart = workEnd;
        }
        std::this_thread::sleep_until(next_frame);
        current_frame++;
    }

    return 0; 
}

void ApplyMVPToTrianglesAndPassToRasterizer(const std::vector<Triangle>& triangles, const Matrix4x4& mvpMatrix, Rasterizer& rasterizer, int& sizeBuf)
{
    if(sizeBuf + 6 > 20000)
    {
        return;
    }
    for (const auto& triangle : triangles)
    {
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

std::pair<int, int> getTerminalSize() {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        return {0, 0}; // Fallback if stdout is redirected/piped
    }
    return {w.ws_row, w.ws_col};
}
