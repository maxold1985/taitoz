#pragma once
#include <cstdint>
#include <vector>

namespace tz {

class HomebrewAssembler {
public:
    void Emit(uint32_t op);
    void Li(int rd, int16_t imm);
    void Lis(int rd, int16_t imm);
    void Ori(int ra, int rs, uint16_t imm);
    void Addi(int rd, int ra, int16_t imm);
    void Stw(int rs, int ra, int16_t d);
    void Lwz(int rd, int ra, int16_t d);
    void B(int32_t byteDisplacement, bool link = false);
    void Blr();
    void HaltLoop();
    const std::vector<uint32_t>& Words() const { return words; }
    std::vector<uint8_t> ToRom(uint32_t loadAddress = 0) const;
private:
    std::vector<uint32_t> words;
};

std::vector<uint8_t> BuildTriangleDisplayListHomebrewRom();
std::vector<uint32_t> BuildTexturedCubeDisplayList();

} // namespace tz
