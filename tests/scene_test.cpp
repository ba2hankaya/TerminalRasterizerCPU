#include <gtest/gtest.h>

#include <algorithm>
#include <set>

#include "../src/camera.hpp"
#include "../src/scene_graph.hpp"

namespace {
const Vector4 red(1, 0, 0, 1), green(0, 1, 0, 1), blue(0, 0, 1, 1);

void expectColor(Vector4 actual, Vector4 expected) {
  EXPECT_FLOAT_EQ(actual.x, expected.x);
  EXPECT_FLOAT_EQ(actual.y, expected.y);
  EXPECT_FLOAT_EQ(actual.z, expected.z);
  EXPECT_FLOAT_EQ(actual.w, expected.w);
}

TEST(Triangle, VertexColorsCanBeChangedIndependently) {
  Triangle face({0, 0, 0, 1}, {1, 0, 0, 1}, {0, 1, 0, 1}, red, green, blue);
  const Vector4 translucent(0.2f, 0.4f, 0.6f, 0.5f);
  face.setColor2(translucent);
  expectColor(face.getColor1(), red);
  expectColor(face.getColor2(), translucent);
  expectColor(face.getColor3(), blue);
}

TEST(Object, BoxPreservesRgbAndUsesAlphaForPerFaceBrightness) {
  Object box;
  const Vector4 tint(0.2f, 0.4f, 0.6f, 0.5f);
  box.createBox(2, 4, 6, tint);
  const auto triangles = box.getTriangles();
  ASSERT_EQ(triangles.size(), 12u);
  std::set<float> brightness;
  // Each pair of triangles shares one surface and one brightness level.
  for (size_t i = 0; i < triangles.size(); i += 2) {
    const float level = triangles[i].getColor1().w;
    ASSERT_GT(level, 0.f);
    ASSERT_LE(level, tint.w);
    brightness.insert(level);
    const Vector4 expected(tint.x, tint.y, tint.z, level);
    for (size_t j = i; j < i + 2; ++j) {
      expectColor(triangles[j].getColor1(), expected);
      expectColor(triangles[j].getColor2(), expected);
      expectColor(triangles[j].getColor3(), expected);
    }
  }
  EXPECT_EQ(brightness.size(), 6u);
}

TEST(Object, BoxSpansRequestedDimensions) {
  Object box;
  box.createBox(2, 4, 6, green);
  const auto faces = box.getTriangles();
  ASSERT_EQ(faces.size(), 12u);
  auto low = faces.front().x();
  auto high = low;
  for (const auto& face : faces) {
    for (const auto& p : {face.x(), face.y(), face.z()}) {
      low.x = std::min(low.x, p.x);
      low.y = std::min(low.y, p.y);
      low.z = std::min(low.z, p.z);
      high.x = std::max(high.x, p.x);
      high.y = std::max(high.y, p.y);
      high.z = std::max(high.z, p.z);
    }
  }
  EXPECT_FLOAT_EQ(high.x - low.x, 2);
  EXPECT_FLOAT_EQ(high.y - low.y, 4);
  EXPECT_FLOAT_EQ(high.z - low.z, 6);
}

TEST(Object, RectangularPyramidHasFourSidesAndTriangulatedBase) {
  Object pyramid;
  pyramid.createPyramid(2, 3, 4, blue);
  const auto faces = pyramid.getTriangles();
  ASSERT_EQ(faces.size(), 6u);
  for (const auto& face : faces) {
    expectColor(face.getColor1(), blue);
    expectColor(face.getColor2(), blue);
    expectColor(face.getColor3(), blue);
  }
}

TEST(SceneGraph, ReturnedIndicesIdentifyObjectsAndTheirParents) {
  Object root, child;
  SceneGraph graph;
  const int r = graph.addObject(&root);
  const int c = graph.addObject(&child, r);
  const auto objects = graph.getAllObjects();
  const auto parents = graph.parentIndices();
  ASSERT_EQ(objects.size(), 2u);
  ASSERT_EQ(parents.size(), objects.size());
  EXPECT_EQ(objects.at(r), &root);
  EXPECT_EQ(objects.at(c), &child);
  EXPECT_EQ(parents.at(r), -1);
  EXPECT_EQ(parents.at(c), r);
}

TEST(SceneGraph,
     ParentChangesPropagateToGrandchildrenWithoutChangingLocalSpace) {
  Object root, child, leaf;
  SceneGraph graph;
  const int r = graph.addObject(&root);
  const int c = graph.addObject(&child, r);
  graph.addObject(&leaf, c);
  child.setLocalMatrix(translation({2, 0, 0}));
  leaf.setLocalMatrix(translation({0, 3, 0}));
  graph.updateDirty();
  const Vector4 origin(0, 0, 0, 1);
  EXPECT_FLOAT_EQ(multiply(leaf.getWorldMatrix(), origin).x, 2);

  root.setLocalMatrix(scale({3, 4, 1}));
  EXPECT_TRUE(root.isDirty());
  graph.updateDirty();
  EXPECT_FALSE(root.isDirty());
  const auto world = multiply(leaf.getWorldMatrix(), origin);
  EXPECT_FLOAT_EQ(world.x, 6);
  EXPECT_FLOAT_EQ(world.y, 12);
  const auto local = multiply(leaf.getLocalMatrix(), origin);
  EXPECT_FLOAT_EQ(local.x, 0);
  EXPECT_FLOAT_EQ(local.y, 3);
}

TEST(Camera, ViewMapsCameraPositionToOrigin) {
  Camera camera;
  camera.setLocalMatrix(translation({3, -2, 5}));
  camera.UpdateDirty();
  const auto eye = multiply(camera.getViewMatrix(), Vector4(3, -2, 5, 1));
  EXPECT_NEAR(eye.x, 0, 1e-5f);
  EXPECT_NEAR(eye.y, 0, 1e-5f);
  EXPECT_NEAR(eye.z, 0, 1e-5f);
  EXPECT_NEAR(eye.w, 1, 1e-5f);
}
}  // namespace
