#include <gtest/gtest.h>

#include <memory>
#include <set>

#include "../src/rasterizer.hpp"

namespace {
struct Pixel {
  uint8_t rgb[3];
  float alpha;
};

Pixel pixelAt(const Rasterizer& r, int x, int y) {
  Pixel p;
  r.ResolvePixel(x, y, p.rgb, p.alpha);
  return p;
}

// Writes one screen-space triangle (position, color, position, color, ...) into a slot.
void setTriangle(Rasterizer& r, int slot, Vector4 a, Vector4 ca, Vector4 b,
                 Vector4 cb, Vector4 c, Vector4 cc) {
  const int i = slot * 6;
  r.vertexBuffer[i + 0] = a;
  r.vertexBuffer[i + 1] = ca;
  r.vertexBuffer[i + 2] = b;
  r.vertexBuffer[i + 3] = cb;
  r.vertexBuffer[i + 4] = c;
  r.vertexBuffer[i + 5] = cc;
}

// A triangle that covers every pixel of a small rasterizer.
void setCoveringTriangle(Rasterizer& r, int slot, float z, Vector4 color) {
  setTriangle(r, slot, {-1000, -1000, z, 1}, color, {3000, -1000, z, 1}, color,
              {-1000, 3000, z, 1}, color);
}

std::unique_ptr<Rasterizer> makeRasterizer(int w = 8, int h = 4) {
  return std::make_unique<Rasterizer>(w, h);
}
}  // namespace

TEST(Rasterizer, ReportsItsSize) {
  const auto r = makeRasterizer(12, 7);
  EXPECT_EQ(r->GetWidth(), 12);
  EXPECT_EQ(r->GetHeight(), 7);
}

TEST(Rasterizer, SampleOffsetsAreDistinctAndInsideThePixel) {
  const auto r = makeRasterizer();
  std::set<float> xs, ys;
  for (int s = 0; s < Rasterizer::sampleCount; ++s) {
    float x, y;
    r->GetSampleOffset(s, x, y);
    EXPECT_GE(x, 0.f);
    EXPECT_LT(x, 1.f);
    EXPECT_GE(y, 0.f);
    EXPECT_LT(y, 1.f);
    xs.insert(x);
    ys.insert(y);
  }
  EXPECT_EQ(xs.size(), static_cast<size_t>(Rasterizer::sampleCount));
  EXPECT_EQ(ys.size(), static_cast<size_t>(Rasterizer::sampleCount));
}

TEST(Rasterizer, FreshRasterizerHasNoCoverage) {
  const auto r = makeRasterizer();
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 8; ++x) {
      const Pixel p = pixelAt(*r, x, y);
      EXPECT_EQ(p.alpha, 0.f);
      EXPECT_EQ(p.rgb[0] + p.rgb[1] + p.rgb[2], 0);
    }
}

TEST(Rasterizer, FullyCoveredPixelHasTheTriangleColorAndItsAlpha) {
  const auto r = makeRasterizer();
  setCoveringTriangle(*r, 0, 0.5f, {0.2f, 0.4f, 0.6f, 1});
  r->DrawAllTriangles(6);
  const Pixel p = pixelAt(*r, 3, 2);
  EXPECT_EQ(p.rgb[0], 51);
  EXPECT_EQ(p.rgb[1], 102);
  EXPECT_EQ(p.rgb[2], 153);
  EXPECT_FLOAT_EQ(p.alpha, 1.f);
}

TEST(Rasterizer, AlphaOfAFullyCoveredPixelIsTheVertexAlpha) {
  const auto r = makeRasterizer();
  setCoveringTriangle(*r, 0, 0.5f, {1, 1, 1, 0.5f});
  r->DrawAllTriangles(6);
  EXPECT_NEAR(pixelAt(*r, 0, 0).alpha, 0.5f, 1e-5f);
}

TEST(Rasterizer, PixelsOutsideTheTriangleStayEmpty) {
  const auto r = makeRasterizer();
  setTriangle(*r, 0, {0, 0, 0.5f, 1}, {1, 0, 0, 1}, {2, 0, 0.5f, 1}, {1, 0, 0, 1},
              {0, 2, 0.5f, 1}, {1, 0, 0, 1});
  r->DrawAllTriangles(6);
  EXPECT_GT(pixelAt(*r, 0, 0).alpha, 0.f);
  EXPECT_EQ(pixelAt(*r, 7, 3).alpha, 0.f);
  EXPECT_EQ(pixelAt(*r, 4, 0).alpha, 0.f);
}

