#!/usr/bin/env bash
# Configure, build and test. Uses nvcc from the Conda environment when present.
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
ENV_NAME="${FDTD_CONDA_ENV:-fdtd-hpc}"
conda run --no-capture-output -n "$ENV_NAME" bash -c '
  args=()
  if command -v nvcc >/dev/null; then
    args+=(-DCMAKE_CUDA_COMPILER="$(command -v nvcc)" -DCMAKE_CUDA_ARCHITECTURES=89)
    inc="$CONDA_PREFIX/targets/x86_64-linux/include"
    lib="$CONDA_PREFIX/targets/x86_64-linux/lib"
    [ -d "$inc" ] && args+=(-DCMAKE_CUDA_FLAGS="-I$inc -L$lib")
  fi
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "${args[@]}" &&
  cmake --build build -j8 &&
  ctest --test-dir build --output-on-failure
'
