#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace tz {

class AtaHdd {
public:
    static constexpr uint32_t SECTOR_SIZE = 512;
    explicit AtaHdd(uint32_t sectors = 4096);
    void Reset();
    bool LoadImage(const char* path);
    bool SaveImage(const char* path) const;
    uint32_t Read32(uint32_t offset);
    void Write32(uint32_t offset, uint32_t value);
    uint32_t SectorCount() const { return static_cast<uint32_t>(disk.size() / SECTOR_SIZE); }
private:
    void PrepareIdentify();
    void PrepareReadSector();
    void CommitWriteSector();
    std::vector<uint8_t> disk;
    std::vector<uint16_t> dataWords;
    uint32_t dataIndex = 0;
    uint8_t command = 0;
    uint8_t status = 0x40;
    uint8_t error = 0;
    uint8_t sectorCountReg = 1;
    uint32_t lba = 0;
};

} // namespace tz
