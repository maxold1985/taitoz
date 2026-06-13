#include "Tcg020Agp.hpp"
#include "HomebrewAssembler.hpp"
#include <cstdio>
int main(){
    tz::Tcg020Agp gpu; gpu.ExecuteDisplayList(tz::BuildTexturedCubeDisplayList()); gpu.SavePPM("typezero_part11_gpu_test.ppm");
    auto st=gpu.Stats(); std::printf("pixels=%llu\n",(unsigned long long)st.pixels); return st.pixels>0?0:1;
}
