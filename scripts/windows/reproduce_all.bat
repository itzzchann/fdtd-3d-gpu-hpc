@echo off
rem Chay lai toan bo thuc nghiem: dich, kiem thu, kiem tra GPU khop CPU, 4 kich ban, do hieu nang, ve hinh.
rem Ghi de vao results\ (khoang 1 gio). Can GPU NVIDIA + CUDA, Python co numpy + matplotlib.
setlocal
cd /d "%~dp0..\.."
set PYTHONUTF8=1
set CPU=build\fdtd_cpu.exe
set GPU=build\fdtd_cuda.exe

if exist build rmdir /s /q build
call scripts\windows\build.bat nopause || exit /b 1
if not exist %GPU% (echo [LOI] Khong co %GPU%, can CUDA de chay thuc nghiem GPU. & pause & exit /b 1)

python bench\collect_env.py --out results\environment.json || goto :fail
python scripts\run_scenarios.py --config configs\scenarios.json --out results\scenarios --exe %CPU% || goto :fail
python scripts\compare_backends.py configs\smoke.json configs\benchmark.json configs\bench_128.json results\scenarios\dielectric_block.config.json results\scenarios\metal_cavity.config.json || goto :fail
python bench\run_bench.py --matrix bench\benchmark_matrix.json --out results\benchmark.csv --executable %CPU% --cuda-executable %GPU% || goto :fail
python bench\analyze.py --input results\benchmark.csv --out results\summary.csv || goto :fail
python bench\plot.py --input results\summary.csv --out results\figures || goto :fail
python bench\physics_report.py || goto :fail
echo.
echo Xong. Ket qua trong results\
pause
exit /b 0

:fail
echo [LOI] Co buoc that bai, xem thong bao phia tren.
pause
exit /b 1
