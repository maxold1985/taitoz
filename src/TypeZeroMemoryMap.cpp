#include "TypeZeroMemoryMap.hpp"
#include "Endian.hpp"
#include <cstdio>
#include <sstream>
namespace tz {
static constexpr uint32_t RAM_BASE=0x10000000u, RAM_SIZE=32u*1024u*1024u;
static constexpr uint32_t VIDEO_BASE=0x40000000u;
static constexpr uint32_t IO_BASE=0x50000000u;
static constexpr uint32_t ATA_BASE=0x60000000u;
static constexpr uint32_t NVRAM_BASE=0x70000000u;
TypeZeroMemoryMap::TypeZeroMemoryMap(): rom(2*1024*1024,0), ram(RAM_SIZE,0), hdd(4096), nvram(8192) {}
void TypeZeroMemoryMap::Reset(){ std::fill(ram.begin(),ram.end(),0); video.Reset(); io.Reset(); hdd.Reset(); nvram.Reset(); unknownLog.clear(); }
void TypeZeroMemoryMap::LoadRom(const std::vector<uint8_t>& bytes,uint32_t base){ rom=bytes; romBase=base; if(rom.empty())rom.resize(4,0); }
uint8_t TypeZeroMemoryMap::ReadFlat8(uint32_t ea) const{ if(ea>=romBase && ea<romBase+rom.size())return rom[ea-romBase]; if(ea>=RAM_BASE && ea<RAM_BASE+ram.size())return ram[ea-RAM_BASE]; return 0xff; }
void TypeZeroMemoryMap::WriteFlat8(uint32_t ea,uint8_t v){ if(ea>=RAM_BASE && ea<RAM_BASE+ram.size())ram[ea-RAM_BASE]=v; }
uint8_t TypeZeroMemoryMap::Read8(uint32_t ea){ return ReadFlat8(ea); }
uint16_t TypeZeroMemoryMap::Read16(uint32_t ea){ uint8_t b[2]={Read8(ea),Read8(ea+1)}; return read_be16(b); }
uint32_t TypeZeroMemoryMap::Read32(uint32_t ea){ if(ea>=VIDEO_BASE&&ea<VIDEO_BASE+0x10000)return video.Read32(ea-VIDEO_BASE); if(ea>=IO_BASE&&ea<IO_BASE+0x10000)return io.Read32(ea-IO_BASE); if(ea>=ATA_BASE&&ea<ATA_BASE+0x10000)return hdd.Read32(ea-ATA_BASE); if(ea>=NVRAM_BASE&&ea<NVRAM_BASE+0x10000)return nvram.Read32(ea-NVRAM_BASE); uint8_t b[4]={Read8(ea),Read8(ea+1),Read8(ea+2),Read8(ea+3)}; return read_be32(b); }
void TypeZeroMemoryMap::Write8(uint32_t ea,uint8_t v){ WriteFlat8(ea,v); }
void TypeZeroMemoryMap::Write16(uint32_t ea,uint16_t v){ uint8_t b[2]; write_be16(b,v); Write8(ea,b[0]); Write8(ea+1,b[1]); }
void TypeZeroMemoryMap::Write32(uint32_t ea,uint32_t v){ if(ea>=VIDEO_BASE&&ea<VIDEO_BASE+0x10000){video.Write32(ea-VIDEO_BASE,v);return;} if(ea>=IO_BASE&&ea<IO_BASE+0x10000){io.Write32(ea-IO_BASE,v);return;} if(ea>=ATA_BASE&&ea<ATA_BASE+0x10000){hdd.Write32(ea-ATA_BASE,v);return;} if(ea>=NVRAM_BASE&&ea<NVRAM_BASE+0x10000){nvram.Write32(ea-NVRAM_BASE,v);return;} uint8_t b[4]; write_be32(b,v); for(int i=0;i<4;i++)Write8(ea+i,b[i]); }
void TypeZeroMemoryMap::LogUnknown(const char* op,uint32_t ea,uint32_t value){ std::ostringstream ss; ss<<op<<" 0x"<<std::hex<<ea<<" = 0x"<<value; unknownLog.push_back(ss.str()); }
}
