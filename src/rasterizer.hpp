#ifndef RASTERIZERDEF
#define RASTERIZERDEF

#include "mat4.hpp"
#include "operations.hpp"
#include <cstdint>
#include <string>
#include <vector>

class Rasterizer
{
    private:
    int width;
    int height;

    Matrix4x4 viewportMatrix;

    // Alpha -> character ramp used by Present(), from empty to a full block.
    // Entries are UTF-8 strings because the last glyph is multi-byte.
    static constexpr int gradientSize = 16;
    const char* transparencyGradient[gradientSize] = {
        " ", ".", ";", "|", "~", "[", "%", "+",
        "?", "=", "*", "&", "@", "#", "$", "\u2588"
    };

    //Samples per pixel for MSAA
    static constexpr int sampleCount = 4;
    static_assert(sampleCount > 0 && (sampleCount & (sampleCount - 1)) == 0, "sampleCount must be a power of two");
    float sampleOffsets[sampleCount][2];
    std::vector<Vector4> sampleColor; // width * height * sampleCount

    std::vector<std::string> overlayLines;
    double rasterMs = 0;
    double presentMs = 0;

    public:
    Vector4 vertexBuffer[20000]; // Assuming a maximum of 20000 vertices
    float* depthBuffer; // one depth per sample: width * height * sampleCount
    Rasterizer(int width, int height);

    ~Rasterizer();

    Rasterizer(const Rasterizer&) = delete;
    Rasterizer& operator=(const Rasterizer&) = delete;

    void NDCtoScreen(int sizeBuffer);

    void DrawAllTriangles(int sizeBuffer);

    // Text drawn over the bottom-right corner of every frame (one string per line, ASCII only).
    void SetOverlay(const std::vector<std::string>& lines);

    // Time spent rasterizing and writing the terminal output in the last DrawAllTriangles call.
    double GetRasterMs() const;
    double GetPresentMs() const;

    private:
    void DrawTriangle(const Vector4& v1, const Vector4& color1, const Vector4& v2, const Vector4& color2, const Vector4& v3, const Vector4& color3);

    // Computes sampleOffsets for sampleCount samples.
    void CalculateSampleOffsets();

    // Tests each of the pixel's samples against the triangle. Covered samples that
    // pass the depth test store their own interpolated depth and color.
    void MSAA(const int& minx, const int& miny, const int& maxx, const int& maxy, const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& c1,const Vector4& c2,const Vector4& c3);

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

    // Maps alpha in [0,1] to an index into transparencyGradient (clamped to 0..gradientSize-1).
    static int AlphaToIndex(float alpha);

    // Averages a pixel's samples. 
    void ResolvePixel(int x, int y, uint8_t rgb[3], float& alpha) const;

    // Writes the whole frame with a single fwrite. Each pixel is one character
    // chosen by alpha, drawn in its 24-bit ANSI foreground color.
    void Present();

    void GetBoundingBox(const Vector4& v1, const Vector4& v2, const Vector4& v3, int& minX, int& minY, int& maxX, int& maxY);

    void ClearDepthBuffer();

    void ClearVertexBuffer();
};

#endif
