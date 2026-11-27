#!/usr/bin/env python3
"""Derive speedup, efficiency and model quantities from the measured CSV."""
import argparse, csv
from pathlib import Path

# Per cell and time step, counted from include/fdtd/kernel.hpp:
# 6 components x 6 floating-point operations.
FLOPS_PER_CELL = 36
# Lower bound of memory traffic assuming every array is streamed once per pass:
# H pass reads E, H, ch and writes H (10 doubles); E pass likewise (10 doubles).
BYTES_PER_CELL = 160

def speedup(t_serial, t_parallel):
    if t_serial <= 0 or t_parallel <= 0: raise ValueError('times must be positive')
    return t_serial / t_parallel

def efficiency(s, workers):
    if workers <= 0: raise ValueError('workers must be positive')
    return s / workers

def amdahl_speedup(serial_fraction, workers):
    if not 0 <= serial_fraction <= 1 or workers <= 0: raise ValueError('invalid Amdahl inputs')
    return 1 / (serial_fraction + (1 - serial_fraction) / workers)

def gustafson_speedup(serial_fraction, workers):
    if not 0 <= serial_fraction <= 1 or workers <= 0: raise ValueError('invalid Gustafson inputs')
    return workers - serial_fraction * (workers - 1)

def karp_flatt(s, workers):
    """Experimentally determined serial fraction."""
    if s <= 0 or workers <= 1: raise ValueError('needs speedup > 0 and workers > 1')
    return (1 / s - 1 / workers) / (1 - 1 / workers)

def analyze_csv(path):
    rows = list(csv.DictReader(open(path)))
    base = {r['config']: float(r['runtime_seconds']) for r in rows
            if r['status'] == 'OK' and r['backend'] == 'reference'}
    for r in rows:
        r.update(speedup='', efficiency='', karp_flatt='', mcells_per_s='', gflops='', bandwidth_gb_per_s='')
        if r['status'] != 'OK': continue
        rate = float(r['throughput_updates_per_second'])
        r.update(mcells_per_s=rate / 1e6, gflops=rate * FLOPS_PER_CELL / 1e9,
                 bandwidth_gb_per_s=rate * BYTES_PER_CELL / 1e9)
        if r['config'] in base:
            s = speedup(base[r['config']], float(r['runtime_seconds']))
            r['speedup'] = s
            # Efficiency is defined here only for CPU threads; a CUDA block size is not a processor count.
            if r['backend'] == 'openmp':
                p = int(r['threads'])
                r['efficiency'] = efficiency(s, p)
                if p > 1: r['karp_flatt'] = karp_flatt(s, p)
    return rows

def main():
    p = argparse.ArgumentParser(); p.add_argument('--input', required=True); p.add_argument('--out', required=True); a = p.parse_args()
    rows = analyze_csv(a.input)
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    with open(a.out, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
    print(f'wrote {len(rows)} analysis rows to {a.out}')

if __name__ == '__main__':
    main()
