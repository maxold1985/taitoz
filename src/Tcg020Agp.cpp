#include "Tcg020Agp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace tz {

static float edge(float ax,float ay,float bx,float by,float px,float py){ return (px-ax)*(by-ay)-(py-ay)*(bx-ax); }

Tcg020Agp::Tcg020Agp() { Reset(); }
void Tcg020Agp::Reset() {
    regs.fill(0);
    framebuffer.assign(WIDTH*HEIGHT,0xff101020u);
    depthbuffer.assign(WIDTH*HEIGHT,1.0e30f);
    texture.assign(64*64,0xffffffffu);
    textureSize=64; displayList.clear(); fifo.clear(); trace.clear(); stats=TcgStats{}; traceEnabled=true;
    regs[REG_CLEAR_COLOR>>2]=0xff101020u;
    regs[REG_CLIP_LR>>2]=(0u<<16)|(WIDTH-1u);
    regs[REG_CLIP_TB>>2]=(0u<<16)|(HEIGHT-1u);
    SetCheckerTexture(64,0xffffffffu,0xff3050ffu);
}

uint32_t Tcg020Agp::Read32(uint32_t offset) const {
    if ((offset>>2) < regs.size()) return regs[offset>>2];
    return 0;
}

void Tcg020Agp::Write32(uint32_t offset, uint32_t value) {
    ++stats.mmioWrites; Log("MMIO_WRITE",offset,value);
    switch(offset) {
    case REG_CLEAR_COLOR: regs[offset>>2]=value; break;
    case REG_TRACE_ENABLE: traceEnabled = (value!=0); regs[offset>>2]=value; break;
    case REG_DL_DATA: displayList.push_back(value); Log("DL_DATA",offset,value); break;
    case REG_DL_EXEC: ExecuteDisplayList(displayList); break;
    case REG_FIFO: fifo.push_back(value); ++stats.fifoWords; Log("FIFO",offset,value); break;
    default: if ((offset>>2)<regs.size()) regs[offset>>2]=value; break;
    }
}

void Tcg020Agp::Log(const char* kind, uint32_t offset, uint32_t value) {
    if (!traceEnabled) return;
    std::ostringstream ss; ss << kind << ",0x" << std::hex << offset << ",0x" << value; trace.push_back(ss.str());
}

void Tcg020Agp::Clear(uint32_t argb) {
    std::fill(framebuffer.begin(), framebuffer.end(), argb);
    std::fill(depthbuffer.begin(), depthbuffer.end(), 1.0e30f);
}

void Tcg020Agp::SetCheckerTexture(uint32_t size, uint32_t a, uint32_t b) {
    textureSize = std::max(2u,std::min(512u,size));
    texture.assign(textureSize*textureSize,0);
    for(uint32_t y=0;y<textureSize;y++) for(uint32_t x=0;x<textureSize;x++) {
        texture[y*textureSize+x] = (((x>>3)^(y>>3))&1) ? a : b;
    }
}

TcgVertex Tcg020Agp::DecodeFixedVertex(const uint32_t* w) const {
    TcgVertex v;
    v.x = int16_t(w[0] >> 16) + float(int16_t(w[0]&0xffff))/256.0f;
    v.y = int16_t(w[1] >> 16) + float(int16_t(w[1]&0xffff))/256.0f;
    v.z = float(w[2]) / 65536.0f;
    v.u = float(uint16_t(w[3] >> 16)) / 65535.0f;
    v.v = float(uint16_t(w[3] & 0xffff)) / 65535.0f;
    v.color = w[4];
    return v;
}

void Tcg020Agp::ExecuteDisplayList(const std::vector<uint32_t>& words) {
    ++stats.displayListExecs;
    size_t i=0;
    while(i < words.size()) {
        uint32_t cmd=words[i++];
        if(cmd==CMD_END) break;
        if(cmd==CMD_CLEAR && i<words.size()) { Clear(words[i++]); continue; }
        if(cmd==CMD_SET_CHECKER_TEXTURE && i+2<words.size()) { uint32_t size=words[i++], a=words[i++], b=words[i++]; SetCheckerTexture(size,a,b); continue; }
        if(cmd==CMD_TRI_FIXED && i+15<=words.size()) {
            TcgVertex a=DecodeFixedVertex(&words[i]); i+=5; TcgVertex b=DecodeFixedVertex(&words[i]); i+=5; TcgVertex c=DecodeFixedVertex(&words[i]); i+=5;
            DrawTriangle(a,b,c); continue;
        }
        if(cmd==CMD_QUAD_FIXED && i+20<=words.size()) {
            TcgVertex a=DecodeFixedVertex(&words[i]); i+=5; TcgVertex b=DecodeFixedVertex(&words[i]); i+=5; TcgVertex c=DecodeFixedVertex(&words[i]); i+=5; TcgVertex d=DecodeFixedVertex(&words[i]); i+=5;
            DrawQuad(a,b,c,d); continue;
        }
        break;
    }
}

