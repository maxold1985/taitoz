#pragma once
#include "Ppc603eCore.hpp"
#include "TypeZeroMemoryMap.hpp"
#include <cstdint>
#include <vector>

namespace tz {

class TypeZeroMachine {
public:
    TypeZeroMachine();
    void Reset(uint32_t pc = 0x00000100u);
    void LoadHomebrewRom(const std::vector<uint8_t>& rom, uint32_t base = 0x00000000u);
    void RunInstructions(uint32_t count);
    void RunFrame(uint32_t cpuInstructions = 20000);
    Ppc603eCore& Cpu() { return cpu; }
    TypeZeroMemoryMap& Mem() { return mem; }
private:
    TypeZeroMemoryMap mem;
    Ppc603eCore cpu;
};

} // namespace tz
