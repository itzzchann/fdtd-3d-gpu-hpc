# Hướng dẫn cài đặt, biên dịch và chạy chương trình

Đề tài: Mô phỏng lan truyền sóng điện từ FDTD 3D trên GPU (Nhóm 12).

Chương trình có 4 phiên bản: CPU tuần tự, OpenMP, CUDA cơ bản, CUDA tối ưu.
Mã nguồn viết bằng C++17 và CUDA chuẩn, dùng CMake, nên dịch được trên cả Windows và Linux.

## 1. Gói nộp gồm những gì

| Thư mục / file | Nội dung |
|---|---|
| `src/`, `include/`, `cuda/` | Mã nguồn. `include/fdtd/kernel.hpp` là phép tính trên một ô, dùng chung cho mọi phiên bản |
| `tests/` | 8 bài kiểm thử (CTest) |
| `configs/` | Dữ liệu đầu vào: các bài toán dạng JSON (mục 5) |
| `results/` | Dữ liệu kết quả nhóm đã đo, dùng trong báo cáo (mục 5) |
| `demo/` | Video sóng lan truyền `song_lan.mp4` (bản GIF dùng khi máy không mở được MP4) |
| `scripts/windows/` | Script cho Windows: `build.bat`, `demo.bat`, `animate.bat`, `reproduce_all.bat` |
| `scripts/*.sh` | Script tương ứng cho Linux |

Nếu chỉ cần xem kết quả mà không cài gì: mở video trong `demo/` và báo cáo PDF.

## 2. Yêu cầu máy

- Windows 10/11 64-bit hoặc Ubuntu 22.04/24.04.
- Bản CPU (tuần tự, OpenMP) chạy trên mọi máy.
- Bản CUDA cần card NVIDIA (đời GTX 900 trở lên) và driver NVIDIA mới. Nhóm đo trên RTX 4060 Laptop.

Kiểm tra máy có GPU NVIDIA: mở Command Prompt, gõ `nvidia-smi`. Thấy bảng tên card là được.

## 3. Windows

### 3.1. Cài công cụ (một lần, khoảng 30 phút)

Cài **đúng thứ tự** dưới đây, vì CUDA cần thấy Visual Studio có sẵn để gắn vào:

1. **Visual Studio 2022 Community** (miễn phí), tải tại https://visualstudio.microsoft.com/vs/community/ .
   Trong trình cài đặt chọn workload **Desktop development with C++**. Gói này có sẵn trình dịch MSVC và CMake.
2. **CUDA Toolkit 12.x** (bỏ qua nếu máy không có GPU NVIDIA), tải tại https://developer.nvidia.com/cuda-downloads .
   Chọn Windows, x86_64, bản exe (local), cài kiểu Express.
3. **Python 3** (dùng cho so sánh GPU với CPU, video và vẽ hình; chỉ dịch và chạy chương trình thì không cần), tải tại https://www.python.org/downloads/ .
   Khi cài nhớ tích **Add python.exe to PATH**, sau đó mở Command Prompt gõ `pip install numpy matplotlib`.

### 3.2. Dịch và kiểm thử

1. Giải nén gói nộp, ví dụ vào `D:\FDTD3D`. Nên để đường dẫn không dấu, không khoảng trắng.
2. Mở Start, tìm và mở **x64 Native Tools Command Prompt for VS 2022**.
3. Gõ:

```bat
cd /d D:\FDTD3D
scripts\windows\build.bat
```

Script sẽ cấu hình, dịch rồi chạy kiểm thử. Kết quả đúng là dòng `100% tests passed` và hai file `build\fdtd_cpu.exe`, `build\fdtd_cuda.exe`. Máy không có CUDA thì chỉ có `fdtd_cpu.exe`, phần CPU vẫn chạy bình thường.

### 3.3. Chạy thử

```bat
scripts\windows\demo.bat         :: lưới 64^3, vài giây
scripts\windows\demo.bat lon     :: lưới 250^3, thấy rõ chênh lệch tốc độ
```

Script chạy cùng một bài toán trên 4 phiên bản và in kết quả. Mỗi phiên bản in ra một khối JSON:

- `elapsed_seconds`: thời gian vòng lặp mô phỏng, dùng để so tốc độ.
- `checksum`, `max_abs`, `l2_norm`: các phiên bản phải cho giá trị trùng nhau, chứng tỏ GPU tính đúng như CPU.

### 3.4. Video sóng lan truyền và chạy lại toàn bộ thực nghiệm

```bat
scripts\windows\animate.bat         :: video sóng, khoảng 1 phút
scripts\windows\reproduce_all.bat   :: mọi thực nghiệm, khoảng 1 giờ
```

