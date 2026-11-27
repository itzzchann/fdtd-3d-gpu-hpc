#!/usr/bin/env python3
"""Run each physical scenario and keep the |H| slice used for the report figures."""
import argparse, csv, json, subprocess
from pathlib import Path

def main():
    p = argparse.ArgumentParser(); p.add_argument('--config', required=True); p.add_argument('--out', required=True)
    p.add_argument('--exe', default='build/fdtd_cpu'); p.add_argument('--backend', default='reference'); a = p.parse_args()
    spec = json.loads(Path(a.config).read_text()); out = Path(a.out); out.mkdir(parents=True, exist_ok=True); rows = []
    for scenario in spec['scenarios']:
        name = scenario['name']
        sim = dict(spec['base'], **{k: v for k, v in scenario.items() if k not in ('name', 'title')})
        config, result, slice_ = out / f'{name}.config.json', out / f'{name}.json', out / f'{name}.h.csv'
        config.write_text(json.dumps(sim, indent=2))
        subprocess.run([a.exe, '--config', str(config), '--backend', a.backend, '--out', str(result), '--slice', str(slice_)], check=True)
        data = json.loads(result.read_text())
        rows.append({'scenario': name, 'title': scenario['title'], 'grid': data['grid'], 'steps': data['steps'],
                     'boundary': sim['boundary'], 'backend': data['backend'], 'status': data['status'],
                     'l2_norm': data['l2_norm'], 'max_abs': data['max_abs']})
    with (out / 'scenario_summary.csv').open('w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
    print(f'wrote {len(rows)} scenario outputs to {out}')

if __name__ == '__main__':
    main()
