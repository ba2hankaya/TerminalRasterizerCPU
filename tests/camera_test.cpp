#include <gtest/gtest.h>

#include "../src/camera.hpp"
#include "../src/operations.hpp"

namespace {
Vector4 project(const Matrix4x4& projection, Vector4 p) {
  Vector4 r = multiply(projection, p);
  divideByW(r);
  return r;
}
}  // namespace

TEST(CameraProjection, NearAndFarPlanesMapToZeroAndOne) {
  Camera camera(90, 1.0f, 1, 100);
  const Matrix4x4 p = camera.getProjectionMatrix();
  EXPECT_NEAR(project(p, {0, 0, -1, 1}).z, 0.f, 1e-5f);
  EXPECT_NEAR(project(p, {0, 0, -100, 1}).z, 1.f, 1e-5f);
}

TEST(CameraProjection, DepthGrowsWithDistance) {
  Camera camera(90, 1.0f, 1, 100);
  const Matrix4x4 p = camera.getProjectionMatrix();
  float previous = -1.f;
  for (float d : {1.f, 2.f, 5.f, 20.f, 100.f}) {
    const float z = project(p, {0, 0, -d, 1}).z;
    EXPECT_GT(z, previous);
    previous = z;
  }
}

TEST(CameraProjection, FieldOfViewSetsTheEdgeOfTheScreen) {
  // 90 degrees: a point as far to the side as it is deep lands on the screen edge.
  Camera camera(90, 1.0f, 1, 100);
  const Vector4 edge = project(camera.getProjectionMatrix(), {3, 3, -3, 1});
  EXPECT_NEAR(edge.x, 1.f, 1e-5f);
  EXPECT_NEAR(edge.y, 1.f, 1e-5f);
}

TEST(CameraProjection, AspectRatioWidensTheHorizontalRange) {
  Camera camera(90, 2.0f, 1, 100);
  const Vector4 edge = project(camera.getProjectionMatrix(), {6, 3, -3, 1});
  EXPECT_NEAR(edge.x, 1.f, 1e-5f);
  EXPECT_NEAR(edge.y, 1.f, 1e-5f);
}

TEST(CameraProjection, OnAxisPointsStayInTheCenter) {
  Camera camera(60, 1.5f, 1, 50);
  const Vector4 p = project(camera.getProjectionMatrix(), {0, 0, -10, 1});
  EXPECT_NEAR(p.x, 0.f, 1e-6f);
  EXPECT_NEAR(p.y, 0.f, 1e-6f);
}

TEST(CameraLookAt, TargetEndsUpStraightAheadInViewSpace) {
  Camera camera;
  camera.setLocalMatrix(translation(Vector3(0, 0, 5)));
  camera.UpdateDirty();
  camera.lookAt(Vector4(0, 0, 0, 1));
  camera.UpdateDirty();
  const Vector4 target = multiply(camera.getViewMatrix(), Vector4(0, 0, 0, 1));
  EXPECT_NEAR(target.x, 0.f, 1e-5f);
  EXPECT_NEAR(target.y, 0.f, 1e-5f);
  EXPECT_NEAR(target.z, -5.f, 1e-5f);
}

TEST(CameraLookAt, OffAxisTargetAlsoEndsUpStraightAhead) {
  Camera camera;
  camera.setLocalMatrix(translation(Vector3(1, 2, 3)));
  camera.UpdateDirty();
  camera.lookAt(Vector4(4, -1, -2, 1));
  camera.UpdateDirty();
  const Vector4 target = multiply(camera.getViewMatrix(), Vector4(4, -1, -2, 1));
  EXPECT_NEAR(target.x, 0.f, 1e-4f);
  EXPECT_NEAR(target.y, 0.f, 1e-4f);
  EXPECT_LT(target.z, 0.f);
}

TEST(CameraCulling, KeepsEveryObjectWhileFrustumCullingIsAStub) {
  Camera camera;
  Object a, b;
  const auto kept = camera.cullFrustum({&a, &b});
  EXPECT_EQ(kept.size(), 2u);
}
