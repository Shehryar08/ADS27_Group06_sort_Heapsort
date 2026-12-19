# Algorithmic Heritage Initiative — Heap Sort (1964)

**Algorithms and Data Structures, Part I · Group 06 · University of Trento · 2026–2027**

This project studies Heap Sort, introduced by J. W. J. Williams in 1964, by combining a C++20 implementation, correctness and memory-safety validation, reproducible experiments, and historical and technical analysis. The implemented version sorts integers in ascending order with an iterative max heap and bottom-up heap construction. A separate Williams-style reference reconstructs the original min-heap procedures and repeated-insertion build, with an explicitly documented ascending-output wrapper. The required entry point and primary experimental results remain the modern implementation. [REPORT.md](REPORT.md) connects both versions to the source, theory, experiments and modern descendants.

## Repository structure

```text
include/                  SortBuffer, HeapSort, WilliamsHeapSort, supplied metrics.hpp
src/                      Raw-pointer buffer and both Heap Sort implementations
tests/smoke_test.cpp      Original preliminary tests
tests/test_heapsort.cpp   Comprehensive correctness and ownership tests
tests/test_williams.cpp   Historical reconstruction tests
benchmarks/benchmark.cpp  Instrumented benchmark harness
benchmarks/compare_variants.cpp  Deterministic comparison of both variants
scripts/run_tests.sh      Build, correctness tests and sanitizers
scripts/run_historical_checks.sh  Historical validation and variant counters
scripts/run_benchmarks.sh Build, collect measurements and generate plots
scripts/plot_results.py   Validate, aggregate and visualise CSV data
results/                  Recorded measurements, plots, test logs and environment
TESTING.md                Detailed experimental protocol
REPORT.md                 Integrated historical, theoretical and experimental report
```

The repository is source-based; compiled programs are generated under `build/` and are not committed. The scripts are invoked using `bash`, so they do not depend on a Git executable-mode bit.

## Reproduction

### Requirements

- Linux or Ubuntu under WSL2 (the recorded experiment used Ubuntu 24.04.4 LTS in WSL2).
- GCC/g++ 12 or later and support for C++20, AddressSanitizer and UndefinedBehaviorSanitizer. Verified with GCC 13.3.0.
- Python 3 and Matplotlib for graph generation.

On Ubuntu, install any missing dependencies:

```bash
sudo apt update
sudo apt install build-essential python3-matplotlib
g++ --version
```

No CMake or additional C++ libraries are required. Obtain the project:

```bash
git clone https://github.com/Shehryar08/ADS27_Group06_sort_Heapsort.git
cd ADS27_Group06_sort_Heapsort
```

Run the following commands at the root of the repository. The final submission must be on the default `main` branch.

### Compilation and correctness tests

```bash
bash scripts/run_tests.sh
```

This script compiles using `g++ -std=c++20 -O2 -Wall -Wextra -Werror`, executes the comprehensive tests, then builds and runs the same suite with AddressSanitizer, leak detection, and UndefinedBehaviorSanitizer. Any compile, test or sanitizer failure produces a nonzero exit status. Expected output from the verified implementation:

```text
PASS: 29715 sorting cases against std::sort.
PASS: boundary cases, metrics, and SortBuffer ownership checks.
PASS: sanitizer run exited successfully.
```

For a standalone quick build and run of the original smoke test:

```bash
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Iinclude \
    src/SortBuffer.cpp src/HeapSort.cpp tests/smoke_test.cpp \
    -o build/smoke_test
./build/smoke_test
```

The original smoke test exits successfully without printing output. No standard containers are used in the core buffer or sorting implementation; test and benchmark code uses `std::vector` for input/reference storage and `std::sort` as the correctness oracle.

### Historical reconstruction and controlled comparison

```bash
bash scripts/run_historical_checks.sh
```

This independently builds and tests `heritage::williams::sort` with the same strict compiler flags, validates 29,575 cases against `std::sort` and checks the metrics. It then repeats the suite with address, leak and undefined-behaviour checks enabled, and generates nine deterministic paired comparisons between the historical reference and the modern implementation. The generated outputs are:

