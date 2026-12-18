#include <gtest/gtest.h>

#include <memory>

#include "../src/operations.hpp"
#include "../src/pipeline.hpp"

namespace {
bool covered(const Rasterizer& r, int x, int y) {
  uint8_t rgb[3];
  float alpha;
  r.ResolvePixel(x, y, rgb, alpha);
  return alpha > 0.f;
}

struct Scene {
  SceneGraph graph;
  Camera camera{90, 1.0f, 1, 100};
  Object holder;
  Object box;
  Scene(float distance) {
    holder.setLocalMatrix(translation(Vector3(0, 0, distance)));
    box.createBox(1, 1, 1);
    graph.addObject(&camera, -1);
    graph.addObject(&holder, -1);
    graph.addObject(&box, 1);
  }
};
}  // namespace

TEST(Pipeline, BoxInFrontOfTheCameraAppearsInTheCenterOnly) {
  Scene scene(4);
  auto raster = std::make_unique<Rasterizer>(16, 16);
  FrameStats stats;
  frame(scene.graph, scene.camera, *raster, stats);
  EXPECT_EQ(stats.triangles, 12);
  EXPECT_TRUE(covered(*raster, 8, 8));
  EXPECT_TRUE(covered(*raster, 7, 7));
  EXPECT_FALSE(covered(*raster, 0, 0));
  EXPECT_FALSE(covered(*raster, 15, 0));
  EXPECT_FALSE(covered(*raster, 0, 15));
  EXPECT_FALSE(covered(*raster, 15, 15));
}

TEST(Pipeline, ABoxMovedFartherAwayCoversFewerPixels) {
  auto countCovered = [](float distance) {
    Scene scene(distance);
    auto raster = std::make_unique<Rasterizer>(32, 32);
    FrameStats stats;
    frame(scene.graph, scene.camera, *raster, stats);
    int n = 0;
    for (int y = 0; y < 32; ++y)
      for (int x = 0; x < 32; ++x) n += covered(*raster, x, y);
    return n;
  };
  EXPECT_GT(countCovered(3), countCovered(6));
}

TEST(Pipeline, RenderingTwiceGivesTheSameImage) {
  Scene scene(4);
  auto raster = std::make_unique<Rasterizer>(16, 16);
  FrameStats stats;
  frame(scene.graph, scene.camera, *raster, stats);
  uint8_t first[3], second[3];
  float a1, a2;
  raster->ResolvePixel(8, 8, first, a1);
  frame(scene.graph, scene.camera, *raster, stats);
  raster->ResolvePixel(8, 8, second, a2);
  EXPECT_EQ(a1, a2);
  for (int i = 0; i < 3; ++i) EXPECT_EQ(first[i], second[i]);
}

TEST(Pipeline, MovingTheBoxOutOfViewEmptiesTheScreen) {
  Scene scene(4);
  auto raster = std::make_unique<Rasterizer>(16, 16);
  FrameStats stats;
  scene.holder.setLocalMatrix(translation(Vector3(50, 0, 4)));
  frame(scene.graph, scene.camera, *raster, stats);
  for (int y = 0; y < 16; ++y)
    for (int x = 0; x < 16; ++x) EXPECT_FALSE(covered(*raster, x, y));
}

TEST(ApplyMvp, WritesPositionsAndColorsInterleavedAndAdvancesTheCount) {
  Object box;
  box.createBox(1, 1, 1);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = 0;
  ApplyMVPToTrianglesAndPassToRasterizer(box.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  EXPECT_EQ(sizeBuf, 12 * 6);
  const Triangle& first = box.getTriangles().front();
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].x, first.x().x);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].y, first.x().y);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[1].x, first.getColor1().x);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[3].y, first.getColor2().y);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[5].z, first.getColor3().z);
}

TEST(ApplyMvp, DividesByWAfterTransforming) {
  Object tri;
  tri.addTriangle(Triangle({2, 4, 6, 1}, {4, 4, 6, 1}, {2, 8, 6, 1},
                           {1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}));
  const Matrix4x4 halve(1, 0, 0, 0,
                        0, 1, 0, 0,
                        0, 0, 1, 0,
                        0, 0, 0, 2);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = 0;
  ApplyMVPToTrianglesAndPassToRasterizer(tri.getTriangles(), halve, *raster, sizeBuf);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].x, 1);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].y, 2);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].z, 3);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[0].w, 1);
  EXPECT_FLOAT_EQ(raster->vertexBuffer[2].x, 2);
}

TEST(ApplyMvp, RefusesToWritePastTheEndOfTheVertexBuffer) {
  Object box;
  box.createBox(1, 1, 1);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = 19998;
  ApplyMVPToTrianglesAndPassToRasterizer(box.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  EXPECT_EQ(sizeBuf, 19998);
}

TEST(ApplyMvp, TrianglesBeyondTheBufferCapacityAreDroppedWithoutOverflowing) {
  // 4000 triangles need 24000 vertex slots, but the buffer only has 20000.
  Object big;
  const Triangle t({0, 0, 0, 1}, {1, 0, 0, 1}, {0, 1, 0, 1}, {1, 0, 0, 1},
                   {0, 1, 0, 1}, {0, 0, 1, 1});
  for (int i = 0; i < 4000; ++i) big.addTriangle(t);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = 0;
  ApplyMVPToTrianglesAndPassToRasterizer(big.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  // 3333 whole triangles fit (3333 * 6 = 19998 slots); the rest are dropped.
  EXPECT_EQ(sizeBuf, 19998);
  EXPECT_LE(sizeBuf, Rasterizer::vertexBufferSize);
}

TEST(ApplyMvp, OnlyTheTrianglesThatStillFitAreWritten) {
  Object box;
  box.createBox(1, 1, 1);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = Rasterizer::vertexBufferSize - 6 - 4;  // room for exactly one triangle
  ApplyMVPToTrianglesAndPassToRasterizer(box.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  EXPECT_EQ(sizeBuf, Rasterizer::vertexBufferSize - 4);
}

TEST(ApplyMvp, ASecondObjectAddsToWhatTheFirstLeftInTheBuffer) {
  Object box;
  box.createBox(1, 1, 1);
  auto raster = std::make_unique<Rasterizer>(8, 8);
  int sizeBuf = 0;
  ApplyMVPToTrianglesAndPassToRasterizer(box.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  ApplyMVPToTrianglesAndPassToRasterizer(box.getTriangles(), Matrix4x4::Identity(),
                                         *raster, sizeBuf);
  EXPECT_EQ(sizeBuf, 2 * 12 * 6);
}
