# Testing and experimental methodology — Group 06

## Reproduction (Ubuntu or equivalent Linux with GCC 12+)

From the repository root:

```bash
sudo apt install build-essential python3-matplotlib  # if missing
bash scripts/run_tests.sh
bash scripts/run_historical_checks.sh
bash scripts/run_benchmarks.sh
```

The scripts compile the existing implementation with `-std=c++20 -O2 -Wall -Wextra -Werror`. Each test script additionally builds with AddressSanitizer and UndefinedBehaviorSanitizer and enables leak detection. A failed test or sanitizer run exits nonzero. No new standard containers are introduced into the core sorting implementation; standard containers are used only in the test and benchmark harnesses.

## Correctness

`tests/test_heapsort.cpp` checks full array equality against `std::sort`, including duplicates, negatives, integer limits, empty and single-element buffers, ordered and reverse-ordered arrays, all-equal and few-distinct-key arrays, and sizes bordering complete binary heaps. It exhaustively checks all arrays of length 0 through 9 over {-1,0,1}, checks deterministic random lengths, and includes arrays of one million elements. It verifies metric reset, exact operation counts for size two and all-equal inputs, zero scratchpad counters, and buffer copy/move ownership. `std::sort` is an oracle, not the algorithm submitted. Results are captured in `results/test_results.txt` and `results/memory_safety.txt`.

The historical suite in `tests/test_williams.cpp` uses the same 29,524 exhaustive inputs, six targeted cases and 45 generated cases. The two suite totals therefore overlap. The historical tests also check scratchpad capacity, allocation count, transfers and the equal-key comparison formula. See the [normal log](results/historical_test_results.txt) and [sanitizer log](results/historical_memory_safety.txt).

## Comparing the two implementations

`benchmarks/compare_variants.cpp` checks both results against the same sorted reference. For each of 1,000, 10,000 and 100,000 elements it uses three inputs (random, descending and all equal). The random generator restarts at seed 20261219 for each size. The other two inputs are deterministic and ignore the seed. [The nine rows](results/historical_comparison.csv) contain operation counts and auxiliary memory. Assignments inside the heap are outside the definition of both index swaps and transfers to or from a scratchpad.

## Modern heapsort benchmark protocol

- Input sizes: 100, 1,000, 10,000, 100,000, 500,000, 1,000,000.
- Five input distributions: pseudorandom integers in [-1,000,000,1,000,000]; sorted unique integers 0 to n-1; the reverse of that sequence; pseudorandom keys from {-2,-1,0,1,2}; and all keys equal to 7.
- Random inputs use MT19937 with fixed recorded seeds and modulo mapping (small modulo bias is not relevant to these workload comparisons). Seven trials are recorded per size/distribution after an unrecorded warm-up. Deterministic sorted/reverse/equal inputs are repeated for timing variability; random/few-unique inputs vary by recorded seed.
- 30 experiment groups, 210 recorded trials. The one-thread instrumented `sort` call is timed by the supplied `ScopedTimer`; input generation, buffer creation/copy, reference sorting and CSV writing are excluded. The oracle checks every measured result.
- `results/results.csv` records trial, seed, comparisons, index swaps (including equal-value swaps), scratchpad moves, temporary allocations, peak auxiliary bytes and elapsed microseconds. `results/summary.csv` reports medians and min/max times; runtime graph whiskers are observed min/max, not confidence intervals. The five graphs also show raw comparison/swap counts and normalised comparison/runtime cost.
- `results/environment.txt` records the execution environment and compiler. Run with other workloads closed, on AC power if available. WSL and host load can affect timing; operation counts are hardware-independent. The elapsed time includes instrumentation overhead and is not a comparison against uninstrumented `std::sort`.

## Checking a rerun

The scripts replace files under `results/`. Use a separate clone if you want to keep the original measurements. After running all three scripts, the following commands compare the paired counts and the first nine columns of the main CSV with the committed data, leaving out elapsed time. Run them in Bash from the repository root.

```bash
git diff --exit-code HEAD -- results/historical_comparison.csv
diff -u <(git show HEAD:results/results.csv | cut -d, -f1-9) <(cut -d, -f1-9 results/results.csv)
```

With the same inputs and code, both checks should produce no output and exit successfully. On equal keys the modern implementation makes 3n−6 comparisons for n ≥ 3 and n−1 swaps. The Williams reconstruction makes 2(n−1) comparisons for n ≥ 2. Section 7 of [REPORT.md](REPORT.md) discusses timing variability.
