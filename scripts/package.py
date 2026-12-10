#!/usr/bin/env python3
"""Đóng gói bài nộp: code + dữ liệu (configs, results) + hướng dẫn + video demo + báo cáo PDF.

Chạy: python3 scripts/package.py   ->  dist/Nhom12_FDTD3D_GPU.zip
"""
import subprocess, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME = 'Nhom12_FDTD3D_GPU'
out = ROOT / 'dist' / f'{NAME}.zip'
out.parent.mkdir(exist_ok=True)

tracked = subprocess.run(['git', 'ls-files'], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split()
files = {p: p for p in tracked if not p.startswith('CLAUDE')}
files.update({str(p.relative_to(ROOT)): str(p.relative_to(ROOT)) for p in (ROOT / 'results').rglob('*') if p.is_file()})
for src, dst in [('build/demo/song_lan.mp4', 'demo/song_lan.mp4'), ('build/demo/song_lan.gif', 'demo/song_lan.gif')]:
    if (ROOT / src).exists(): files[dst] = src
files.update({p.name: p.name for p in [*ROOT.glob('Bao_cao_*.pdf'), *ROOT.glob('HUONG_DAN_CAI_DAT.pdf')]})

with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for dst, src in sorted(files.items()):
        z.write(ROOT / src, f'{NAME}/{dst}')
print(f'{out} ({out.stat().st_size / 1e6:.1f} MB, {len(files)} file)')
