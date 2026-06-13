#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace tz {

struct TcgVertex {
    float x = 0, y = 0, z = 0, u = 0, v = 0;
    uint32_t color = 0xffffffffu;
};

struct TcgStats {
    uint64_t mmioWrites = 0;
    uint64_t fifoWords = 0;
    uint64_t displayListExecs = 0;
    uint64_t triangles = 0;
    uint64_t quads = 0;
    uint64_t pixels = 0;
};

class Tcg020Agp {
public:
    static constexpr int WIDTH = 640;
    static constexpr int HEIGHT = 480;

    enum Reg : uint32_t {
        REG_CONTROL = 0x0000,
        REG_STATUS = 0x0004,
        REG_CLEAR_COLOR = 0x0008,
        REG_VIEW_X = 0x0010,
        REG_VIEW_Y = 0x0014,
        REG_CLIP_LR = 0x0020,
        REG_CLIP_TB = 0x0024,
        REG_CULL_MODE = 0x0030,
        REG_BLEND_MODE = 0x0034,
        REG_FIFO = 0x0100,
        REG_DL_ADDR = 0x0200,
        REG_DL_SIZE = 0x0204,
        REG_DL_DATA = 0x0208,
        REG_DL_EXEC = 0x020c,
        REG_TRACE_ENABLE = 0x0300,
    };

    enum Cmd : uint32_t {
        CMD_END = 0xffffffffu,
        CMD_CLEAR = 0x10000001u,
        CMD_SET_CHECKER_TEXTURE = 0x10000002u,
        CMD_TRI_FIXED = 0x20000001u,
        CMD_QUAD_FIXED = 0x20000002u,
    };

    Tcg020Agp();
    void Reset();
    uint32_t Read32(uint32_t offset) const;
    void Write32(uint32_t offset, uint32_t value);

    void ExecuteDisplayList(const std::vector<uint32_t>& words);
    void Clear(uint32_t argb);
    void SetCheckerTexture(uint32_t size, uint32_t colorA, uint32_t colorB);
    void DrawTriangle(const TcgVertex& a, const TcgVertex& b, const TcgVertex& c);
    void DrawQuad(const TcgVertex& a, const TcgVertex& b, const TcgVertex& c, const TcgVertex& d);

    const std::vector<uint32_t>& Framebuffer() const { return framebuffer; }
    const std::vector<float>& Depthbuffer() const { return depthbuffer; }
    const std::vector<uint32_t>& Texture() const { return texture; }
    const std::vector<std::string>& Trace() const { return trace; }
    const TcgStats& Stats() const { return stats; }

    bool SavePPM(const char* path) const;
    bool SaveDepthPGM(const char* path) const;
    bool SaveTraceCSV(const char* path) const;

private:
    TcgVertex DecodeFixedVertex(const uint32_t* words) const;
    uint32_t SampleTexture(float u, float v) const;
    void RasterizeTriangle(TcgVertex a, TcgVertex b, TcgVertex c);
    void Log(const char* kind, uint32_t offset, uint32_t value);

private:
    std::array<uint32_t, 256> regs{};
    std::vector<uint32_t> framebuffer;
    std::vector<float> depthbuffer;
    std::vector<uint32_t> texture;
    uint32_t textureSize = 64;
    std::vector<uint32_t> displayList;
    std::vector<uint32_t> fifo;
    std::vector<std::string> trace;
    TcgStats stats{};
    bool traceEnabled = true;
};

} // namespace tz
