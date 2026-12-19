# Testing and experimental methodology — Group 06

## Reproduction (Ubuntu or equivalent Linux with GCC 12+)

From the repository root:

```bash
sudo apt install build-essential python3-matplotlib  # if missing
bash scripts/run_tests.sh
bash scripts/run_benchmarks.sh
```

The scripts compile the existing implementation with `-std=c++20 -O2 -Wall -Wextra -Werror`. The test script additionally builds with AddressSanitizer and UndefinedBehaviorSanitizer and enables leak detection. A failed test or sanitizer run exits nonzero. No new standard containers are introduced into the core sorting implementation; standard containers are used only in the test and benchmark harnesses.

## Correctness

`tests/test_heapsort.cpp` checks full array equality against `std::sort`, including duplicates, negatives, integer limits, empty and single-element buffers, ordered and reverse-ordered arrays, all-equal and few-distinct-key arrays, and sizes bordering complete binary heaps. It exhaustively checks all arrays of length 0 through 9 over {-1,0,1}, checks deterministic random lengths, and includes arrays of one million elements. It verifies metric reset, exact operation counts for size two and all-equal inputs, zero scratchpad counters, and buffer copy/move ownership. `std::sort` is an oracle, not the algorithm submitted. Results are captured in `results/test_results.txt` and `results/memory_safety.txt`.

## Experimental protocol

- Input sizes: 100, 1,000, 10,000, 100,000, 500,000, 1,000,000.
- Five input distributions: pseudorandom integers in [-1,000,000,1,000,000]; sorted unique integers 0 to n-1; the reverse of that sequence; pseudorandom keys from {-2,-1,0,1,2}; and all keys equal to 7.
- Random inputs use MT19937 with fixed recorded seeds and modulo mapping (small modulo bias is not relevant to these workload comparisons). Seven trials are recorded per size/distribution after an unrecorded warm-up. Deterministic sorted/reverse/equal inputs are repeated for timing variability; random/few-unique inputs vary by recorded seed.
- 30 experiment groups, 210 recorded trials. The one-thread instrumented `sort` call is timed by the supplied `ScopedTimer`; input generation, buffer creation/copy, reference sorting and CSV writing are excluded. The oracle checks every measured result.
- `results/results.csv` records trial, seed, comparisons, index swaps (including equal-value swaps), scratchpad moves, temporary allocations, peak auxiliary bytes and elapsed microseconds. `results/summary.csv` reports medians and min/max times; runtime graph whiskers are observed min/max, not confidence intervals. The five graphs also show raw comparison/swap counts and normalised comparison/runtime cost.
- `results/environment.txt` records the execution environment and compiler. Run with other workloads closed, on AC power if available. WSL and host load can affect timing; operation counts are hardware-independent. The elapsed time includes instrumentation overhead and is not a comparison against uninstrumented `std::sort`.

## Interpretation to check against actual measurements

The implemented bottom-up build phase is O(n); repeated root extraction with sift-down has O(n log n) worst-case total time and O(1) additional working storage (not counting the input or test harness). It is not stable. On all-equal data the strict `>` comparisons stop sifting early, giving exactly 3n-6 key comparisons for n >= 3 and n-1 index swaps, hence Theta(n) for this input family. Explain the historical origin of the bottom-up construction separately from the original Williams reconstruction. For mixed/distinct keys, normalised comparisons per n log2(n) should provide a useful comparison across sizes. Runtime may deviate because of cache behaviour, branches, measurement overhead and variable CPU frequency; do not infer a complexity bound solely from timings. Interpret the actual CSV values before adding conclusions to REPORT.md.
