# TypeZero MSVC2022 Emulator - Part 11 Expanded

Pacote C++17 para **Visual Studio 2022 / MSVC**, focado em homebrew e bring-up de uma máquina estilo **Taito Type-Zero**.

## O que foi ampliado

- CPU PowerPC 603e interpreter maior.
- MMU/BAT/TLB simplificada.
- TCG020AGP homebrew pipeline com display-list.
- Triângulos/quads fixed-point, textura e Z-buffer.
- TMP95 I/O HLE.
- ATA/HDD HLE.
- NVRAM.
- Debugger/snapshot.
- Testes separados de CPU e GPU.

## Build MSVC 2022

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\typezero_part11_demo.exe
```

Ou:

```bat
tools\build_msvc2022.bat
```

## Saídas

- `typezero_part11_cube.ppm`
- `typezero_part11_depth.pgm`
- `typezero_part11_trace.csv`
- `typezero_part11_snapshot/`

## Aviso

Este projeto é limpo e didático: **não contém ROM comercial, keys, firmware, dongle, decrypt ou bypass**.