TEST(Rasterizer, PartiallyCoveredPixelHasProportionalAlphaAndUndimmedColor) {
  const auto r = makeRasterizer();
  // Right edge at x = 0.5: of the 4 samples in pixel (0,0), exactly the two
  // with x < 0.5 are covered.
  const Vector4 red(1, 0, 0, 1);
  setTriangle(*r, 0, {-20, -10, 0.5f, 1}, red, {0.5f, -10, 0.5f, 1}, red,
              {0.5f, 30, 0.5f, 1}, red);
  r->DrawAllTriangles(6);
  const Pixel p = pixelAt(*r, 0, 0);
  EXPECT_NEAR(p.alpha, 0.5f, 1e-5f);
  EXPECT_EQ(p.rgb[0], 255);  // averaged over covered samples only
  EXPECT_EQ(p.rgb[1], 0);
  EXPECT_EQ(p.rgb[2], 0);
}

TEST(Rasterizer, NearerTriangleWinsInEitherDrawOrder) {
  for (int nearFirst = 0; nearFirst < 2; ++nearFirst) {
    const auto r = makeRasterizer();
    const Vector4 red(1, 0, 0, 1), blue(0, 0, 1, 1);
    setCoveringTriangle(*r, nearFirst ? 0 : 1, 0.2f, red);
    setCoveringTriangle(*r, nearFirst ? 1 : 0, 0.8f, blue);
    r->DrawAllTriangles(12);
    const Pixel p = pixelAt(*r, 4, 2);
    EXPECT_EQ(p.rgb[0], 255) << "nearFirst=" << nearFirst;
    EXPECT_EQ(p.rgb[2], 0) << "nearFirst=" << nearFirst;
  }
}

TEST(Rasterizer, VertexColorsInterpolateAcrossTheTriangle) {
  const auto r = makeRasterizer(8, 8);
  setTriangle(*r, 0, {0, 0, 0.5f, 1}, {1, 0, 0, 1}, {8, 0, 0.5f, 1}, {0, 1, 0, 1},
              {0, 8, 0.5f, 1}, {0, 0, 1, 1});
  r->DrawAllTriangles(6);
  const Pixel inside = pixelAt(*r, 1, 1);
  // Barycentric weights sum to one, so the channels of a blend of pure
  // red/green/blue must sum to (about) full intensity.
  const int sum = inside.rgb[0] + inside.rgb[1] + inside.rgb[2];
  EXPECT_NEAR(sum, 255, 3);
  const Pixel nearRed = pixelAt(*r, 0, 0);
  EXPECT_GT(nearRed.rgb[0], 200);
  EXPECT_LT(nearRed.rgb[1], 40);
  EXPECT_LT(nearRed.rgb[2], 40);
  const Pixel nearGreen = pixelAt(*r, 6, 0);
  EXPECT_GT(nearGreen.rgb[1], 150);
  EXPECT_LT(nearGreen.rgb[0], 80);
  const Pixel nearBlue = pixelAt(*r, 0, 6);
  EXPECT_GT(nearBlue.rgb[2], 150);
  EXPECT_LT(nearBlue.rgb[0], 80);
}

TEST(Rasterizer, TriangleOutsideTheScreenDrawsNothingAndDoesNotCrash) {
  const auto r = makeRasterizer();
  setTriangle(*r, 0, {-1000, -1000, 0.5f, 1}, {1, 1, 1, 1}, {-500, -1000, 0.5f, 1},
              {1, 1, 1, 1}, {-1000, -500, 0.5f, 1}, {1, 1, 1, 1});
  r->DrawAllTriangles(6);
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 8; ++x) EXPECT_EQ(pixelAt(*r, x, y).alpha, 0.f);
}

TEST(Rasterizer, HugeTriangleStillCoversEveryPixel) {
  const auto r = makeRasterizer();
  setTriangle(*r, 0, {-1e6f, -1e6f, 0.5f, 1}, {1, 1, 1, 1}, {1e6f, -1e6f, 0.5f, 1},
              {1, 1, 1, 1}, {0, 1e6f, 0.5f, 1}, {1, 1, 1, 1});
  r->DrawAllTriangles(6);
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 8; ++x) EXPECT_GT(pixelAt(*r, x, y).alpha, 0.f);
}

