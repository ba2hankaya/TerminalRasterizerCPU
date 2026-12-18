#include "rasterizer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

Rasterizer::Rasterizer(int width, int height)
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

    ClearVertexBuffer();
    ClearDepthBuffer();
}

Rasterizer::~Rasterizer()
{
    delete [] depthBuffer;
}

void Rasterizer::NDCtoScreen(int sizeBuffer)
{
    for (int i = 0; i < sizeBuffer; i += 2)
    {
        vertexBuffer[i] = multiply(viewportMatrix, vertexBuffer[i]);
    }
}

void Rasterizer::DrawAllTriangles(int sizeBuffer)
{
    using clock = std::chrono::steady_clock;
    auto start = clock::now();
    ClearDepthBuffer();
    for (int i = 0; i  + 5 < sizeBuffer; i += 6)
    {
        DrawTriangle(vertexBuffer[i], vertexBuffer[i + 1], vertexBuffer[i + 2], vertexBuffer[i + 3], vertexBuffer[i + 4], vertexBuffer[i + 5]);
    }
    rasterMs = std::chrono::duration<double, std::milli>(clock::now() - start).count();
    ClearVertexBuffer();
}

double Rasterizer::GetRasterMs() const
{
    return rasterMs;
}

void Rasterizer::DrawTriangle(const Vector4& v1, const Vector4& color1, const Vector4& v2, const Vector4& color2, const Vector4& v3, const Vector4& color3)
{
    int minX, minY, maxX, maxY;
    GetBoundingBox(v1, v2, v3, minX, minY, maxX, maxY);
    MSAA(minX, minY, maxX, maxY, v1, v2, v3, color1, color2, color3);
}

void Rasterizer::CalculateSampleOffsets()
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

void Rasterizer::MSAA(int minx, int miny, int maxx, int maxy, const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& c1,const Vector4& c2,const Vector4& c3)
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

Rasterizer::Barycentric Rasterizer::ComputeBarycentric(float e12, float e23, float e13)
{
    float sum = e12 + e23 + e13;
    return { e23 / sum, e13 / sum, e12 / sum };
}

uint8_t Rasterizer::ToByte(float v)
{
    return static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

void Rasterizer::ResolvePixel(int x, int y, uint8_t rgb[3], float& alpha) const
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

void Rasterizer::GetBoundingBox(const Vector4& v1, const Vector4& v2, const Vector4& v3, int& minX, int& minY, int& maxX, int& maxY)
{
    minX = static_cast<int>(std::floor(std::min({v1.x, v2.x, v3.x})));
    minY = static_cast<int>(std::floor(std::min({v1.y, v2.y, v3.y})));
    maxX = static_cast<int>(std::ceil(std::max({v1.x, v2.x, v3.x})));
    maxY = static_cast<int>(std::ceil(std::max({v1.y, v2.y, v3.y})));
}

void Rasterizer::ClearDepthBuffer()
{
    std::fill_n(depthBuffer, width * height * sampleCount, std::numeric_limits<float>::max());
}

void Rasterizer::ClearVertexBuffer()
{
    std::fill(std::begin(vertexBuffer), std::end(vertexBuffer), Vector4());
}
