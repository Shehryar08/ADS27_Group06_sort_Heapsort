#!/usr/bin/env python3
"""Validate and summarize raw benchmark CSV, then generate reproducible plots."""
import csv
import math
from collections import defaultdict
from pathlib import Path
from statistics import median

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / 'results'
GRAPHS = RESULTS / 'graphs'
GRAPHS.mkdir(parents=True, exist_ok=True)
DISTS = ('random', 'sorted', 'reverse', 'few_unique', 'all_equal')
SIZES = (100, 1000, 10000, 100000, 500000, 1000000)
LABELS = {'random': 'Random', 'sorted': 'Sorted', 'reverse': 'Reverse',
          'few_unique': 'Five distinct keys', 'all_equal': 'All equal'}
COLORS = {'random': '#0072B2', 'sorted': '#D55E00', 'reverse': '#009E73',
          'few_unique': '#CC79A7', 'all_equal': '#555555'}


def load():
    groups = defaultdict(list)
    with (RESULTS / 'results.csv').open(newline='', encoding='utf-8') as f:
        for row in csv.DictReader(f):
            n = int(row['n'])
            dist = row['distribution']
            m = {key: int(row[key]) for key in ('trial', 'seed', 'comparisons', 'element_swaps',
                                                'buffer_moves', 'alloc_count', 'peak_aux_bytes')}
            m['elapsed_us'] = float(row['elapsed_us'])
            if n not in SIZES or dist not in DISTS or not math.isfinite(m['elapsed_us']) or m['elapsed_us'] <= 0:
                raise ValueError(f'Invalid row: {row}')
            if any(m[k] for k in ('buffer_moves', 'alloc_count', 'peak_aux_bytes')):
                raise ValueError(f'Unexpected scratch memory: {row}')
            expected_seed = 20261219 + 10000*SIZES.index(n) + 100*DISTS.index(dist) + m['trial']
            if m['seed'] != expected_seed or m['comparisons'] < 0 or m['element_swaps'] < 0:
                raise ValueError(f'Invalid seed/counters: {row}')
            groups[n, dist].append(m)
    expected = {(n, d) for n in SIZES for d in DISTS}
    if set(groups) != expected:
        raise ValueError('Missing or unexpected experiment groups')
    summary = []
    for n in SIZES:
        for d in DISTS:
            trials = groups[n, d]
            if sorted(t['trial'] for t in trials) != list(range(1, 8)):
                raise ValueError(f'Expected seven distinct trials for {n}, {d}')
            times = [t['elapsed_us'] for t in trials]
            comparisons = median(t['comparisons'] for t in trials)
            swaps = median(t['element_swaps'] for t in trials)
            denom = n*math.log2(n)
            summary.append(dict(n=n, distribution=d, trials=len(trials), median_us=median(times),
                                min_us=min(times), max_us=max(times), median_comparisons=comparisons,
                                median_swaps=swaps, comparisons_per_n_log2_n=comparisons/denom,
                                swaps_per_n_log2_n=swaps/denom, microseconds_per_n_log2_n=median(times)/denom,
                                comparisons_per_n=comparisons/n))
    return summary


def plot(summary, key, ylabel, title, filename, logy=False, range_bars=False):
    fig, ax = plt.subplots(figsize=(8, 5), dpi=150)
    for d in DISTS:
        rows = [r for r in summary if r['distribution'] == d]
        xs = [r['n'] for r in rows]
        ys = [r[key] for r in rows]
        opts = dict(color=COLORS[d], label=LABELS[d], marker='o', linewidth=1.6, markersize=4)
        if range_bars:
            ax.errorbar(xs, ys, yerr=[[v-r['min_us'] for r, v in zip(rows, ys)],
                                       [r['max_us']-v for r, v in zip(rows, ys)]], capsize=2, **opts)
        else:
            ax.plot(xs, ys, **opts)
    ax.set_xscale('log')
    if logy:
        ax.set_yscale('log')
    ax.set_xlabel('Input size n (elements)')
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, which='major', alpha=0.25)
    ax.legend(fontsize=8, loc='best')
    fig.tight_layout()
    fig.savefig(GRAPHS / filename, bbox_inches='tight')
    plt.close(fig)


def main():
    summary = load()
    with (RESULTS / 'summary.csv').open('w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=list(summary[0]))
        writer.writeheader()
        for row in summary:
            writer.writerow({k: format(v, '.9g') if isinstance(v, float) else v for k, v in row.items()})
    plot(summary, 'median_us', 'Median time (microseconds)', 'Heap Sort runtime (min–max across 7 trials)',
         'runtime.png', logy=True, range_bars=True)
    plot(summary, 'median_comparisons', 'Median key comparisons', 'Heap Sort key comparisons',
         'comparisons.png', logy=True)
    plot(summary, 'median_swaps', 'Median element swaps', 'Heap Sort element swaps', 'swaps.png', logy=True)
    plot(summary, 'comparisons_per_n_log2_n', 'Comparisons / (n log₂ n)',
         'Normalised comparison counts', 'comparisons_normalised.png')
    plot(summary, 'microseconds_per_n_log2_n', 'Median microseconds / (n log₂ n)',
         'Normalised runtime', 'runtime_normalised.png')
    print(f'Validated {len(summary)} experiment groups; wrote summary.csv and five graphs.')
    print('\nLargest input (n=1,000,000):')
    for row in (r for r in summary if r['n'] == SIZES[-1]):
        print(f"{row['distribution']:12s} {row['median_us']:12.3f} us | "
              f"{row['median_comparisons']:10d} comparisons | {row['median_swaps']:10d} swaps")


if __name__ == '__main__':
    main()