uint32_t Tcg020Agp::SampleTexture(float u, float v) const {
    if(texture.empty()) return 0xffffffffu;
    u -= std::floor(u); v -= std::floor(v);
    int x = std::max(0,std::min(int(textureSize)-1,int(u*float(textureSize))));
    int y = std::max(0,std::min(int(textureSize)-1,int(v*float(textureSize))));
    return texture[y*int(textureSize)+x];
}

static uint32_t modulate(uint32_t tex, uint32_t color) {
    uint32_t tr=(tex>>16)&255,tg=(tex>>8)&255,tb=tex&255;
    uint32_t cr=(color>>16)&255,cg=(color>>8)&255,cb=color&255;
    return 0xff000000u | (((tr*cr)/255u)<<16) | (((tg*cg)/255u)<<8) | ((tb*cb)/255u);
}

void Tcg020Agp::RasterizeTriangle(TcgVertex a,TcgVertex b,TcgVertex c) {
    const float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);
    if(std::fabs(area)<1e-6f) return;
    uint32_t lr=regs[REG_CLIP_LR>>2], tb=regs[REG_CLIP_TB>>2];
    int clipL=int(lr>>16), clipR=int(lr&0xffff), clipT=int(tb>>16), clipB=int(tb&0xffff);
    int minX=std::max(clipL,int(std::floor(std::min({a.x,b.x,c.x}))));
    int maxX=std::min(clipR,int(std::ceil (std::max({a.x,b.x,c.x}))));
    int minY=std::max(clipT,int(std::floor(std::min({a.y,b.y,c.y}))));
    int maxY=std::min(clipB,int(std::ceil (std::max({a.y,b.y,c.y}))));
    for(int y=minY;y<=maxY;y++) for(int x=minX;x<=maxX;x++) {
        float px=x+0.5f, py=y+0.5f;
        float w0=edge(b.x,b.y,c.x,c.y,px,py)/area;
        float w1=edge(c.x,c.y,a.x,a.y,px,py)/area;
        float w2=edge(a.x,a.y,b.x,b.y,px,py)/area;
        if(w0>=0 && w1>=0 && w2>=0) {
            float z=w0*a.z+w1*b.z+w2*c.z;
            size_t idx=size_t(y)*WIDTH+size_t(x);
            if(z < depthbuffer[idx]) {
                depthbuffer[idx]=z;
                float u=w0*a.u+w1*b.u+w2*c.u, v=w0*a.v+w1*b.v+w2*c.v;
                framebuffer[idx]=modulate(SampleTexture(u,v),a.color);
                ++stats.pixels;
            }
        }
    }
}
void Tcg020Agp::DrawTriangle(const TcgVertex& a,const TcgVertex& b,const TcgVertex& c){ ++stats.triangles; RasterizeTriangle(a,b,c); }
void Tcg020Agp::DrawQuad(const TcgVertex& a,const TcgVertex& b,const TcgVertex& c,const TcgVertex& d){ ++stats.quads; DrawTriangle(a,b,c); DrawTriangle(a,c,d); }

bool Tcg020Agp::SavePPM(const char* path) const {
    std::ofstream f(path,std::ios::binary); if(!f) return false; f << "P6\n" << WIDTH << " " << HEIGHT << "\n255\n";
    for(uint32_t p:framebuffer){ unsigned char rgb[3]={(unsigned char)((p>>16)&255),(unsigned char)((p>>8)&255),(unsigned char)(p&255)}; f.write((char*)rgb,3); }
    return true;
}
bool Tcg020Agp::SaveDepthPGM(const char* path) const {
    std::ofstream f(path,std::ios::binary); if(!f) return false; f << "P5\n" << WIDTH << " " << HEIGHT << "\n255\n";
    for(float d:depthbuffer){ unsigned char v=(d>=1.0e20f)?0:(unsigned char)std::max(0,std::min(255,int(255.0f*(1.0f-d)))); f.write((char*)&v,1); }
    return true;
}
bool Tcg020Agp::SaveTraceCSV(const char* path) const { std::ofstream f(path); if(!f)return false; f << "kind,offset,value\n"; for(auto&s:trace) f << s << "\n"; return true; }

} // namespace tz
