#include "TypeZeroMachine.hpp"
namespace tz {
TypeZeroMachine::TypeZeroMachine(): mem(), cpu(mem) {}
void TypeZeroMachine::Reset(uint32_t pc){ mem.Reset(); cpu.Reset(pc); }
void TypeZeroMachine::LoadHomebrewRom(const std::vector<uint8_t>& rom,uint32_t base){ mem.LoadRom(rom,base); }
void TypeZeroMachine::RunInstructions(uint32_t count){ cpu.Run(count); }
void TypeZeroMachine::RunFrame(uint32_t cpuInstructions){ cpu.Run(cpuInstructions); }
}
