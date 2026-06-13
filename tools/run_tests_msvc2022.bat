@echo off
setlocal
cmake --build build --config Release || exit /b 1
build\Release\typezero_part11_cpu_tests.exe || exit /b 1
build\Release\typezero_part11_gpu_tests.exe || exit /b 1
build\Release\typezero_part11_demo.exe || exit /b 1
endlocal
