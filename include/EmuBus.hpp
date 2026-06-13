#pragma once
#include <cstdint>

namespace tz {

class EmuBus {
public:
    virtual ~EmuBus() = default;
    virtual uint8_t  Read8(uint32_t ea) = 0;
    virtual uint16_t Read16(uint32_t ea) = 0;
    virtual uint32_t Read32(uint32_t ea) = 0;
    virtual void Write8(uint32_t ea, uint8_t value) = 0;
    virtual void Write16(uint32_t ea, uint16_t value) = 0;
    virtual void Write32(uint32_t ea, uint32_t value) = 0;
};

} // namespace tz
