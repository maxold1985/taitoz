#include "TypeZeroMachine.hpp"
#include "HomebrewAssembler.hpp"
#include <cstdio>
int main(){
    tz::HomebrewAssembler a;
    a.Lis(3,0x1000);      // r3 = RAM base
    a.Lis(4,0x1234); a.Ori(4,4,0x5678);
    a.Stw(4,3,0);
    a.Lwz(5,3,0);
    a.HaltLoop();
    tz::TypeZeroMachine m; auto rom=a.ToRom(); m.LoadHomebrewRom(rom,0x100); m.Reset(0x100); m.RunInstructions(8);
    uint32_t r5=m.Cpu().State().gpr[5];
    std::printf("r5=%08X\n",r5);
    return r5==0x12345678u?0:1;
}
