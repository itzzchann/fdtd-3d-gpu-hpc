@echo off
rem Chay mo phong 4 kich ban tren GPU roi mo video song lan truyen (khoang 1 phut).
rem Can: build\fdtd_cuda.exe, Python co numpy + matplotlib. Co ffmpeg thi ra them MP4, khong thi chi GIF.
setlocal
cd /d "%~dp0..\.."
set PYTHONUTF8=1
if not exist build\fdtd_cuda.exe (
  echo Chua co build\fdtd_cuda.exe ^(can GPU NVIDIA + CUDA, chay scripts\windows\build.bat^).
  echo Video nhom da tao san nam trong thu muc demo\.
  pause & exit /b 1
)
python scripts\animate.py --exe build\fdtd_cuda.exe %* || (pause & exit /b 1)
if exist build\demo\song_lan.mp4 (start "" build\demo\song_lan.mp4) else (start "" build\demo\song_lan.gif)
