#include <gtest/gtest.h>

#include <memory>
#include <regex>
#include <string>

#include "../src/frame_text.hpp"

namespace {
std::unique_ptr<Rasterizer> makeRasterizer(int w, int h) {
  return std::make_unique<Rasterizer>(w, h);
}

void fillWith(Rasterizer& r, Vector4 color) {
  r.vertexBuffer[0] = {-1000, -1000, 0.5f, 1};
  r.vertexBuffer[1] = color;
  r.vertexBuffer[2] = {3000, -1000, 0.5f, 1};
  r.vertexBuffer[3] = color;
  r.vertexBuffer[4] = {-1000, 3000, 0.5f, 1};
  r.vertexBuffer[5] = color;
  r.DrawAllTriangles(6);
}

std::string stripEscapes(const std::string& s) {
  return std::regex_replace(s, std::regex("\x1b\\[[0-9;]*[A-Za-z]"), "");
}

// Number of Unicode code points (UTF-8 continuation bytes don't count).
size_t codePoints(const std::string& s) {
  size_t n = 0;
  for (unsigned char c : s) n += (c & 0xC0) != 0x80;
  return n;
}

size_t countOf(const std::string& haystack, const std::string& needle) {
  size_t n = 0;
  for (size_t p = haystack.find(needle); p != std::string::npos;
       p = haystack.find(needle, p + needle.size()))
    ++n;
  return n;
}
}  // namespace

TEST(Gradient, HasAnEmptyFirstAndAFullBlockLastEntry) {
  EXPECT_STREQ(transparencyGradient[0], " ");
  EXPECT_STREQ(transparencyGradient[gradientSize - 1], "\u2588");
  for (int i = 0; i < gradientSize; ++i) {
    ASSERT_NE(transparencyGradient[i], nullptr);
    EXPECT_GT(std::string(transparencyGradient[i]).size(), 0u) << i;
  }
}

TEST(Gradient, AlphaMapsToAValidIndexForAnyInput) {
  EXPECT_EQ(AlphaToIndex(0.f), 0);
  EXPECT_EQ(AlphaToIndex(1.f), gradientSize - 1);
  EXPECT_EQ(AlphaToIndex(-1.f), 0);
  EXPECT_EQ(AlphaToIndex(2.f), gradientSize - 1);
  EXPECT_EQ(AlphaToIndex(0.5f), gradientSize / 2);
}

TEST(Gradient, IndexNeverDecreasesAsAlphaGrows) {
  int previous = 0;
  for (int i = 0; i <= 100; ++i) {
    const int index = AlphaToIndex(i / 100.f);
    EXPECT_GE(index, previous);
    previous = index;
  }
}

TEST(FrameText, EmptyScreenIsOneBlankCellPerPixel) {
  const auto r = makeRasterizer(10, 4);
  const std::string text = BuildFrameText(*r, {});
  const std::string visible = stripEscapes(text);
  EXPECT_EQ(codePoints(visible), 40u);
  EXPECT_EQ(visible, std::string(40, ' '));
}

TEST(FrameText, StartsAtHomeAndEndsWithAColorReset) {
  const auto r = makeRasterizer(10, 4);
  const std::string text = BuildFrameText(*r, {});
  EXPECT_EQ(text.rfind("\x1b[H", 0), 0u);
  EXPECT_EQ(text.substr(text.size() - 4), "\x1b[0m");
}

TEST(FrameText, RowsArePositionedExplicitlyAndNeverWithANewline) {
  // Regression: ncurses disables \n -> \r\n, so a bare newline after a
  // full-width row wrapped and scrolled the whole frame.
  const auto r = makeRasterizer(10, 4);
  const std::string text = BuildFrameText(*r, {});
  EXPECT_EQ(text.find('\n'), std::string::npos);
  EXPECT_NE(text.find("\x1b[0m\x1b[2;1H"), std::string::npos);
  EXPECT_NE(text.find("\x1b[0m\x1b[3;1H"), std::string::npos);
  EXPECT_NE(text.find("\x1b[0m\x1b[4;1H"), std::string::npos);
  EXPECT_EQ(text.find("\x1b[0m\x1b[5;1H"), std::string::npos);
  EXPECT_EQ(text.find("\x1b[0m\x1b[1;1H"), std::string::npos);
}

TEST(FrameText, SolidPixelsUseTheFullBlockInTheirOwnColor) {
  const auto r = makeRasterizer(10, 4);
  fillWith(*r, {1, 0, 0, 1});
  const std::string text = BuildFrameText(*r, {});
  EXPECT_EQ(countOf(text, "\u2588"), 40u);
  // The color is only re-emitted when it changes: once per row (it is reset at row ends).
  EXPECT_EQ(countOf(text, "\x1b[38;2;255;0;0m"), 4u);
}

TEST(FrameText, TranslucentPixelsUseALighterCharacter) {
  const auto r = makeRasterizer(10, 4);
  fillWith(*r, {1, 1, 1, 0.5f});
  const std::string text = BuildFrameText(*r, {});
  EXPECT_EQ(countOf(text, "\u2588"), 0u);
  EXPECT_EQ(countOf(text, transparencyGradient[AlphaToIndex(0.5f)]), 40u);
}

TEST(FrameText, OverlayIsABlockInTheBottomRightCorner) {
  const auto r = makeRasterizer(10, 4);
  const std::string text = BuildFrameText(*r, {"abc", "de"});
  // Width 3 -> column 8; the two lines occupy rows 3 and 4; the short line is padded.
  EXPECT_NE(text.find("\x1b[3;8H\x1b[0m\x1b[97;40mabc"), std::string::npos);
  EXPECT_NE(text.find("\x1b[4;8H\x1b[0m\x1b[97;40mde "), std::string::npos);
}

TEST(FrameText, OverlayLongerThanTheScreenIsTruncatedWithoutCrashing) {
  const auto r = makeRasterizer(10, 4);
  const std::string text =
      BuildFrameText(*r, {"l0", "l1", "l2", "l3", "l4", "l5"});
  EXPECT_EQ(text.find("l0"), std::string::npos);
  EXPECT_EQ(text.find("l1"), std::string::npos);
  EXPECT_NE(text.find("l2"), std::string::npos);
  EXPECT_NE(text.find("l5"), std::string::npos);
}

TEST(FrameText, OverlayWiderThanTheScreenIsClipped) {
  const auto r = makeRasterizer(10, 4);
  const std::string text = BuildFrameText(*r, {"0123456789ABCDEF"});
  EXPECT_NE(text.find("\x1b[4;1H\x1b[0m\x1b[97;40m0123456789"), std::string::npos);
  EXPECT_EQ(text.find("A"), std::string::npos);
}
