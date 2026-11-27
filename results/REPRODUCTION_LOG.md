# Reproduction log

## 2026-11-27, Ubuntu 24.04.5, RTX 4060 Laptop GPU (số liệu dùng trong báo cáo)
- Driver 595.99.02, nvcc 12.4.131, g++ 13.3.0, CMake 4.5.1, Release. Chi tiết: `environment.json`.
- Lệnh: `./scripts/reproduce_all.sh`; CTest 8/8 PASS.
- `correctness.csv`: openmp, cuda_basic, cuda_optimized đều PASS (L2 tương đối <= 1,9e-15).
- `benchmark.csv`, `summary.csv`: 60 cấu hình OK. Lưới 250³ được đo bổ sung sau, cùng máy và cùng mã, rồi ghép vào.
- `scenarios/`: 4 kịch bản, lưới 96³.

## Lần chạy cũ trên Windows
Trong `windows-rtx4060/`. Dùng mã trước khi sửa biên, kịch bản và phép đo; không so trực tiếp với số liệu trên.

## 2026-11-27, bổ sung
- `python bench/physics_report.py`: tốc độ sóng và 5 mode cộng hưởng (`results/physics/physics.json`), ảnh theo thời gian.
- Chạy lại `compare_backends.py` với đủ 5 cấu hình: tất cả PASS.
