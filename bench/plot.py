#!/usr/bin/env python3
"""Report figures, drawn only from measured rows and simulated slices."""
import argparse, csv, json
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np

# Fixed colour per backend (colour-blind safe, checked as a categorical set).
SERIES = [('reference', 'CPU tuần tự', '#2a78d6', 'o'), ('openmp', 'OpenMP (tốt nhất)', '#eb6834', 's'),
          ('cuda_basic', 'CUDA basic (tốt nhất)', '#1baf7a', '^'), ('cuda_optimized', 'CUDA optimized (tốt nhất)', '#4a3aa7', 'D')]

def save(fig, path):
    fig.tight_layout(); fig.savefig(path, dpi=200); plt.close(fig); print('wrote', path)

def style(ax):
    ax.grid(True, color='#e5e5e5', linewidth=0.8); ax.set_axisbelow(True)
    ax.spines[['top', 'right']].set_visible(False)

def main():
    p = argparse.ArgumentParser(); p.add_argument('--input', required=True); p.add_argument('--out', required=True)
    p.add_argument('--scenarios', default='results/scenarios'); a = p.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    rows = [r for r in csv.DictReader(open(a.input)) if r['status'] == 'OK']
    grids = sorted({r['grid'] for r in rows}, key=lambda g: int(g.split('x')[0]))
    sizes = [int(g.split('x')[0]) for g in grids]

    def best(backend, grid, key):
        return max(float(r[key]) for r in rows if r['backend'] == backend and r['grid'] == grid)

    for key, label, name, backends in (('mcells_per_s', 'Thông lượng (Mcells/s)', 'throughput.png', SERIES),
                                       ('speedup', 'Speedup so với CPU tuần tự', 'speedup_grid.png', SERIES[1:])):
        fig, ax = plt.subplots(figsize=(7.5, 4.3))
        for backend, text, color, marker in backends:
            ax.plot(range(len(sizes)), [best(backend, g, key) for g in grids], color=color, marker=marker, linewidth=2, markersize=7, label=text)
        ax.set_xticks(range(len(sizes)), [f'{n}³' for n in sizes]); ax.set_xlabel('Kích thước lưới'); ax.set_ylabel(label)
        ax.set_ylim(bottom=0); style(ax); ax.legend(frameon=False); save(fig, out / name)

    fig, ax = plt.subplots(figsize=(7.5, 4.3))
    shown = [g for g in grids if int(g.split('x')[0]) in (64, 128, 250, 256)]
    for grid, color, marker in zip(shown, ('#2a78d6', '#eb6834', '#1baf7a', '#4a3aa7'), 'os^D'):
        data = sorted((int(r['threads']), float(r['speedup'])) for r in rows if r['backend'] == 'openmp' and r['grid'] == grid)
        ax.plot(*zip(*data), color=color, marker=marker, linewidth=2, markersize=7, label=f"{grid.split('x')[0]}³")
    threads = sorted({int(r['threads']) for r in rows if r['backend'] == 'openmp'})
    ax.plot(threads, threads, color='#888888', linestyle='--', linewidth=1.2, label='Lý tưởng')
    ax.set_xscale('log', base=2); ax.set_yscale('log', base=2); ax.set_xticks(threads, threads); ax.set_yticks(threads, threads)
    ax.set_xlabel('Số luồng OpenMP'); ax.set_ylabel('Speedup'); style(ax); ax.legend(frameon=False); save(fig, out / 'openmp_scaling.png')

    scen = Path(a.scenarios)
    if (scen / 'scenario_summary.csv').exists():
        items = list(csv.DictReader((scen / 'scenario_summary.csv').open()))
        fig, axes = plt.subplots(2, 2, figsize=(8.5, 7.5), layout='constrained')
        slices = [np.loadtxt(scen / f"{s['scenario']}.h.csv", delimiter=',') for s in items]
        # The first three panels share one scale so the boundaries can be compared.
        shared = np.percentile(np.abs(np.stack(slices[:3])), 99.0)
        for index, (ax, s, data) in enumerate(zip(axes.flat, items, slices)):
            limit = shared if index < 3 else np.percentile(data, 99.0)
            image = ax.imshow(data.T, origin='lower', cmap='viridis', vmin=0, vmax=limit)
            ax.set_title(f"{s['title']}\n{s['grid']}, bước {s['steps']}", fontsize=10); ax.set_xlabel('i'); ax.set_ylabel('j')
            config = json.loads((scen / f"{s['scenario']}.config.json").read_text())
            if config['scenario'] == 'dielectric_block':
                i0, i1, j0, j1 = (config[f'inclusion_{k}'] for k in ('i0', 'i1', 'j0', 'j1'))
                ax.add_patch(plt.Rectangle((i0, j0), i1 - i0, j1 - j0, fill=False, edgecolor='white', linewidth=1.2))
            fig.colorbar(image, ax=ax, shrink=0.8, label='$H_{xy}$ (A/m)')
        fig.savefig(out / 'scenarios.png', dpi=200); plt.close(fig); print('wrote', out / 'scenarios.png')

if __name__ == '__main__':
    main()