`animate.bat` mô phỏng 4 kịch bản trên GPU rồi mở video. `reproduce_all.bat` chạy lại toàn bộ thực nghiệm và ghi đè vào `results\`. Hai script này cần bản CUDA và Python. Máy không cài `ffmpeg` thì video ra dạng GIF thay cho MP4.

### 3.5. Dùng giao diện Visual Studio (nếu thầy muốn xem code trong IDE)

Mở Visual Studio, chọn **Open a local folder**, chọn thư mục gói nộp. Visual Studio tự nhận `CMakeLists.txt`. Chọn cấu hình `x64-Release`, menu **Build > Build All**.

## 4. Linux (Ubuntu)

```bash
nvidia-smi                          # phải thấy GPU
conda env create -f environment.yml # cài cmake, nvcc 12.4, numpy, matplotlib
./scripts/build.sh                  # cấu hình, dịch, 8 bài test
./scripts/demo.sh                   # demo 6 bước, Enter để sang bước tiếp
./scripts/animate.sh                # chạy mô phỏng GPU và mở video sóng
./scripts/reproduce_all.sh          # chạy lại toàn bộ thực nghiệm (khoảng 1 giờ)
```

## 5. Dữ liệu (đầu vào và kết quả)

Chương trình không dùng hệ quản trị cơ sở dữ liệu. Dữ liệu gồm các file đầu vào JSON và các bảng kết quả CSV.

### 5.1. Đầu vào: `configs/*.json`

| File | Bài toán |
|---|---|
| `smoke.json` | Lưới 8³, 2 bước, kiểm tra nhanh |
| `benchmark.json` | Lưới 64³, 100 bước, dùng cho kiểm tra GPU khớp CPU |
| `bench_32/128/192/250/256.json` | Các kích thước lưới để đo hiệu năng |
| `scenarios.json` | 4 kịch bản vật lý: không gian tự do, hộp PEC, khối điện môi, hốc kim loại |

Ý nghĩa các trường:

| Trường | Ý nghĩa |
|---|---|
| `nx`, `ny`, `nz` | Số ô lưới theo 3 trục |
| `steps` | Số bước thời gian |
| `dx`, `dy`, `dz` | Kích thước ô (m) |
| `dt`, `courant` | Bước thời gian (s) và hệ số Courant, chương trình kiểm tra điều kiện CFL |
| `source_i/j/k` | Vị trí nguồn Gauss |
| `source_t0`, `source_spread`, `source_amplitude` | Tâm, độ rộng và biên độ xung Gauss |
| `boundary` | `mur` (biên hấp thụ) hoặc `pec` (tường kim loại) |

Muốn thử bài toán khác: chép một file, sửa các trường rồi chạy với `--config` trỏ tới file mới.

### 5.2. Kết quả: `results/`

| File | Nội dung |
|---|---|
| `benchmark.csv`, `summary.csv` | Thời gian chạy, Mcells/s, GFLOP/s, băng thông, speedup của mọi phiên bản trên mọi kích thước lưới |
| `correctness.csv` | Sai số giữa từng phiên bản và CPU tuần tự trên cả 6 mảng trường |
| `scenarios/` | Kết quả và lát cắt H của 4 kịch bản |
| `physics/` | Dữ liệu kiểm chứng vật lý (đầu dò trong hốc, phổ, hội tụ theo lưới) |
| `environment.json`, `gpu_properties.txt` | Cấu hình máy đo |

## 6. Chạy từng lệnh

```bat
build\fdtd_cpu.exe  --config configs\benchmark.json --backend reference --out ref.json
build\fdtd_cpu.exe  --config configs\benchmark.json --backend openmp --threads 8 --out omp.json
build\fdtd_cuda.exe --config configs\benchmark.json --backend basic --block 256 --out basic.json
build\fdtd_cuda.exe --config configs\benchmark.json --backend optimized --block 256 --out opt.json --slice h.csv
```

Trên Linux thay `build\fdtd_cpu.exe` bằng `./build/fdtd_cpu`.

| Tham số | Ý nghĩa |
|---|---|
| `--config` | File bài toán |
| `--backend` | `reference`, `openmp` (fdtd_cpu) hoặc `basic`, `optimized` (fdtd_cuda) |
| `--threads` | Số luồng OpenMP |
| `--block` | Số luồng mỗi block CUDA |
| `--out` | File JSON kết quả |
| `--slice` | Ghi lát cắt H tại mặt giữa ra CSV |
| `--dump` | Ghi toàn bộ 6 mảng trường ra file nhị phân |

## 7. Lỗi thường gặp

| Hiện tượng | Cách xử lý |
|---|---|
| `cmake` không được nhận | Mở đúng **x64 Native Tools Command Prompt for VS 2022**, không dùng Command Prompt thường |
| Có CUDA nhưng không sinh `fdtd_cuda.exe`, CMake báo `CUDA compiler not found` | CUDA được cài trước Visual Studio. Chạy lại bộ cài CUDA, chọn Custom, tích **Visual Studio Integration** |
| `No CUDA toolset found` | Như trên |
| CUDA báo `unsupported Microsoft Visual Studio version` | Bản CUDA cũ hơn Visual Studio. Cài CUDA 12.4 trở lên |
| Chạy `fdtd_cuda.exe` báo lỗi driver | Cập nhật driver NVIDIA mới nhất |
| Script Python báo `'python' is not recognized` hoặc mở Microsoft Store | Cài Python từ python.org và tích **Add python.exe to PATH**, mở lại cửa sổ lệnh |
| Sửa code xong dịch lại bị lỗi lạ | Xóa thư mục `build` rồi chạy lại `build.bat` |
