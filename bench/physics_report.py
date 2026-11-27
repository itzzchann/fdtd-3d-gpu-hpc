#!/usr/bin/env python3
"""Analyse physics_check output and produce field snapshots for the report."""
import csv, json, subprocess, tempfile
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'results' / 'physics'
C0, D, DT = 299792458.0, 1e-3, 1.9e-12


def peak_time(y):
    a = np.abs(y); n = int(a.argmax())
    l, m, r = a[n - 1:n + 2]
    return (n + 0.5 * (l - r) / (l - 2 * m + r)) * DT


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    exe = ROOT / 'build' / 'physics_check'
    subprocess.run(['g++', '-O3', '-std=c++17', '-I', str(ROOT / 'include'), str(ROOT / 'bench/physics_check.cpp'),
                    *[str(ROOT / 'src' / f) for f in ('reference.cpp', 'physics.cpp', 'config.cpp')], '-o', str(exe)], check=True)
    subprocess.run([str(exe), str(OUT)], check=True)

    w = np.loadtxt(OUT / 'wave_speed.csv', delimiter=',', skiprows=1)
    t1, t2 = peak_time(w[:, 1]), peak_time(w[:, 2])
    speed = 30 * D / (t2 - t1)

    y = np.loadtxt(OUT / 'cavity_probe.csv', delimiter=',', skiprows=1)[:, 1]
    y = (y - y.mean()) * np.hanning(len(y))
    n = 1 << 21
    spec = np.abs(np.fft.rfft(y, n)); freq = np.fft.rfftfreq(n, DT)
    a, b, d = 0.060, 0.050, 0.040
    modes = []
    for name, (m, k, p) in {'TM110': (1, 1, 0), 'TM210': (2, 1, 0), 'TM111': (1, 1, 1), 'TM120': (1, 2, 0), 'TM211': (2, 1, 1)}.items():
        f0 = C0 / 2 * np.sqrt((m / a) ** 2 + (k / b) ** 2 + (p / d) ** 2)
        band = np.where(np.abs(freq - f0) < 0.02 * f0)[0]
        i = band[spec[band].argmax()]
        found = 0 < spec[i] and spec[i] > spec[i - 1] and spec[i] > spec[i + 1]
        modes.append({'mode': name, 'analytic_ghz': f0 / 1e9, 'fdtd_ghz': freq[i] / 1e9,
                      'error_percent': 100 * abs(freq[i] - f0) / f0, 'local_peak': bool(found),
                      'relative_amplitude': float(spec[i] / spec.max())})
    keep = (freq > 2e9) & (freq < 8.5e9)
    np.savetxt(OUT / 'cavity_spectrum.csv', np.c_[freq[keep] / 1e9, spec[keep] / spec[keep].max()][::8],
               delimiter=',', header='ghz,amplitude', comments='')
    result = {'wave_speed': speed, 'wave_speed_error_percent': 100 * abs(speed - C0) / C0,
              'arrival_r40_ps': t1 * 1e12, 'arrival_r70_ps': t2 * 1e12, 'modes': modes}
    (OUT / 'physics.json').write_text(json.dumps(result, indent=2))
    print(json.dumps(result, indent=2))

    # |H| snapshots at several instants (existing CLI, GPU build)
    for name in ('free_space_mur', 'dielectric_block', 'pec_box'):
        cfg = json.loads((ROOT / f'results/scenarios/{name}.config.json').read_text())
        for steps in (60, 90, 120, 160):
            cfg['steps'] = steps
            with tempfile.NamedTemporaryFile('w', suffix='.json') as f:
                json.dump(cfg, f); f.flush()
                subprocess.run([str(ROOT / 'build/fdtd_cuda'), '--config', f.name, '--backend', 'optimized',
                                '--out', str(OUT / 'snap.json'), '--slice', str(OUT / f'{name}_{steps}.csv')], check=True,
                               stdout=subprocess.DEVNULL)
    (OUT / 'snap.json').unlink()


if __name__ == '__main__':
    main()
