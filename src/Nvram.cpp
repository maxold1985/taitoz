#include "Nvram.hpp"
#include "Endian.hpp"
#include <fstream>
namespace tz {
Nvram::Nvram(uint32_t bytes): data(bytes,0xff) {}
void Nvram::Reset(uint8_t fill){ std::fill(data.begin(),data.end(),fill); }
bool Nvram::Load(const char* path){ std::ifstream f(path,std::ios::binary); if(!f)return false; data.assign(std::istreambuf_iterator<char>(f),{}); return true; }
bool Nvram::Save(const char* path) const{ std::ofstream f(path,std::ios::binary); if(!f)return false; f.write((const char*)data.data(),std::streamsize(data.size())); return true; }
uint8_t Nvram::Read8(uint32_t o) const{ return data.empty()?0xff:data[o%data.size()]; }
uint32_t Nvram::Read32(uint32_t o) const{ uint8_t b[4]={Read8(o),Read8(o+1),Read8(o+2),Read8(o+3)}; return read_be32(b); }
void Nvram::Write8(uint32_t o,uint8_t v){ if(!data.empty())data[o%data.size()]=v; }
void Nvram::Write32(uint32_t o,uint32_t v){ uint8_t b[4]; write_be32(b,v); for(int i=0;i<4;i++)Write8(o+i,b[i]); }
}
