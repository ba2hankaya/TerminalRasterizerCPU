#ifndef RASTERIZERDEF
#define RASTERIZERDEF

#include "mat4.hpp"
#include "operations.hpp"
#include <cstdint>
#include <vector>

class Rasterizer
{
    public:
    //Samples per pixel for MSAA
    static constexpr int sampleCount = 4;
    static_assert(sampleCount > 0 && (sampleCount & (sampleCount - 1)) == 0, "sampleCount must be a power of two");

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
    static Barycentric ComputeBarycentric(float e12, float e23, float e13);

    // Interpolates any per-vertex attribute (depth, color, uv, normal, ...).
    // T needs operator*(float) and operator+(T), which float and Vector4 have.
    template<typename T>
    static T InterpolateAttribute(const Barycentric& b, const T& a1, const T& a2, const T& a3)
    {
        return a1 * b.alpha1 + a2 * b.alpha2 + a3 * b.alpha3;
    }

    static uint8_t ToByte(float v);

    static constexpr int vertexBufferSize = 20000; // Assuming a maximum of 20000 vertices
    Vector4 vertexBuffer[vertexBufferSize];
    float* depthBuffer; // one depth per sample: width * height * sampleCount
    Rasterizer(int width, int height);

    ~Rasterizer();

    Rasterizer(const Rasterizer&) = delete;
    Rasterizer& operator=(const Rasterizer&) = delete;

    void NDCtoScreen(int sizeBuffer);

    // Rasterizes into the sample buffers only; nothing is printed. The result stays
    // readable through ResolvePixel() until the next call.
    void DrawAllTriangles(int sizeBuffer);

    int GetWidth() const;
    int GetHeight() const;

    // Position of a sample inside the pixel, (0,0) = top-left corner.
    void GetSampleOffset(int sample, float& x, float& y) const;

    // Averages a pixel's samples. 
    void ResolvePixel(int x, int y, uint8_t rgb[3], float& alpha) const;

    // Time spent rasterizing in the last DrawAllTriangles call.
    double GetRasterMs() const;

    private:
    int width;
    int height;

    Matrix4x4 viewportMatrix;

    float sampleOffsets[sampleCount][2];
    std::vector<Vector4> sampleColor; // width * height * sampleCount

    double rasterMs = 0;

    void DrawTriangle(const Vector4& v1, const Vector4& color1, const Vector4& v2, const Vector4& color2, const Vector4& v3, const Vector4& color3);

    // Computes sampleOffsets for sampleCount samples.
    void CalculateSampleOffsets();

    // Tests each of the pixel's samples against the triangle. Covered samples that
    // pass the depth test store their own interpolated depth and color.
    void MSAA(int minx, int miny, int maxx, int maxy, const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& c1,const Vector4& c2,const Vector4& c3);

    void GetBoundingBox(const Vector4& v1, const Vector4& v2, const Vector4& v3, int& minX, int& minY, int& maxX, int& maxY);

    void ClearDepthBuffer();

    void ClearVertexBuffer();
};

inline int Rasterizer::GetWidth() const
{
    return width;
}

inline int Rasterizer::GetHeight() const
{
    return height;
}

inline void Rasterizer::GetSampleOffset(int sample, float& x, float& y) const
{
    x = sampleOffsets[sample][0];
    y = sampleOffsets[sample][1];
}

#endif
