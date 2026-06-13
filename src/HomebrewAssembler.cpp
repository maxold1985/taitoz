#include "HomebrewAssembler.hpp"
#include "Endian.hpp"
#include "Tcg020Agp.hpp"
namespace tz {
void HomebrewAssembler::Emit(uint32_t op){ words.push_back(op); }
void HomebrewAssembler::Li(int rd,int16_t imm){ Addi(rd,0,imm); }
void HomebrewAssembler::Lis(int rd,int16_t imm){ Emit((15u<<26)|(uint32_t(rd)<<21)|uint16_t(imm)); }
void HomebrewAssembler::Ori(int ra,int rs,uint16_t imm){ Emit((24u<<26)|(uint32_t(rs)<<21)|(uint32_t(ra)<<16)|imm); }
void HomebrewAssembler::Addi(int rd,int ra,int16_t imm){ Emit((14u<<26)|(uint32_t(rd)<<21)|(uint32_t(ra)<<16)|uint16_t(imm)); }
void HomebrewAssembler::Stw(int rs,int ra,int16_t d){ Emit((36u<<26)|(uint32_t(rs)<<21)|(uint32_t(ra)<<16)|uint16_t(d)); }
void HomebrewAssembler::Lwz(int rd,int ra,int16_t d){ Emit((32u<<26)|(uint32_t(rd)<<21)|(uint32_t(ra)<<16)|uint16_t(d)); }
void HomebrewAssembler::B(int32_t disp,bool link){ Emit((18u<<26)|(uint32_t(disp)&0x03fffffcu)|(link?1u:0u)); }
void HomebrewAssembler::Blr(){ Emit(0x4e800020u); }
void HomebrewAssembler::HaltLoop(){ B(0,false); }
std::vector<uint8_t> HomebrewAssembler::ToRom(uint32_t) const{ std::vector<uint8_t> out; for(uint32_t w:words)append_be32(out,w); return out; }

static uint32_t fx(float v){ int whole=int(v); int frac=int((v-float(whole))*256.0f); return (uint32_t(uint16_t(int16_t(whole)))<<16)|uint16_t(int16_t(frac)); }
static uint32_t uv(float u,float v){ return (uint32_t(uint16_t(u*65535.0f))<<16)|uint16_t(v*65535.0f); }
static void vtx(std::vector<uint32_t>& dl,float x,float y,float z,float u,float v,uint32_t c){ dl.push_back(fx(x));dl.push_back(fx(y));dl.push_back(uint32_t(z*65536.0f));dl.push_back(uv(u,v));dl.push_back(c); }
std::vector<uint32_t> BuildTexturedCubeDisplayList(){ std::vector<uint32_t> dl; dl.push_back(Tcg020Agp::CMD_CLEAR); dl.push_back(0xff101020u); dl.push_back(Tcg020Agp::CMD_SET_CHECKER_TEXTURE); dl.push_back(64); dl.push_back(0xffffffffu); dl.push_back(0xff50a0ffu); dl.push_back(Tcg020Agp::CMD_QUAD_FIXED); vtx(dl,180,130,0.45f,0,0,0xffffffffu); vtx(dl,430,150,0.45f,1,0,0xffffffffu); vtx(dl,410,340,0.45f,1,1,0xffffffffu); vtx(dl,160,320,0.45f,0,1,0xffffffffu); dl.push_back(Tcg020Agp::CMD_QUAD_FIXED); vtx(dl,240,80,0.30f,0,0,0xffe0e0e0u); vtx(dl,500,110,0.30f,1,0,0xffe0e0e0u); vtx(dl,430,150,0.45f,1,1,0xffe0e0e0u); vtx(dl,180,130,0.45f,0,1,0xffe0e0e0u); dl.push_back(Tcg020Agp::CMD_END); return dl; }
std::vector<uint8_t> BuildTriangleDisplayListHomebrewRom(){ HomebrewAssembler a; // CPU writes a few regs only; host demo also executes DL directly.
    a.Lis(3,0x4000); a.Lis(4,0xff10); a.Ori(4,4,0x1020); a.Stw(4,3,Tcg020Agp::REG_CLEAR_COLOR); a.HaltLoop(); return a.ToRom(); }
}
