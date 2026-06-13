#include "TypeZeroMachine.hpp"
#include "HomebrewAssembler.hpp"
#include "Debugger.hpp"
#include <cstdio>

int main() {
    tz::TypeZeroMachine m;
    auto rom = tz::BuildTriangleDisplayListHomebrewRom();
    m.LoadHomebrewRom(rom, 0x00000100);
    m.Reset(0x00000100);
    m.RunInstructions(8);

    auto dl = tz::BuildTexturedCubeDisplayList();
    m.Mem().Video().ExecuteDisplayList(dl);
    m.Mem().Video().SavePPM("typezero_part11_cube.ppm");
    m.Mem().Video().SaveDepthPGM("typezero_part11_depth.pgm");
    m.Mem().Video().SaveTraceCSV("typezero_part11_trace.csv");

    tz::TypeZeroDebugger dbg;
    dbg.DumpSnapshot("typezero_part11_snapshot", m.Cpu(), m.Mem());

    const auto& st = m.Mem().Video().Stats();
    std::printf("OK part11: triangles=%llu quads=%llu pixels=%llu\n",
        (unsigned long long)st.triangles, (unsigned long long)st.quads, (unsigned long long)st.pixels);
    return st.pixels > 0 ? 0 : 1;
}
