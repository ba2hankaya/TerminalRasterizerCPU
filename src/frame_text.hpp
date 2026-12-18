#ifndef FRAMETEXTDEF
#define FRAMETEXTDEF

#include "rasterizer.hpp"
#include <string>
#include <vector>

// Alpha -> character ramp used by BuildFrameText(), from empty to a full block.
// Entries are UTF-8 strings because the last glyph is multi-byte.
constexpr int gradientSize = 16;
extern const char* const transparencyGradient[gradientSize];

// Maps alpha in [0,1] to an index into transparencyGradient (clamped to 0..gradientSize-1).
int AlphaToIndex(float alpha);

// Builds the whole frame as one string. Each pixel is one character
// chosen by alpha, drawn in its 24-bit ANSI foreground color. The overlay lines
// (ASCII only) are drawn as a block against the bottom-right corner.
std::string BuildFrameText(const Rasterizer& rasterizer, const std::vector<std::string>& overlayLines);

#endif
