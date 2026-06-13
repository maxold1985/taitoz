#pragma once
#include <cstdint>
#include <vector>

namespace tz {

class Nvram {
public:
    explicit Nvram(uint32_t bytes = 8192);
    void Reset(uint8_t fill = 0xff);
    bool Load(const char* path);
    bool Save(const char* path) const;
    uint8_t Read8(uint32_t offset) const;
    uint32_t Read32(uint32_t offset) const;
    void Write8(uint32_t offset, uint8_t value);
    void Write32(uint32_t offset, uint32_t value);
private:
    std::vector<uint8_t> data;
};

} // namespace tz
