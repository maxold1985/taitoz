#include "Debugger.hpp"
#include <filesystem>
#include <iomanip>
namespace tz {
void TypeZeroDebugger::BeginCpuTrace(const char* path){ cpuTrace.open(path); if(cpuTrace)cpuTrace<<"pc,op,lr,ctr,cr,xer,msr\n"; }
void TypeZeroDebugger::TraceCpu(const Ppc603eCore& cpu,uint32_t op){ if(!cpuTrace)return; auto&s=cpu.State(); cpuTrace<<std::hex<<s.pc<<","<<op<<","<<s.lr<<","<<s.ctr<<","<<s.cr<<","<<s.xer<<","<<s.msr<<"\n"; }
void TypeZeroDebugger::EndCpuTrace(){ if(cpuTrace)cpuTrace.close(); }
bool TypeZeroDebugger::DumpMemoryHex(const char* path,const uint8_t* data,uint32_t size,uint32_t base) const{ std::ofstream f(path); if(!f)return false; for(uint32_t i=0;i<size;i+=16){ f<<std::hex<<std::setw(8)<<std::setfill('0')<<(base+i)<<": "; for(uint32_t j=0;j<16&&i+j<size;j++) f<<std::setw(2)<<int(data[i+j])<<" "; f<<"\n";} return true; }
bool TypeZeroDebugger::DumpSnapshot(const char* dir,const Ppc603eCore&,const TypeZeroMemoryMap& mem) const{ std::filesystem::create_directories(dir); std::string d=dir; mem.Video().SavePPM((d+"/framebuffer.ppm").c_str()); mem.Video().SaveDepthPGM((d+"/depth.pgm").c_str()); mem.Video().SaveTraceCSV((d+"/gpu_trace.csv").c_str()); return true; }
}
