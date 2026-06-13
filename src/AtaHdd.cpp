#include "AtaHdd.hpp"
#include "Endian.hpp"
#include <fstream>
#include <algorithm>
namespace tz {
AtaHdd::AtaHdd(uint32_t sectors): disk(size_t(sectors)*SECTOR_SIZE,0) { Reset(); }
void AtaHdd::Reset(){ dataWords.clear(); dataIndex=0; command=0; status=0x40; error=0; sectorCountReg=1; lba=0; }
bool AtaHdd::LoadImage(const char* path){ std::ifstream f(path,std::ios::binary); if(!f)return false; disk.assign(std::istreambuf_iterator<char>(f),{}); if(disk.size()%SECTOR_SIZE) disk.resize(((disk.size()/SECTOR_SIZE)+1)*SECTOR_SIZE); return true; }
bool AtaHdd::SaveImage(const char* path) const{ std::ofstream f(path,std::ios::binary); if(!f)return false; f.write((const char*)disk.data(),std::streamsize(disk.size())); return true; }
void AtaHdd::PrepareIdentify(){ dataWords.assign(256,0); dataWords[0]=0x0040; dataWords[1]=0x3fff; dataWords[3]=16; dataWords[6]=63; const char* model="TYPEZERO HOMEbrew ATA HLE"; for(int i=0;model[i]&&i<40;i++){ size_t w=27+i/2; if(i&1)dataWords[w]|=uint8_t(model[i]); else dataWords[w]|=uint16_t(uint8_t(model[i]))<<8; } uint32_t sectors=SectorCount(); dataWords[60]=uint16_t(sectors); dataWords[61]=uint16_t(sectors>>16); dataIndex=0; status=0x58; }
void AtaHdd::PrepareReadSector(){ dataWords.assign(256,0); size_t off=size_t(lba%SectorCount())*SECTOR_SIZE; for(size_t i=0;i<256;i++) dataWords[i]=(uint16_t(disk[off+i*2])<<8)|disk[off+i*2+1]; dataIndex=0; status=0x58; }
void AtaHdd::CommitWriteSector(){ size_t off=size_t(lba%SectorCount())*SECTOR_SIZE; for(size_t i=0;i<256 && i<dataWords.size();i++){ disk[off+i*2]=uint8_t(dataWords[i]>>8); disk[off+i*2+1]=uint8_t(dataWords[i]); } status=0x50; }
uint32_t AtaHdd::Read32(uint32_t offset){ switch(offset){ case 0x00: { uint16_t lo=dataIndex<dataWords.size()?dataWords[dataIndex++]:0; uint16_t hi=dataIndex<dataWords.size()?dataWords[dataIndex++]:0; if(dataIndex>=dataWords.size())status=0x50; return (uint32_t(lo)<<16)|hi; } case 0x04: return error; case 0x08: return sectorCountReg; case 0x0c: return lba; case 0x1c: return status; default:return 0; } }
void AtaHdd::Write32(uint32_t offset,uint32_t value){ switch(offset){ case 0x00: dataWords.push_back(uint16_t(value>>16)); dataWords.push_back(uint16_t(value)); if(dataWords.size()>=256)CommitWriteSector(); break; case 0x08: sectorCountReg=uint8_t(value); break; case 0x0c: lba=value; break; case 0x1c: command=uint8_t(value); if(command==0xec)PrepareIdentify(); else if(command==0x20)PrepareReadSector(); else if(command==0x30){dataWords.clear(); status=0x58;} break; default: break; } }
}
