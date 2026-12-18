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

    std::vector<uint8_t> colorBuffer; // RGB, 3 bytes per pixel
    std::vector<float> alphaBuffer;   // alpha per pixel, selects the printed character

    public:
    Vector4 vertexBuffer[20000]; // Assuming a maximum of 20000 vertices
    float* depthBuffer;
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

        depthBuffer = new float[width * height];

        colorBuffer.assign(width * height * 3, 0);
        alphaBuffer.assign(width * height, 0.0f);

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
        ClearScreen();
        for (int i = 0; i  + 5 < sizeBuffer; i += 6)
        {
            DrawTriangle(vertexBuffer[i], vertexBuffer[i + 1], vertexBuffer[i + 2], vertexBuffer[i + 3], vertexBuffer[i + 4], vertexBuffer[i + 5]);
        }
        ClearVertexBuffer();
        ClearDepthBuffer();
        Present();
    }

    private:
    void DrawTriangle(const Vector4& v1, const Vector4& color1, const Vector4& v2, const Vector4& color2, const Vector4& v3, const Vector4& color3)
    {
        int minX, minY, maxX, maxY;
        GetBoundingBox(v1, v2, v3, minX, minY, maxX, maxY);
        MSAA(minX, minY, maxX, maxY, v1, v2, v3, color1, color2, color3);
    }

    void MSAA(const int& minx, const int& miny, const int& maxx, const int& maxy, const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& c1,const Vector4& c2,const Vector4& c3)
    {

        for(int x = minx; x <= maxx; x += 1)
        {
            for(int y = miny; y <= maxy; y += 1)
            {
                float centerX = x + 0.5f;
                float centerY = y + 0.5f;

                float edge12 = (v2.x - v1.x) * (centerY - v1.y) - (v2.y - v1.y) * (centerX - v1.x);
                float edge23 = (v3.x - v2.x) * (centerY - v2.y) - (v3.y - v2.y) * (centerX - v2.x);
                float edge13 = (v1.x - v3.x) * (centerY - v3.y) - (v1.y - v3.y) * (centerX - v3.x);

                if(edge12 <= 0 && edge23 <= 0 && edge13 <= 0)
                {
                    edge12 = -edge12;
                    edge23 = -edge23;
                    edge13 = -edge13;
                }

                if(edge12 >= 0 && edge23 >= 0 && edge13 >= 0)
                {
                    int screenX = static_cast<int>(x);
                    int screenY = static_cast<int>(y);

                    if(screenX >= 0 && screenX < width && screenY >= 0 && screenY < height)
                    {
                        Barycentric bary = ComputeBarycentric(edge12, edge23, edge13);
                        float depth = InterpolateAttribute(bary, v1.z, v2.z, v3.z);
                        if(depthBuffer[y * width + x] > depth)
                        {
                            Vector4 color = InterpolateAttribute(bary, c1, c2, c3);
                            uint8_t* pixel = &colorBuffer[(y * width + x) * 3];
                            pixel[0] = ToByte(color.x);
                            pixel[1] = ToByte(color.y);
                            pixel[2] = ToByte(color.z);
                            alphaBuffer[y * width + x] = color.w;
                            depthBuffer[y * width + x] = depth;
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
                const uint8_t* p = &colorBuffer[(y * width + x) * 3];
                if (p[0] != lastR || p[1] != lastG || p[2] != lastB)
                {
                    int n = snprintf(buf, sizeof(buf), "\x1b[38;2;%d;%d;%dm", p[0], p[1], p[2]);
                    out.append(buf, n);
                    lastR = p[0]; lastG = p[1]; lastB = p[2];
                }
                out += transparencyGradient[AlphaToIndex(alphaBuffer[y * width + x])];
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

    void ClearScreen()
    {
        std::fill(colorBuffer.begin(), colorBuffer.end(), 0);
        std::fill(alphaBuffer.begin(), alphaBuffer.end(), 0.0f);
    }

    void ClearDepthBuffer()
    {
        std::fill_n(depthBuffer, width * height, std::numeric_limits<float>::max());
    }

    void ClearVertexBuffer()
    {
        memset(vertexBuffer, 0x00, sizeof(vertexBuffer));
    }
};

#endif
