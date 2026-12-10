# FDTD 3D HPC

Mô phỏng lan truyền sóng điện từ FDTD 3D: CPU tuần tự, OpenMP, CUDA basic, CUDA optimized.
Biên PEC và Mur bậc một, vật liệu điện môi không tổn hao, số thực double.

Hướng dẫn đầy đủ cho Windows và Linux: [HUONG_DAN_CAI_DAT.md](HUONG_DAN_CAI_DAT.md).

## Chạy (Ubuntu, GPU NVIDIA)

```bash
nvidia-smi                          # phải thấy GPU
conda env create -f environment.yml
./scripts/build.sh                  # cấu hình, biên dịch, 8 bài test
./scripts/reproduce_all.sh          # toàn bộ thực nghiệm (khoảng 1 giờ)
```

```bash
./build/fdtd_cpu  --config configs/benchmark.json --backend openmp --threads 8 --out r.json
./build/fdtd_cuda --config configs/benchmark.json --backend optimized --block 256 --out g.json --slice h.csv
```

Máy bật Secure Boot cần đăng ký khóa ký driver một lần:
`sudo mokutil --import /var/lib/shim-signed/mok/MOK.der`, khởi động lại rồi chọn Enroll MOK.

## Demo khi bảo vệ

```bash
./scripts/demo.sh      # 6 bước, khoảng 5 phút, Enter để sang bước tiếp; ghi vào build/demo
./scripts/animate.sh   # chỉ chạy mô phỏng GPU và mở video sóng lan truyền (build/demo/song_lan.mp4)
```

## Cấu trúc

- `include/fdtd/kernel.hpp`: phép tính trên một ô, dùng chung cho mọi backend
- `src/`, `cuda/`: các backend
- `scripts/compare_backends.py`: so 6 mảng trường với CPU tuần tự
- `results/`: số liệu đo dùng trong báo cáo
