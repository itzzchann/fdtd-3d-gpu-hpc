#!/usr/bin/env python3
import argparse, json, os, platform, shutil, subprocess
from pathlib import Path

def run(*cmd):
    if not shutil.which(cmd[0]): return None
    p = subprocess.run(cmd, text=True, capture_output=True, timeout=10)
    return p.stdout.strip() if p.returncode == 0 else None

def first(text, contains=''):
    return next((l.strip() for l in (text or '').splitlines() if contains in l), None)

p = argparse.ArgumentParser(); p.add_argument('--out', required=True); a = p.parse_args()
cpu = first(Path('/proc/cpuinfo').read_text() if Path('/proc/cpuinfo').exists() else '', 'model name')
cache = Path('build/CMakeCache.txt').read_text() if Path('build/CMakeCache.txt').exists() else ''
data = {
    'platform': platform.platform(), 'os': first(run('lsb_release', '-ds')),
    'cpu': cpu.split(':', 1)[1].strip() if cpu else platform.processor(), 'logical_cpus': os.cpu_count(),
    'memory_gib': round(os.sysconf('SC_PAGE_SIZE') * os.sysconf('SC_PHYS_PAGES') / 2**30, 1) if hasattr(os, 'sysconf') else None,
    'compiler': first(run('g++', '--version')), 'cmake': first(run('cmake', '--version')),
    'nvcc': first(run('nvcc', '--version'), 'release'),
    'gpu': run('nvidia-smi', '--query-gpu=name,driver_version,memory.total,clocks.max.memory,power.limit', '--format=csv,noheader'),
    'python': platform.python_version(), 'build_type': first(cache, 'CMAKE_BUILD_TYPE:'),
}
Path(a.out).parent.mkdir(parents=True, exist_ok=True)
Path(a.out).write_text(json.dumps(data, indent=2))
print(json.dumps(data, indent=2))
