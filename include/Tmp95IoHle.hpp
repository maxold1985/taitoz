#pragma once
#include <cstdint>
#include <array>

namespace tz {

struct TypeZeroInputState {
    bool coin1 = false;
    bool start1 = false;
    bool service = false;
    bool test = false;
    bool button1 = false;
    bool button2 = false;
    bool button3 = false;
    bool button4 = false;
    int16_t analogX = 0;
    int16_t analogY = 0;
};

class Tmp95IoHle {
public:
    void Reset();
    void SetInput(const TypeZeroInputState& input) { state = input; }
    const TypeZeroInputState& GetInput() const { return state; }
    uint32_t Read32(uint32_t offset) const;
    void Write32(uint32_t offset, uint32_t value);
private:
    TypeZeroInputState state{};
    mutable uint32_t coinCounter = 0;
    std::array<uint32_t, 64> regs{};
};

} // namespace tz
