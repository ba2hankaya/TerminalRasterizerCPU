#ifndef PIPELINEDEF
#define PIPELINEDEF

#include "camera.hpp"
#include "rasterizer.hpp"
#include "scene_graph.hpp"
#include "triangle.hpp"
#include <vector>

struct FrameStats
{
    double transformMs = 0;
    int triangles = 0;
};

void ApplyMVPToTrianglesAndPassToRasterizer(const std::vector<Triangle>& triangles, const Matrix4x4& mvpMatrix, Rasterizer& rasterizer, int& sizeBuf);

void frame(SceneGraph& scene, Camera& camera, Rasterizer& rasterizer, FrameStats& stats);

#endif
