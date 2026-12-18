#include <gtest/gtest.h>

#include "../src/operations.hpp"

namespace {
constexpr float tolerance = 1e-5f;

void expectVector(Vector4 actual, Vector4 expected) {
  EXPECT_NEAR(actual.x, expected.x, tolerance);
  EXPECT_NEAR(actual.y, expected.y, tolerance);
  EXPECT_NEAR(actual.z, expected.z, tolerance);
  EXPECT_NEAR(actual.w, expected.w, tolerance);
}

TEST(VectorMath, DotMeasuresAlignmentAndSquaredLength) {
  EXPECT_FLOAT_EQ(dot(Vector3(2, -1, 3), Vector3(4, 5, -2)), -3);
  EXPECT_FLOAT_EQ(dot(Vector4(3, 4, 0, 0), Vector4(3, 4, 0, 0)), 25);
}

TEST(VectorMath, CrossProductHasRightHandedOrientationAndArea) {
  const auto normal = cross(Vector3(2, 0, 0), Vector3(0, 3, 0));
  EXPECT_FLOAT_EQ(normal.x, 0);
  EXPECT_FLOAT_EQ(normal.y, 0);
  EXPECT_FLOAT_EQ(normal.z, 6);
  expectVector(cross(Vector4(0, 3, 0, 0), Vector4(2, 0, 0, 0)), {0, 0, -6, 0});
}

TEST(VectorMath, NormalizationPreservesDirection) {
  expectVector(normalize({-3, 0, 4, 0}), {-0.6f, 0, 0.8f, 0});
}

TEST(VectorMath, PerspectiveDivideProducesCartesianPoint) {
  Vector4 point(6, -4, 1, 2);
  divideByW(point);
  expectVector(point, {3, -2, 0.5f, 1});
}

TEST(MatrixMath, TransposeExchangesRowsAndColumns) {
  auto a = Matrix3x3::Identity();
  a(2, 0) = -4;
  a(1, 2) = 7;
  const auto b = transpose(a);
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) EXPECT_FLOAT_EQ(b(i, j), a(j, i));
}

TEST(MatrixMath, InverseUndoesShearAndNonuniformScale) {
  auto a = Matrix3x3::Identity();
  a(0, 0) = 2;
  a(1, 1) = -3;
  a(0, 2) = 4;
  a(2, 1) = 1;
  const auto product = multiply(a, inverse(a));
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      EXPECT_NEAR(product(i, j), i == j ? 1.f : 0.f, tolerance);
}

TEST(Transforms, TranslationMovesPointsAndPreservesDirections) {
  const auto move = translation({3, -2, 1});
  expectVector(multiply(move, Vector4(1, 2, 3, 1)), {4, 0, 4, 1});
  expectVector(multiply(move, Vector4(1, 2, 3, 0)), {1, 2, 3, 0});
}

TEST(Transforms, CompositionScalesBeforeTranslating) {
  const auto transform = multiply(translation({1, 2, 3}), scale({2, -3, 4}));
  expectVector(multiply(transform, Vector4(2, 1, -1, 1)), {5, -1, -1, 1});
  expectVector(multiply(affineInverse(transform), Vector4(5, -1, -1, 1)),
               {2, 1, -1, 1});
}

TEST(Transforms, RigidInverseUndoesRotationAndTranslation) {
  const auto transform =
      multiply(translation({2, 3, -5}), rotation({0.4f, -0.7f, 1}));
  const Vector4 point(4, 1, -2, 1);
  expectVector(multiply(rigidInverse(transform), multiply(transform, point)),
               point);
}

TEST(Rotations, HalfTurnAroundYReversesXAndZ) {
  const auto turn = quaternionToMatrix({0, 0, 1, 0});
  expectVector(multiply(turn, Vector4(1, 2, 3, 0)), {-1, 2, -3, 0});
}

TEST(Rotations, MatrixRoundTripPreservesOrientationRegardlessOfQuaternionSign) {
  const auto original = quaternionToMatrix({0.5f, -0.5f, 0.5f, 0.5f});
  const auto result = quaternionToMatrix(matrixToQuaternion(original));
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j)
      EXPECT_NEAR(result(i, j), original(i, j), tolerance);
}
}  // namespace
