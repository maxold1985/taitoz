#pragma once
#include "EmuBus.hpp"
#include "Tcg020Agp.hpp"
#include "Tmp95IoHle.hpp"
#include "AtaHdd.hpp"
#include "Nvram.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace tz {

class TypeZeroMemoryMap final : public EmuBus {
public:
    TypeZeroMemoryMap();
    void Reset();
    void LoadRom(const std::vector<uint8_t>& bytes, uint32_t base = 0x00000000u);

    uint8_t  Read8(uint32_t ea) override;
    uint16_t Read16(uint32_t ea) override;
    uint32_t Read32(uint32_t ea) override;
    void Write8(uint32_t ea, uint8_t value) override;
    void Write16(uint32_t ea, uint16_t value) override;
    void Write32(uint32_t ea, uint32_t value) override;

    Tcg020Agp& Video() { return video; }
    const Tcg020Agp& Video() const { return video; }
    Tmp95IoHle& Io() { return io; }
    const Tmp95IoHle& Io() const { return io; }
    AtaHdd& Hdd() { return hdd; }
    const AtaHdd& Hdd() const { return hdd; }
    Nvram& Battery() { return nvram; }
    const Nvram& Battery() const { return nvram; }
    const std::vector<std::string>& UnknownLog() const { return unknownLog; }

    std::vector<uint8_t>& Ram() { return ram; }

private:
    uint8_t ReadFlat8(uint32_t ea) const;
    void WriteFlat8(uint32_t ea, uint8_t value);
    void LogUnknown(const char* op, uint32_t ea, uint32_t value);

private:
    std::vector<uint8_t> rom;
    uint32_t romBase = 0;
    std::vector<uint8_t> ram;
    Tcg020Agp video;
    Tmp95IoHle io;
    AtaHdd hdd;
    Nvram nvram;
    std::vector<std::string> unknownLog;
};

} // namespace tz
