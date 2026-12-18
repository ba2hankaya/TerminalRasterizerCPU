#ifndef RASTERIZERDEF
#define RASTERIZERDEF

#include "mat4.hpp"
#include "operations.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <ncurses.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

class Rasterizer
{
    private:
    int width;
    int height;

    Matrix4x4 viewportMatrix;

    // Alpha -> character ramp used by Present(), from empty to a full block.
    // Entries are UTF-8 strings because some glyphs are multi-byte.
    static constexpr int gradientSize = 16;
    const char* transparencyGradient[gradientSize] = {
        " ", ".", ":", "-", "=", "+", "*", "#",
        "%", "@", "\u2591", "\u2592", "\u2593", "\u258A", "\u2589", "\u2588"
    };

    //Samples per pixel for MSAA
    static constexpr int sampleCount = 16;
    static_assert(sampleCount > 0 && (sampleCount & (sampleCount - 1)) == 0, "sampleCount must be a power of two");
    float sampleOffsets[sampleCount][2];
    std::vector<Vector4> sampleColor; // width * height * sampleCount

    public:
    Vector4 vertexBuffer[20000]; // Assuming a maximum of 20000 vertices
    float* depthBuffer; // one depth per sample: width * height * sampleCount
    Rasterizer(int width, int height)
    {
        this->width = width;
        this->height = height;

        this->viewportMatrix = Matrix4x4(
            width / 2.0f, 0, 0, width / 2.0f,
            0, -height / 2.0f, 0, height / 2.0f,
            0, 0, 1, 0,
            0, 0, 0, 1
        );

        CalculateSampleOffsets();

        depthBuffer = new float[width * height * sampleCount];

        sampleColor.assign(width * height * sampleCount, Vector4(0, 0, 0, 0));

        // ncurses owns terminal setup/teardown and (later) input.
        // Drawing bypasses it: frames are written with printf-style escape codes,
        // so stdscr must never be modified or refreshed after this point.
        initscr();
        noecho();
        cbreak();
        curs_set(0);
        refresh(); // flush ncurses' setup (alternate screen, cleared) once

        ClearVertexBuffer();
        ClearDepthBuffer();
    }

    ~Rasterizer()
    {
        delete [] depthBuffer;
        fputs("\x1b[0m", stdout);
        fflush(stdout);
        endwin(); // restores cursor, screen and tty modes
    }

    Rasterizer(const Rasterizer&) = delete;
    Rasterizer& operator=(const Rasterizer&) = delete;

    void NDCtoScreen(int sizeBuffer)
    {
        for (int i = 0; i < sizeBuffer; i += 2)
        {
            vertexBuffer[i] = multiply(viewportMatrix, vertexBuffer[i]);
        }
    }

    void DrawAllTriangles(int sizeBuffer)
    {
        ClearDepthBuffer();
        for (int i = 0; i  + 5 < sizeBuffer; i += 6)
        {
            DrawTriangle(vertexBuffer[i], vertexBuffer[i + 1], vertexBuffer[i + 2], vertexBuffer[i + 3], vertexBuffer[i + 4], vertexBuffer[i + 5]);
        }
        Present(); // resolves samples, so it must run before the depth buffer is cleared
        ClearVertexBuffer();
    }

    private:
    void DrawTriangle(const Vector4& v1, const Vector4& color1, const Vector4& v2, const Vector4& color2, const Vector4& v3, const Vector4& color3)
    {
        int minX, minY, maxX, maxY;
        GetBoundingBox(v1, v2, v3, minX, minY, maxX, maxY);
        MSAA(minX, minY, maxX, maxY, v1, v2, v3, color1, color2, color3);
    }

    // Computes sampleOffsets for sampleCount samples.
    void CalculateSampleOffsets()
    {
        for (int i = 0; i < sampleCount; ++i)
        {
            // Van der Corput sequence: mirror the bits of i around the binary point.
            float reversed = 0.0f;
            float place = 0.5f;
            for (int bits = i; bits > 0; bits >>= 1, place *= 0.5f)
            {
                if (bits & 1)
                {
                    reversed += place;
                }
            }
            int row = static_cast<int>(reversed * sampleCount);

            sampleOffsets[i][0] = (i + 0.5f) / sampleCount;
            sampleOffsets[i][1] = (row + 0.5f) / sampleCount;
        }
    }

