#include "Tmp95IoHle.hpp"
namespace tz {
void Tmp95IoHle::Reset(){ state=TypeZeroInputState{}; coinCounter=0; regs.fill(0); }
uint32_t Tmp95IoHle::Read32(uint32_t offset) const {
    switch(offset) {
    case 0x00: {
        uint32_t v=0;
        if(state.coin1) v|=1u<<0; if(state.start1) v|=1u<<1; if(state.service) v|=1u<<2; if(state.test) v|=1u<<3;
        if(state.button1) v|=1u<<8; if(state.button2) v|=1u<<9; if(state.button3) v|=1u<<10; if(state.button4) v|=1u<<11;
        return v;
    }
    case 0x04: return uint16_t(state.analogX) | (uint32_t(uint16_t(state.analogY))<<16);
    case 0x08: return coinCounter;
    default: return regs[(offset>>2)&63];
    }
}
void Tmp95IoHle::Write32(uint32_t offset,uint32_t value){ regs[(offset>>2)&63]=value; if(offset==0x0c) coinCounter+=value&1u; }
}
