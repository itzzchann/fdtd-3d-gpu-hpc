#!/usr/bin/env python3
"""Ảnh động sóng lan truyền: chạy bản GPU tối ưu tới nhiều thời điểm, ghép mặt cắt H_xy thành GIF/MP4.

    python scripts/animate.py [--every 6] [--last 240] [--out build/demo]
"""
import argparse, json, shutil, subprocess, tempfile
from pathlib import Path

import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter, FFMpegWriter
from matplotlib.patches import Rectangle

ROOT = Path(__file__).resolve().parents[1]
PANELS = ['free_space_mur', 'pec_box', 'dielectric_block', 'metal_cavity']


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--every', type=int, default=6, help='số bước giữa hai khung hình')
    p.add_argument('--last', type=int, default=240, help='bước cuối cùng')
    p.add_argument('--exe', default=str(ROOT / 'build/fdtd_cuda'))
    p.add_argument('--backend', default='optimized')
    p.add_argument('--out', default=str(ROOT / 'build/demo'))
    a = p.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)

    spec = json.loads((ROOT / 'configs/scenarios.json').read_text())
    scen = {s['name']: s for s in spec['scenarios']}
    steps = list(range(a.every, a.last + 1, a.every))
    frames = {name: [] for name in PANELS}
    total = len(steps) * len(PANELS)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp); n = 0
        for name in PANELS:
            cfg = dict(spec['base'], **{k: v for k, v in scen[name].items() if k not in ('name', 'title')})
            for s in steps:
                cfg['steps'] = s
                (tmp / 'c.json').write_text(json.dumps(cfg))
                subprocess.run([a.exe, '--config', str(tmp / 'c.json'), '--backend', a.backend,
                                '--out', str(tmp / 'r.json'), '--slice', str(tmp / 's.csv')],
                               check=True, stdout=subprocess.DEVNULL)
                frames[name].append(np.loadtxt(tmp / 's.csv', delimiter=','))
                n += 1
                print(f'\rmô phỏng {n}/{total}', end='', flush=True)
    print()

    dt_ps = spec['base']['dt'] * 1e12
    fig, axes = plt.subplots(1, 4, figsize=(15, 4.2))
    images = []
    for ax, name in zip(axes, PANELS):
        stack = np.stack(frames[name])
        vmax = np.percentile(stack, 99.5)
        images.append(ax.imshow(stack[0].T, origin='lower', cmap='viridis', vmin=0, vmax=vmax))
        ax.set_title(scen[name]['title'], fontsize=10); ax.set_xticks([]); ax.set_yticks([])
        if 'inclusion_i0' in scen[name]:
            s = scen[name]
            ax.add_patch(Rectangle((s['inclusion_i0'], s['inclusion_j0']), s['inclusion_i1'] - s['inclusion_i0'],
                                   s['inclusion_j1'] - s['inclusion_j0'], fill=False, ec='white', lw=1.2))
    label = fig.suptitle('')

    def draw(i):
        for im, name in zip(images, PANELS):
            im.set_data(frames[name][i].T)
        label.set_text(f'Sóng điện từ lan truyền (độ lớn H_xy trên mặt cắt qua nguồn)  –  bước {steps[i]}, t = {steps[i] * dt_ps:.0f} ps')
        return images + [label]

    anim = FuncAnimation(fig, draw, frames=len(steps), interval=120)
    fig.subplots_adjust(left=0.01, right=0.99, bottom=0.03, top=0.80, wspace=0.05)
    gif = out / 'song_lan.gif'
    anim.save(gif, writer=PillowWriter(fps=8)); print('wrote', gif)
    if shutil.which('ffmpeg'):
        mp4 = out / 'song_lan.mp4'
        anim.save(mp4, writer=FFMpegWriter(fps=8)); print('wrote', mp4)


if __name__ == '__main__':
    main()