    // Tests each of the pixel's samples against the triangle. Covered samples that
    // pass the depth test store their own interpolated depth and color.
    void MSAA(const int& minx, const int& miny, const int& maxx, const int& maxy, const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& c1,const Vector4& c2,const Vector4& c3)
    {
        for(int x = std::max(minx, 0); x <= std::min(maxx, width - 1); x += 1)
        {
            for(int y = std::max(miny, 0); y <= std::min(maxy, height - 1); y += 1)
            {
                for(int s = 0; s < sampleCount; ++s)
                {
                    float sampleX = x + sampleOffsets[s][0];
                    float sampleY = y + sampleOffsets[s][1];

                    float edge12 = (v2.x - v1.x) * (sampleY - v1.y) - (v2.y - v1.y) * (sampleX - v1.x);
                    float edge23 = (v3.x - v2.x) * (sampleY - v2.y) - (v3.y - v2.y) * (sampleX - v2.x);
                    float edge13 = (v1.x - v3.x) * (sampleY - v3.y) - (v1.y - v3.y) * (sampleX - v3.x);

                    if(edge12 <= 0 && edge23 <= 0 && edge13 <= 0)
                    {
                        edge12 = -edge12;
                        edge23 = -edge23;
                        edge13 = -edge13;
                    }

                    if(edge12 >= 0 && edge23 >= 0 && edge13 >= 0)
                    {
                        Barycentric bary = ComputeBarycentric(edge12, edge23, edge13);
                        float depth = InterpolateAttribute(bary, v1.z, v2.z, v3.z);
                        int index = (y * width + x) * sampleCount + s;
                        if(depthBuffer[index] > depth)
                        {
                            sampleColor[index] = InterpolateAttribute(bary, c1, c2, c3);
                            depthBuffer[index] = depth;
                        }
                    }
                }
            }
        }
    }

    // Normalized weights of a pixel relative to the three triangle vertices
    // (alpha1 + alpha2 + alpha3 == 1). Computed once per pixel and shared by
    // every attribute that gets interpolated.
    struct Barycentric
    {
        float alpha1;
        float alpha2;
        float alpha3;
    };

    // The edge function opposite a vertex is that vertex's weight:
    // e23 -> v1, e13 -> v2, e12 -> v3.
    static Barycentric ComputeBarycentric(float e12, float e23, float e13)
    {
        float sum = e12 + e23 + e13;
        return { e23 / sum, e13 / sum, e12 / sum };
    }

    // Interpolates any per-vertex attribute (depth, color, uv, normal, ...).
    // T needs operator*(float) and operator+(T), which float and Vector4 have.
    template<typename T>
    static T InterpolateAttribute(const Barycentric& b, const T& a1, const T& a2, const T& a3)
    {
        return a1 * b.alpha1 + a2 * b.alpha2 + a3 * b.alpha3;
    }

    static uint8_t ToByte(float v)
    {
        return static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    }

    // Maps alpha in [0,1] to an index into transparencyGradient (clamped to 0..gradientSize-1).
    static int AlphaToIndex(float alpha)
    {
        return std::clamp(static_cast<int>(alpha * gradientSize), 0, gradientSize - 1);
    }

    // Averages a pixel's samples. 
    void ResolvePixel(int x, int y, uint8_t rgb[3], float& alpha) const
    {
        float r = 0, g = 0, b = 0, a = 0;
        int covered = 0;
        const int base = (y * width + x) * sampleCount;
        for (int s = 0; s < sampleCount; ++s)
        {
            if (depthBuffer[base + s] == std::numeric_limits<float>::max())
            {
                continue; // never written this frame
            }
            const Vector4& c = sampleColor[base + s];
            r += c.x; g += c.y; b += c.z; a += c.w;
            ++covered;
        }
        if (covered == 0)
        {
            rgb[0] = rgb[1] = rgb[2] = 0;
            alpha = 0.0f;
            return;
        }
        rgb[0] = ToByte(r / covered);
        rgb[1] = ToByte(g / covered);
        rgb[2] = ToByte(b / covered);
        alpha = a / sampleCount;
    }

    // Writes the whole frame with a single fwrite. Each pixel is one character
    // chosen by alpha, drawn in its 24-bit ANSI foreground color.
    void Present()
    {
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
                ResolvePixel(x, y, rgb, alpha);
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
        out += "\x1b[0m";
        fwrite(out.data(), 1, out.size(), stdout);
        fflush(stdout);
    }

    void GetBoundingBox(const Vector4& v1, const Vector4& v2, const Vector4& v3, int& minX, int& minY, int& maxX, int& maxY)
    {
        minX = static_cast<int>(std::floor(std::min({v1.x, v2.x, v3.x})));
        minY = static_cast<int>(std::floor(std::min({v1.y, v2.y, v3.y})));
        maxX = static_cast<int>(std::ceil(std::max({v1.x, v2.x, v3.x})));
        maxY = static_cast<int>(std::ceil(std::max({v1.y, v2.y, v3.y})));
    }

    void ClearDepthBuffer()
    {
        std::fill_n(depthBuffer, width * height * sampleCount, std::numeric_limits<float>::max());
    }

    void ClearVertexBuffer()
    {
        memset(vertexBuffer, 0x00, sizeof(vertexBuffer));
    }
};

#endif
