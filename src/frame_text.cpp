#include "frame_text.hpp"
#include <algorithm>
#include <cstdio>

const char* const transparencyGradient[gradientSize] = {
    " ", ".", ";", "|", "~", "[", "%", "+",
    "?", "=", "*", "&", "@", "#", "$", "\u2588"
};

int AlphaToIndex(float alpha)
{
    return std::clamp(static_cast<int>(alpha * gradientSize), 0, gradientSize - 1);
}

std::string BuildFrameText(const Rasterizer& rasterizer, const std::vector<std::string>& overlayLines)
{
    const int width = rasterizer.GetWidth();
    const int height = rasterizer.GetHeight();
    std::string out;
    out.reserve(width * height * 8);
    out += "\x1b[H";
    int lastR = -1, lastG = -1, lastB = -1;
    char buf[32];
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            uint8_t rgb[3];
            float alpha;
            rasterizer.ResolvePixel(x, y, rgb, alpha);
            if (rgb[0] != lastR || rgb[1] != lastG || rgb[2] != lastB)
            {
                int n = snprintf(buf, sizeof(buf), "\x1b[38;2;%d;%d;%dm", rgb[0], rgb[1], rgb[2]);
                out.append(buf, n);
                lastR = rgb[0]; lastG = rgb[1]; lastB = rgb[2];
            }
            out += transparencyGradient[AlphaToIndex(alpha)];
        }
        if (y + 1 < height)
        {
            // Position the next row explicitly. ncurses disables the tty's
            // \n -> \r\n translation, so a bare '\n' would not return to
            // column 0 (and a full-width row would then wrap and scroll).
            int n = snprintf(buf, sizeof(buf), "\x1b[0m\x1b[%d;1H", y + 2);
            out.append(buf, n);
            lastR = lastG = lastB = -1;
        }
    }
    // Overlay: bright white on black, as a block against the bottom-right corner
    int overlayWidth = 0;
    for (const std::string& line : overlayLines)
    {
        overlayWidth = std::max(overlayWidth, static_cast<int>(line.size()));
    }
    overlayWidth = std::min(overlayWidth, width);
    for (size_t i = 0; i < overlayLines.size(); ++i)
    {
        std::string line = overlayLines[i].substr(0, overlayWidth);
        line.resize(overlayWidth, ' ');
        int row = height - static_cast<int>(overlayLines.size()) + static_cast<int>(i) + 1;
        if (row < 1)
        {
            continue;
        }
        int n = snprintf(buf, sizeof(buf), "\x1b[%d;%dH\x1b[0m\x1b[97;40m", row, width - overlayWidth + 1);
        out.append(buf, n);
        out += line;
    }
    out += "\x1b[0m";
    return out;
}
