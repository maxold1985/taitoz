# TypeZero MSVC2022 Part 11 Status

Esta versão é um emulador/homebrew limpo para estudo, não boot comercial.

Implementado:

- Build Visual Studio 2022 x64 via CMake.
- Sem `__builtin_clz`; `BitOps.hpp` usa intrinsics MSVC.
- PowerPC 603e interpreter ampliado para bring-up.
- Loads/stores big-endian.
- Branch, CR, LR, CTR, SPR básico.
- BAT/TLB simplificado.
- Exceptions básicas.
- Decrementer/timebase básico.
- FPU parcial.
- Type-Zero memory map didático.
- TCG020AGP homebrew renderer.
- Display-list RAM com tri/quad fixed-point.
- Textura checker procedural.
- Z-buffer.
- TMP95 I/O HLE.
- ATA/HDD PIO HLE.
- NVRAM.
- Debug snapshots e CSV.

Não implementado/fiel:

- Boot de ROM comercial.
- Chaves, firmware, dongle, decrypt ou bypass.
- TCG020AGP real completo.
- HDD real do arcade.
- Áudio ZSG-2/ZFX-2 real.
- Hash page table real do PowerPC 603e.
- Timing/cycle-perfect.