- `results/historical_test_results.txt`
- `results/historical_memory_safety.txt`
- `results/historical_comparison.csv`

The historical reference uses a raw-pointer temporary array for its documented output wrapper; the modern required entry point `heritage::sort` retains constant auxiliary sorting space. The historical comparison counts operations rather than measuring runtime and does not overwrite the primary benchmark dataset. All 29,575 historical correctness cases passed on Ubuntu 24.04 under WSL2 using GCC 13.3.0. AddressSanitizer, UndefinedBehaviorSanitizer and leak detection also passed. All nine deterministic variant comparisons were reproduced successfully.

### Benchmarks and graphs

```bash
bash scripts/run_benchmarks.sh
```

This compiles with the same required non-sanitized flags, runs the benchmark and verifies every sorted output against `std::sort`, then validates and summarises the measurements and generates the plots. The benchmark uses six sizes (100 to 1,000,000), five input distributions (random, sorted, reverse, few unique and all equal), fixed MT19937 seeds, one warm-up and seven measured repetitions per size/distribution pair. There are 30 experiment groups and 210 measured trials. Input allocation, generation, copying, reference sorting and I/O are excluded from the internal sort timer.

Run on an otherwise lightly loaded machine. **Re-running the scripts overwrites the generated files in `results/`; preserve the committed baseline first if needed.** Operation counts can be reproduced with the same seed and implementation, while elapsed times vary with machine and load.

## Recorded results (19 December 2026)

The recorded environment is Ubuntu 24.04.4 LTS under WSL2, GCC 13.3.0 and an Intel Core i5-8300H. The test suite passed **29,715 sorting cases**, additional ownership and exact-metric checks, and the same suite passed with sanitizers and leak detection enabled. No sanitizer errors or leaks were reported for these runs.

| Input distribution (n = 1,000,000) | Median time (ms) | Median comparisons | Median swaps |
|---|---:|---:|---:|
| Random | 113.780 | 36,793,318 | 19,048,112 |
| Sorted | 56.144 | 37,692,069 | 19,787,792 |
| Reverse | 61.383 | 36,001,436 | 18,333,408 |
| Few unique | 53.314 | 29,779,278 | 15,057,017 |
| All equal | 4.397 | 2,999,994 | 999,999 |

![Median Heap Sort runtime; min–max observed across each seven-trial group.](results/graphs/runtime.png)

All recorded scratchpad allocation and memory-move counters are zero, consistent with constant auxiliary sorting space. The reported worst-case time is Θ(n log n), while early termination on all-equal inputs allows Θ(n) best-case time in this particular implementation. Comparisons and actual elapsed time are distinct measures; the latter includes instrumentation overhead and depends on the execution environment.

- [Raw measurements](results/results.csv) · [Aggregated results](results/summary.csv)
- [Correctness log](results/test_results.txt) · [Sanitizer log](results/memory_safety.txt) · [Execution environment](results/environment.txt)
- [All graphs](results/graphs/) · [Experimental methodology](TESTING.md) · [Integrated project report](REPORT.md)

## Effort division (Group 06)

| Group member | Responsibility and contribution |
|---|---|
| Haider Ali | Historical primary-source research, Williams’s original paper and scan, historical setting, original algorithm, subsequent developments and academic references. |
| Umair Khalid | C++ `SortBuffer` and iterative max-heap Heap Sort implementation, memory ownership, supplied metrics integration, initial smoke tests and compilation checks. |
| Shehryar | Repository coordination and integration, comprehensive testing and benchmarking workflow, running and validating the tests and experiments on the recorded machine, collection and interpretation of measurements and graphs, technical report preparation, integration of historical research and submission coordination. |

The testing and benchmarking harnesses, integrated documentation and separate historical reconstruction were prepared with AI drafting assistance. The recorded modern measurements were obtained by actual execution on the reported machine, not generated estimates. The group is responsible for reviewing the source, understanding both variants and verifying the final results before submission.

## Submission verification

Before uploading the Moodle submission, review the final report and effort division, check the full historical sanitizer output, merge the relevant branches into the public default branch, and verify that the build and test commands work from a clean clone. See [REPORT.md](REPORT.md) for all historical sources and the distinction between the two sorting variants.
