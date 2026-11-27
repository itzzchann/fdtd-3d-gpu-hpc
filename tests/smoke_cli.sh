#!/usr/bin/env bash
set -euo pipefail
exe="$1"
output="$2"
help="$($exe --help)"
grep -q -- '--config' <<<"$help"
grep -q -- '--backend' <<<"$help"
grep -q -- '--out' <<<"$help"
"$exe" --config configs/smoke.json --backend reference --out "$output"
grep -q '"status": "OK"' "$output"
