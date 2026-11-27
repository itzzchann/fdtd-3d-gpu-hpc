#!/usr/bin/env bash
# Demo cho buổi bảo vệ: 5 bước, khoảng 3–5 phút. Nhấn Enter để sang bước tiếp.
# Mọi file sinh ra nằm trong build/demo, không đụng tới results/ của báo cáo.
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
ENV_NAME="${FDTD_CONDA_ENV:-fdtd-hpc}"
OUT=build/demo
py() { conda run --no-capture-output -n "$ENV_NAME" python "$@"; }
step() { echo; echo "=== $1 ==="; read -rp "(Enter để chạy) " _; }
show() {  # in thời gian vòng lặp và thông lượng từ file JSON kết quả
  py - "$@" <<'EOF'
import json, sys
for path in sys.argv[1:]:
    r = json.load(open(path)); nx, ny, nz = map(int, r['grid'].split('x'))
    t = r['elapsed_seconds']; m = nx * ny * nz * r['steps'] / t / 1e6
    print(f"{r['backend']:>14}  {r['grid']}  {r['steps']} bước  {t:8.3f} s  {m:8.0f} Mcells/s")
EOF
}

step "1. Phần cứng"
nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv
grep -m1 'model name' /proc/cpuinfo; echo "Số luồng logic: $(nproc)"

step "2. Biên dịch và chạy 8 bài kiểm thử (CTest)"
./scripts/build.sh 2>&1 | tail -12
mkdir -p "$OUT"

step "3. Kiểm tra GPU khớp CPU: so 6 mảng trường, lưới 64³, 100 bước"
py scripts/compare_backends.py --out "$OUT/correctness.csv" configs/benchmark.json
column -s, -t "$OUT/correctness.csv"

step "4. Đo tốc độ trên lưới 250³, 100 bước (CPU tuần tự mất khoảng 13 s)"
C=configs/bench_250.json
./build/fdtd_cpu  --config $C --backend reference          --out $OUT/ref.json >/dev/null
./build/fdtd_cpu  --config $C --backend openmp --threads 8 --out $OUT/omp.json >/dev/null
./build/fdtd_cuda --config $C --backend basic --block 256     --out $OUT/basic.json >/dev/null
./build/fdtd_cuda --config $C --backend optimized --block 256 --out $OUT/opt.json >/dev/null
show $OUT/ref.json $OUT/omp.json $OUT/basic.json $OUT/opt.json
py - $OUT/ref.json $OUT/opt.json <<'EOF'
import json, sys
a, b = (json.load(open(p))['elapsed_seconds'] for p in sys.argv[1:])
print(f'Speedup GPU tối ưu so với CPU tuần tự: {a / b:.2f}x')
EOF

step "5. Mô phỏng 4 kịch bản trên GPU và xem hình H_xy"
py scripts/run_scenarios.py --config configs/scenarios.json --out "$OUT/scenarios" \
   --exe build/fdtd_cuda --backend optimized
py bench/plot.py --input results/summary.csv --out "$OUT/fig" --scenarios "$OUT/scenarios" >/dev/null
echo "Hình: $OUT/fig/scenarios.png"
xdg-open "$OUT/fig/scenarios.png" >/dev/null 2>&1 || true
step "6. Video sóng lan truyền theo thời gian (khoảng 1 phút)"
./scripts/animate.sh
echo; echo "Xong demo."
