#!/usr/bin/env python3
import sys
sys.path.insert(0, '.')
from bench.analyze import speedup, efficiency, amdahl_speedup, gustafson_speedup

def raises(fn, *args):
    try: fn(*args)
    except ValueError: return
    raise AssertionError('expected ValueError')
assert speedup(10, 2) == 5
assert efficiency(5, 4) == 1.25
assert amdahl_speedup(.1, 4) > 1
assert gustafson_speedup(.1, 4) == 3.7
for args in ((0, 2), (2, 0), (-1, 2)): raises(speedup, *args)
for args in ((1, 0), (1, -1)): raises(efficiency, *args)
print('analysis tests passed')