TEST(Rasterizer, DegenerateTriangleCoversNothing) {
  const auto r = makeRasterizer();
  setTriangle(*r, 0, {0, 0, 0.5f, 1}, {1, 1, 1, 1}, {4, 0, 0.5f, 1}, {1, 1, 1, 1},
              {8, 0, 0.5f, 1}, {1, 1, 1, 1});
  r->DrawAllTriangles(6);
  for (int y = 0; y < 4; ++y)
    for (int x = 0; x < 8; ++x) EXPECT_EQ(pixelAt(*r, x, y).alpha, 0.f);
}

TEST(Rasterizer, EachDrawStartsFromAnEmptyScreen) {
  const auto r = makeRasterizer();
  setCoveringTriangle(*r, 0, 0.5f, {1, 1, 1, 1});
  r->DrawAllTriangles(6);
  EXPECT_GT(pixelAt(*r, 2, 2).alpha, 0.f);
  r->DrawAllTriangles(0);
  EXPECT_EQ(pixelAt(*r, 2, 2).alpha, 0.f);
}

TEST(Rasterizer, ViewportMapsNdcToScreenWithFlippedY) {
  const auto r = makeRasterizer(16, 8);
  r->vertexBuffer[0] = {0, 0, 0.5f, 1};    // NDC center
  r->vertexBuffer[2] = {-1, 1, 0.5f, 1};   // NDC top-left
  r->vertexBuffer[4] = {1, -1, 0.5f, 1};   // NDC bottom-right
  r->NDCtoScreen(6);
  EXPECT_FLOAT_EQ(r->vertexBuffer[0].x, 8);
  EXPECT_FLOAT_EQ(r->vertexBuffer[0].y, 4);
  EXPECT_FLOAT_EQ(r->vertexBuffer[2].x, 0);
  EXPECT_FLOAT_EQ(r->vertexBuffer[2].y, 0);
  EXPECT_FLOAT_EQ(r->vertexBuffer[4].x, 16);
  EXPECT_FLOAT_EQ(r->vertexBuffer[4].y, 8);
}

TEST(Rasterizer, ColorsInTheOddSlotsAreLeftUntouchedByTheViewportTransform) {
  const auto r = makeRasterizer(16, 8);
  r->vertexBuffer[1] = {0.25f, 0.5f, 0.75f, 1};
  r->NDCtoScreen(2);
  EXPECT_FLOAT_EQ(r->vertexBuffer[1].x, 0.25f);
  EXPECT_FLOAT_EQ(r->vertexBuffer[1].y, 0.5f);
}

TEST(RasterizerMath, BarycentricWeightsSumToOne) {
  const auto b = Rasterizer::ComputeBarycentric(1, 1, 2);
  EXPECT_FLOAT_EQ(b.alpha1, 0.25f);
  EXPECT_FLOAT_EQ(b.alpha2, 0.5f);
  EXPECT_FLOAT_EQ(b.alpha3, 0.25f);
  EXPECT_FLOAT_EQ(b.alpha1 + b.alpha2 + b.alpha3, 1.f);
}

TEST(RasterizerMath, PointOnAVertexGetsThatVertexsFullWeight) {
  // The edge function opposite a vertex is zero on the other two vertices.
  const auto b = Rasterizer::ComputeBarycentric(0, 2, 0);
  EXPECT_FLOAT_EQ(b.alpha1, 1.f);
  EXPECT_FLOAT_EQ(b.alpha2, 0.f);
  EXPECT_FLOAT_EQ(b.alpha3, 0.f);
}

TEST(RasterizerMath, InterpolatesScalarsAndVectors) {
  const Rasterizer::Barycentric b{0.5f, 0.25f, 0.25f};
  EXPECT_FLOAT_EQ(Rasterizer::InterpolateAttribute(b, 2.f, 4.f, 8.f), 4.f);
  const Vector4 v = Rasterizer::InterpolateAttribute(
      b, Vector4(1, 0, 0, 1), Vector4(0, 1, 0, 1), Vector4(0, 0, 1, 1));
  EXPECT_FLOAT_EQ(v.x, 0.5f);
  EXPECT_FLOAT_EQ(v.y, 0.25f);
  EXPECT_FLOAT_EQ(v.z, 0.25f);
  EXPECT_FLOAT_EQ(v.w, 1.f);
}

TEST(RasterizerMath, ToByteRoundsAndClamps) {
  EXPECT_EQ(Rasterizer::ToByte(-1.f), 0);
  EXPECT_EQ(Rasterizer::ToByte(0.f), 0);
  EXPECT_EQ(Rasterizer::ToByte(0.5f), 128);
  EXPECT_EQ(Rasterizer::ToByte(1.f), 255);
  EXPECT_EQ(Rasterizer::ToByte(2.f), 255);
}
