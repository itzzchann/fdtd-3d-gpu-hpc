@echo off
rem Bien dich va chay kiem thu tren Windows (Visual Studio 2022 + CMake, CUDA Toolkit neu co GPU NVIDIA).
rem Chay tu bat ky dau: script tu chuyen ve thu muc goc cua du an.
setlocal
set PYTHONUTF8=1
cd /d "%~dp0..\.."

where cmake >nul 2>nul
if errorlevel 1 (
  echo [LOI] Khong tim thay cmake. Cai CMake hoac Visual Studio 2022 ^(co "Desktop development with C++"^),
  echo       roi mo "x64 Native Tools Command Prompt for VS 2022" va chay lai file nay.
  pause & exit /b 1
)

where nvcc >nul 2>nul
if errorlevel 1 (
  echo [CHU Y] Khong thay nvcc: chi dich ban CPU ^(tuan tu + OpenMP^), bo qua ban CUDA.
) else (
  nvcc --version | findstr release
)

echo.
echo === 1/3 Cau hinh ===
cmake -S . -B build || goto :fail
echo.
echo === 2/3 Bien dich ===
cmake --build build --config Release --parallel || goto :fail
echo.
echo === 3/3 Kiem thu ===
ctest --test-dir build -C Release --output-on-failure || goto :fail

echo.
echo Xong. File chay nam trong thu muc build\:
dir /b build\*.exe
echo Buoc tiep theo: scripts\windows\demo.bat
if /i not "%~1"=="nopause" pause
exit /b 0

:fail
echo.
echo [LOI] Co buoc that bai, xem thong bao phia tren va muc "Loi thuong gap" trong HUONG_DAN_CAI_DAT.md
pause
exit /b 1
