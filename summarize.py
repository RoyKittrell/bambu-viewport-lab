"""Summarize complete runs of the macOS camera scheduling probe."""
import csv
import math
import statistics
import sys

def load(path):
    with open(path, newline='') as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 160:
        raise ValueError(f'{path} is incomplete, expected 160 updates')
    for index, r in enumerate(rows):
        if (int(r['index']) != index or int(r['early']) != int(index%4 in (1,2))
                or int(r['fallback']) != (index//4)%2):
            raise ValueError(f'{path} has an unexpected row at {index}')
        if not 0 <= float(r['draw_ms']) <= float(r['swap_ms']) < math.inf:
            raise ValueError(f'{path} contains invalid times at {index}')
    return rows

def summarize(paths):
    rows = [r for path in paths for r in load(path)]
    for fallback in ('0','1'):
        for early in ('0','1'):
            group = [r for r in rows if (r['fallback'],r['early']) == (fallback,early)]
            print('idle' if fallback=='0' else 'idle suppressed',
                  'default' if early=='0' else 'early', len(group), 'frames,',
                  sum(int(r['timer']) for r in group), 'timer callbacks')
            for metric in ('draw_ms','swap_ms'):
                values = sorted(float(r[metric]) for r in group)
                print(metric, 'median %.3f ms, p95 %.3f ms' %
                      (statistics.median(values), values[math.ceil(.95*len(values))-1]))

if __name__ == '__main__':
    if len(sys.argv)<2:
        raise SystemExit('Pass one or more camera-probe CSV paths')
    summarize(sys.argv[1:])
