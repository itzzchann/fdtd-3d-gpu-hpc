@echo off
rem Chay thu 4 phien ban tren cung bai toan, in thoi gian chay (elapsed_seconds) cua tung ban.
rem Dung: demo.bat            (luoi 64^3, vai giay)
rem       demo.bat lon        (luoi 250^3, ban tuan tu mat khoang 15 giay)
setlocal
set PYTHONUTF8=1
cd /d "%~dp0..\.."
set CFG=configs\benchmark.json
if /i "%~1"=="lon" set CFG=configs\bench_250.json
set OUT=build\demo
if not exist build\fdtd_cpu.exe (
  echo Chua co build\fdtd_cpu.exe, chay scripts\windows\build.bat truoc.
  pause & exit /b 1
)
if not exist %OUT% mkdir %OUT%

echo === Bai toan: %CFG% ===
echo.
echo --- 1. CPU tuan tu ---
build\fdtd_cpu.exe --config %CFG% --backend reference --out %OUT%\ref.json
echo.
echo --- 2. OpenMP, %NUMBER_OF_PROCESSORS% luong ---
build\fdtd_cpu.exe --config %CFG% --backend openmp --threads %NUMBER_OF_PROCESSORS% --out %OUT%\omp.json

if not exist build\fdtd_cuda.exe (
  echo.
  echo [CHU Y] Khong co build\fdtd_cuda.exe ^(may khong co GPU NVIDIA hoac chua cai CUDA^).
  echo         Ket qua GPU nhom da do nam trong results\benchmark.csv, video trong thu muc demo\.
  goto :done
)
echo.
echo --- 3. CUDA co ban ---
build\fdtd_cuda.exe --config %CFG% --backend basic --block 256 --out %OUT%\basic.json
echo.
echo --- 4. CUDA toi uu ---
build\fdtd_cuda.exe --config %CFG% --backend optimized --block 256 --out %OUT%\opt.json

python -c "import numpy" >nul 2>nul
if not errorlevel 1 (
  echo.
  echo --- 5. So 6 mang truong GPU voi CPU tuan tu ---
  python scripts\compare_backends.py --out %OUT%\correctness.csv %CFG%
)

:done
echo.
echo Hai ban cung bai toan thi checksum, max_abs, l2_norm phai trung nhau ^(sai khac rat nho^).
echo So sanh elapsed_seconds de thay toc do. Ket qua JSON nam trong %OUT%\
pause
