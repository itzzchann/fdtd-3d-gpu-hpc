#!/usr/bin/env python3
"""Compare all six final field arrays of every backend with the CPU reference."""
import argparse, csv, json, subprocess, sys, tempfile
from pathlib import Path
import numpy as np

TOLERANCE = 1e-10  # relative L2 error

def main():
    p = argparse.ArgumentParser(); p.add_argument('--build', default='build'); p.add_argument('--out', default='results/correctness.csv')
    p.add_argument('configs', nargs='+'); a = p.parse_args()
    backends = [('openmp', 'fdtd_cpu', ['--threads', '8']),
                ('basic', 'fdtd_cuda', ['--block', '256']),
                ('optimized', 'fdtd_cuda', ['--block', '256'])]
    rows, failed = [], False
    with tempfile.TemporaryDirectory() as tmp:
        def run(config, backend, exe, extra):
            dump, out = Path(tmp) / f'{backend}.bin', Path(tmp) / f'{backend}.json'
            subprocess.run([str(Path(a.build) / exe), '--config', config, '--backend', backend,
                            '--out', str(out), '--dump', str(dump), *extra], check=True)
            return np.fromfile(dump, dtype=np.float64)
        for config in a.configs:
            reference = run(config, 'reference', 'fdtd_cpu', [])
            norm = np.linalg.norm(reference)
            if not (np.isfinite(norm) and norm > 0): sys.exit(f'{config}: reference fields are zero or not finite')
            c = json.loads(Path(config).read_text())
            for backend, exe, extra in backends:
                diff = run(config, backend, exe, extra) - reference
                rel = np.linalg.norm(diff) / norm
                ok = bool(rel <= TOLERANCE); failed |= not ok
                name = backend if backend == 'openmp' else 'cuda_' + backend
                rows.append({'config': config, 'grid': f"{c['nx']}x{c['ny']}x{c['nz']}", 'steps': c['steps'], 'backend': name,
                             'max_abs_error': float(np.abs(diff).max()), 'relative_l2_error': float(rel),
                             'status': 'PASS' if ok else 'FAIL'})
                print(rows[-1], flush=True)
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    with open(a.out, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
    sys.exit(1 if failed else 0)

if __name__ == '__main__':
    main()
