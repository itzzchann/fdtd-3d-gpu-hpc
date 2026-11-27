#!/usr/bin/env bash
# Chạy mô phỏng trên GPU rồi mở video sóng lan truyền (khoảng 1 phút).
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
[ -x build/fdtd_cuda ] || ./scripts/build.sh
conda run --no-capture-output -n "${FDTD_CONDA_ENV:-fdtd-hpc}" python scripts/animate.py "$@"
video=build/demo/song_lan.mp4; [ -f "$video" ] || video=build/demo/song_lan.gif
xdg-open "$video" >/dev/null 2>&1 &
