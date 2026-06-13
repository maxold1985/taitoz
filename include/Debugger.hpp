#pragma once
#include "Ppc603eCore.hpp"
#include "TypeZeroMemoryMap.hpp"
#include <cstdint>
#include <fstream>
#include <string>

namespace tz {

class TypeZeroDebugger {
public:
    void BeginCpuTrace(const char* path);
    void TraceCpu(const Ppc603eCore& cpu, uint32_t op);
    void EndCpuTrace();
    bool DumpMemoryHex(const char* path, const uint8_t* data, uint32_t size, uint32_t base = 0) const;
    bool DumpSnapshot(const char* directory, const Ppc603eCore& cpu, const TypeZeroMemoryMap& mem) const;
private:
    std::ofstream cpuTrace;
};

} // namespace tz
