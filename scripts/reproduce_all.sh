#!/usr/bin/env bash
# Full pipeline: build, test, correctness, scenarios, benchmark, figures.
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
ENV_NAME="${FDTD_CONDA_ENV:-fdtd-hpc}"
run() { conda run --no-capture-output -n "$ENV_NAME" "$@"; }

rm -rf build
./scripts/build.sh
run python bench/collect_env.py --out results/environment.json
run python scripts/run_scenarios.py --config configs/scenarios.json --out results/scenarios
run python scripts/compare_backends.py configs/smoke.json configs/benchmark.json configs/bench_128.json results/scenarios/dielectric_block.config.json results/scenarios/metal_cavity.config.json
run python bench/run_bench.py --matrix bench/benchmark_matrix.json --out results/benchmark.csv
run python bench/analyze.py --input results/benchmark.csv --out results/summary.csv
run python bench/plot.py --input results/summary.csv --out results/figures
run python bench/physics_report.py
[ -f report/make_figures.py ] && run python report/make_figures.py  # chỉ có ở máy dựng báo cáo
echo "reproduction pipeline completed"
