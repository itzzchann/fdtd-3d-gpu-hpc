#!/usr/bin/env python3
"""Run the benchmark matrix. runtime_seconds is the median time of the
time-stepping loop reported by the program (setup and process start excluded);
wall_seconds is the median duration of the whole process."""
import argparse, csv, json, os, statistics, subprocess, tempfile, time
from pathlib import Path

FIELDS = ['config', 'backend', 'status', 'grid', 'steps', 'threads', 'block_size', 'runtime_seconds',
          'runtime_min', 'runtime_max', 'wall_seconds', 'repetitions', 'throughput_updates_per_second', 'error']

def run_one(exe, cfg, backend, parameter, matrix):
    cuda = backend.startswith('cuda')
    out = Path(tempfile.gettempdir()) / f'fdtd-{os.getpid()}.json'
    args = [exe, '--config', cfg, '--backend', backend.replace('cuda_', ''),
            '--block' if cuda else '--threads', str(parameter), '--out', str(out)]
    times, walls = [], []
    for attempt in range(matrix['warmups'] + matrix['repetitions']):
        out.unlink(missing_ok=True)
        start = time.perf_counter()
        try:
            proc = subprocess.run(args, timeout=matrix['timeout_seconds'], capture_output=True, text=True)
        except subprocess.TimeoutExpired:
            return 'TIMEOUT', 'run exceeded timeout', [], []
        wall = time.perf_counter() - start
        if proc.returncode:
            return 'ERROR', proc.stderr[-500:], [], []
        if attempt >= matrix['warmups']:
            times.append(json.loads(out.read_text())['elapsed_seconds'])
            walls.append(wall)
    return 'OK', '', times, walls

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--matrix', required=True); p.add_argument('--out', required=True)
    p.add_argument('--executable'); p.add_argument('--cuda-executable'); a = p.parse_args()
    matrix = json.loads(Path(a.matrix).read_text())
    exe = a.executable or matrix['executable']
    cuda_exe = a.cuda_executable or matrix['cuda_executable']
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    count = 0
    with open(a.out, 'w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS); writer.writeheader()
        for cfg in matrix['configs']:
            c = json.loads(Path(cfg).read_text())
            updates = c['nx'] * c['ny'] * c['nz'] * c['steps']
            for backend in matrix['backends']:
                cuda = backend.startswith('cuda')
                selected = cuda_exe if cuda else exe
                parameters = matrix['blocks'] if cuda else [1] if backend == 'reference' else matrix['threads']
                for parameter in parameters:
                    row = dict.fromkeys(FIELDS, '')
                    row.update(config=cfg, backend=backend, grid=f"{c['nx']}x{c['ny']}x{c['nz']}", steps=c['steps'],
                               block_size=parameter if cuda else '', threads='' if cuda else parameter)
                    if Path(selected).exists():
                        status, error, times, walls = run_one(selected, cfg, backend, parameter, matrix)
                    else:
                        status, error, times, walls = 'SKIPPED', 'executable unavailable', [], []
                    row.update(status=status, error=error, repetitions=len(times))
                    if times:
                        median = statistics.median(times)
                        row.update(runtime_seconds=median, runtime_min=min(times), runtime_max=max(times),
                                   wall_seconds=statistics.median(walls), throughput_updates_per_second=updates / median)
                    writer.writerow(row); f.flush(); count += 1
                    print(row['grid'], backend, parameter, status, row['runtime_seconds'], flush=True)
    print(f'wrote {count} benchmark rows to {a.out}')

if __name__ == '__main__':
    main()
