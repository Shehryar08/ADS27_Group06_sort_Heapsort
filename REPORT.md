# Algorithmic Heritage Initiative — Heap Sort (1964)

**Group 06 · Algorithms and Data Structures, Part I · University of Trento · 2026–2027**

> Working report: technical analysis, testing and experimental evaluation completed on the recorded results. The historical research, reconstruction of the original method, evolution/legacy and academic bibliography are awaiting Haider Ali's contribution. Replace this note and the pending section before final submission.

## Historical paper, context and reconstruction (pending)

To be integrated: the original 1964 primary source and complete bibliographic information; the computational and historical context; the original description and faithful pseudocode; ambiguities, historical implementation decisions and differences between the original method and the implemented bottom-up construction, with reliable citations.

## Technical analysis of the implemented Heap Sort

The implementation sorts a contiguous `SortBuffer` of `int` values in ascending order using an iterative max heap and the interface `heritage::sort(SortBuffer&, SortMetrics&)`. It uses zero-based indexing: a node at index `i` has children at `2*i+1` and `2*i+2` when those indices are within the active heap. Bottom-up heap construction and repeated root extraction are distinct phases. The analysis below describes the **implemented bottom-up version**; its relationship to the original 1964 construction should be explained in the historical reconstruction section.

### Correctness

A max heap maintains the invariant that every parent is at least as large as its children. The `heapify` function assumes both child subtrees are already max heaps. It compares the current node with the existing children, stops if the current node is largest, and otherwise swaps it with the larger child and continues downward. After the swap, the former root position satisfies the heap property; only the affected child subtree may still need repair. Each iteration moves down one level, so the procedure terminates and restores the heap property.

In `build_max_heap`, the leaves are already heaps of size one. Processing every internal node from the last parent to the root ensures its children have already been processed. Therefore, after the loop, the entire array is a max heap.

During extraction, the root is the maximum of the unsorted prefix. Swapping it with the last element of that prefix extends the sorted suffix by one element. All previously extracted elements are at least as large as every remaining element, and the suffix remains in ascending order. Heapifying the shortened prefix restores the max-heap invariant. The prefix decreases by one element on each iteration, and after the final iteration the whole array is sorted. Because sorting consists of swaps between array indices, the output is a permutation of the input, including repeated or negative values. Inputs of size zero and one are returned without any indexing or comparisons.

### Time and auxiliary space

For an active heap of size `k`, a sift-down can traverse at most `floor(log2(k))` levels, performing at most two key comparisons and one index swap per visited internal node. The bottom-up build phase takes O(n), not O(n log n): most nodes are near the leaves and their subtrees have small heights. Summing the heights of the nodes gives a geometric weighted sum bounded by a constant times n, because there are O(n/2^h) nodes of height at least h.

In the extraction phase, n−1 root swaps occur, each followed by a sift-down costing O(log k) in the worst case. Hence the total worst-case cost is O(n log n); comparison sorting of arbitrary distinct keys requires Ω(n log n) comparisons in the worst case, giving a tight Θ(n log n) bound. For uniformly random permutations of distinct keys, the average comparison complexity is likewise Θ(n log n), by the average-depth lower bound for comparison decision trees and the same upper bound. The benchmark's random distribution permits duplicates, so it is not precisely that theoretical probability model.

For this particular implementation, the best case is Θ(n), which is attained on all-equal keys. The strict `>` comparison causes each sift-down to stop at the current root without a heap-repair swap. For n ≥ 3:

- During the build, each actual tree edge is checked once, giving n−1 comparisons.
- After extraction, the shortened heaps have sizes n−1, n−2, ..., 1. At their roots, there are two children for each size ≥ 3, one child for size 2, and none for size 1. This gives 2(n−3)+1 = 2n−5 extraction comparisons.
- Total key comparisons: **3n−6**; total index swaps: **n−1** (the unconditional root/last-index swaps are counted even when the keys are equal).

The extraction loop always performs n−1 index swaps for n ≥ 2 even when no repair is needed, so no nontrivial input takes asymptotically less than linear work in this implementation.

| Property | Implemented Heap Sort |
|---|---|
| Build heap | O(n) |
| Worst-case total time | Θ(n log n) |
| Average comparisons, uniformly random distinct-key permutations | Θ(n log n) |
| Best case (e.g. all-equal keys) | Θ(n) |
| Auxiliary working space during `sort` | O(1) |
| Stable | No |

Heap Sort is in-place and is not stable because distant swaps may reorder equal-key records. The implementation uses iterative sift-down rather than recursion, so no size-dependent call stack or temporary scratchpad is required. The `SortBuffer` itself owns a raw heap-allocated array of n integers, which is input storage, not auxiliary sorting space. Construction, copying and ownership management of that buffer are considered separately from the sort. `SortMetrics` counts actual key-to-key comparisons and swaps between indices, rather than loop conditions or individual assignments within a swap.

## Correctness testing and memory safety

The automated validation suite (`tests/test_heapsort.cpp`) compares every output element with a trusted `std::sort` reference. This checks both nondecreasing order and preservation of the input multiset. The program fails explicitly on a mismatch, independently of whether assertions are enabled. Cases include empty and singleton buffers, duplicates, negative integers, extreme values (`INT_MIN` and `INT_MAX`), ascending and descending inputs, all-equal keys, five-key distributions, and sizes bordering complete binary heap boundaries. Random inputs use recorded fixed seeds for reproducibility.

The suite includes 29,524 exhaustive cases covering every array of length 0 through 9 over the alphabet {-1, 0, 1}, plus 191 targeted and generated cases, for **29,715 sorting cases** in total. The largest tested array contains 1,000,000 integers. Additional ownership checks cover deep copies, move construction and assignment, empty buffers, self-assignment, and sorting a moved-from buffer. Counter checks ensure that metrics reset on each call, zero or one element produces no comparisons or swaps, exact counts hold for two-element and all-equal cases, and auxiliary-memory counters remain zero.

All 29,715 cases passed on the experimental machine using GCC 13.3.0, C++20 and `-O2 -Wall -Wextra -Werror`. The same suite passed again with `-fsanitize=address,undefined -fno-omit-frame-pointer`, with AddressSanitizer leak detection enabled and sanitizer errors configured to halt execution. No sanitizer errors or memory leaks were reported for the tested executions. This is strong empirical evidence for correctness and memory safety, not a proof of memory safety for every possible execution.

Reproduction: `bash scripts/run_tests.sh`. The actual logs are available in [`results/test_results.txt`](results/test_results.txt) and [`results/memory_safety.txt`](results/memory_safety.txt). Umair's earlier smoke tests also passed when compiled using the required flags and when run under AddressSanitizer with leak detection enabled.

## Experimental evaluation

### Experimental setup and methodology

The recorded benchmark session was conducted on 19 December 2026 in Ubuntu 24.04.4 LTS running under WSL2. The execution environment is documented in [`results/environment.txt`](results/environment.txt).

| Environment component | Recorded value |
|---|---|
| CPU | Intel Core i5-8300H @ 2.30 GHz |
| Logical processors / physical cores | 8 / 4 (reported by WSL) |
| Cache capacities (reported) | L1 data 128 KiB total, L2 1 MiB total, L3 8 MiB |
| Available memory reported to WSL | 8,071,384 kB (approximately 7.7 GiB) |
| Operating system | Ubuntu 24.04.4 LTS, WSL2; Linux 6.6.87.2-microsoft-standard-WSL2, x86-64 |
| Compiler | GCC 13.3.0 |
| Build flags | `-std=c++20 -O2 -Wall -Wextra -Werror` |

We selected six input sizes: 100, 1,000, 10,000, 100,000, 500,000 and 1,000,000. Five input distributions exercise different sift-down behaviours:

| Workload | Generation method | Purpose |
|---|---|---|
| Random | MT19937 keys mapped into [−1,000,000, 1,000,000] | Broad, mixed keys |
| Sorted | 0, 1, ..., n−1 | Ascending order; not already a max heap |
| Reverse | n−1, ..., 1, 0 | Descending order; already satisfies the max-heap property before extraction |
| Few unique | MT19937 keys mapped into {−2, −1, 0, 1, 2} | Many repeated keys |
| All equal | Every key is 7 | Early termination of sift-down; exact linear-case prediction |

For each size/distribution pair, an unrecorded warm-up was followed by seven timed trials. The 30 groups contain **210 measured trials** in total. Random workloads use the seed `20261219 + 10000*size_index + 100*distribution_index + trial`, where indices start at zero and the measured trial index is 1–7. Seeds are recorded in the raw CSV, and random inputs use MT19937 modulo mapping. Ordered and all-equal workloads have identical values in repeated trials, while the two pseudorandom distributions vary by recorded seed.

The professor's `ScopedTimer`, based on `std::chrono::steady_clock`, measures the instrumented `sort` call after metric reset. Input generation, `SortBuffer` allocation and copying, reference sorting and CSV output occur outside the measurement. Every result is checked against `std::sort`. This baseline is only a correctness oracle: its runtime is not recorded, and no claim is made that Heap Sort is faster or slower than `std::sort`.

For each trial we record key comparisons, index swaps, auxiliary-buffer moves, temporary heap allocations, peak auxiliary bytes and elapsed microseconds. The reported aggregate is the median of seven trials; runtime error bars represent the minimum and maximum observed values, not confidence intervals. The raw measurements are in [`results/results.csv`](results/results.csv), and aggregated values and normalised quantities are in [`results/summary.csv`](results/summary.csv). Reproduce the study using `bash scripts/run_benchmarks.sh`.

### Results

The table below reports the actual medians for the largest input size, n = 1,000,000. Runtime conversions are rounded to three decimal places; operation counts are exact integer medians.

| Input distribution | Median runtime (ms) | Key comparisons | Index swaps |
|---|---:|---:|---:|
| Random | 113.780 | 36,793,318 | 19,048,112 |
| Sorted | 56.144 | 37,692,069 | 19,787,792 |
| Reverse | 61.383 | 36,001,436 | 18,333,408 |
| Few unique | 53.314 | 29,779,278 | 15,057,017 |
| All equal | 4.397 | 2,999,994 | 999,999 |

![Median Heap Sort runtime, minimum and maximum across seven trials per experiment group, log-log axes.](results/graphs/runtime.png)

**Figure — Runtime versus input size.** All workloads show increasing elapsed time. The all-equal workload is consistently much faster, while the random workload is the slowest at every tested size. At one million elements, random input takes approximately 25.9 times as long as all-equal input. The sorted, reverse and five-key distributions lie between these extremes.

![Normalised key comparisons C(n) divided by n log2(n) for the five input distributions.](results/graphs/comparisons_normalised.png)

**Figure — Normalised comparison counts.** Dividing the median key-comparison count by n log2(n) provides a more informative check of the theory than raw timing alone. At n = 1,000,000, the ratios for random, sorted, reverse and few-unique inputs are approximately 1.846, 1.891, 1.806 and 1.494, respectively. Their ratios rise slowly or begin to level off with input size; this is consistent with n log n growth for these tested distributions. For all-equal inputs the ratio decreases from 0.443 at n = 100 to 0.151 at n = 1,000,000, as predicted by the linear comparison count 3n−6.

The observed scaling from 10,000 to 1,000,000 elements is another useful comparison. The input grows 100-fold and n log2(n) grows 150-fold; the measured growth factors are:

| Workload | Median time growth | Median comparison growth |
|---|---:|---:|
| Random | 171.2× | 156.3× |
| Sorted | 122.3× | 154.2× |
| Reverse | 126.9× | 158.8× |
| Few unique | 120.1× | 152.0× |
| All equal | 99.5× | 100.0× |

The first four comparison-growth factors are relatively close to the 150-fold n log2(n) reference. The exact all-equal count grows almost exactly 100-fold as predicted by linear complexity, and its measured runtime grows 99.5-fold. These observations support the analytical distinction between the logarithmic sift-down workload and the early termination case; finite experiments do not establish an asymptotic complexity bound by themselves.

The raw counts are presented separately in the [comparison-count graph](results/graphs/comparisons.png) and the [swap-count graph](results/graphs/swaps.png). Both show much lower costs for the all-equal workload. All 42 all-equal trials (six sizes times seven repetitions) satisfy the exact analytical counts 3n−6 comparisons and n−1 swaps. In all **210** measured trials, auxiliary buffer moves, temporary heap allocations and peak scratchpad bytes were zero. This confirms that the instrumented implementation does not allocate scratchpads during sorting; the input buffer and constant-sized local variables are not included in the scratchpad metrics.

### Constant factors and limitations

Runtime does not follow comparison counts alone. For example, at one million elements sorted input performs about 2.4% more comparisons and 3.9% more swaps than random input, yet the random workload takes about 2.03 times as long. Ascending, descending and random sequences can produce different branch outcomes and memory-access patterns as the heap is repaired. The input array of one million `int` values occupies about 3.8 MiB on the tested 32-bit-int platform, which is larger than the aggregate L2 cache reported by WSL but smaller than the reported L3 capacity. Cache behaviour, branch prediction, and CPU-frequency variation are plausible contributors; hardware performance counters were not collected, so the experiment cannot establish which factor caused the runtime difference.

The [normalised-runtime graph](results/graphs/runtime_normalised.png) shows that the cost per n log2(n) is not constant across all sizes and workloads, which is expected for wall-clock measurements. At the largest size the observed min-to-max time span is about 1.5%–4.8% of the median, depending on distribution; small inputs can be more affected by timing overhead and scheduling fluctuations. The experiments were conducted on one WSL2 environment using instrumented comparisons and swaps, with a fixed workload order, seven repetitions and no explicit CPU affinity. OS and Windows host activity, power state, clock changes, instrumentation and warm-cache effects may influence timings. The results should be treated as evidence for this implementation and environment, not universally applicable performance constants or a worst-case input search.

### Evaluation conclusion

The experiments agree with the code-level analysis: iterative max-heap sorting uses constant auxiliary working storage; bottom-up construction and repeated extraction give Θ(n log n) worst-case time, while equal keys can cause early termination and a linear total cost. The exact all-equal comparison and swap formulas match every measured trial. For the other tested distributions, normalised comparison counts and growth factors broadly follow n log n. The distinction between deterministic operation counts and variable elapsed time illustrates why theoretical and practical analyses complement each other. In particular, a smaller comparison count does not guarantee a shorter runtime on modern hardware.

## Evolution, modern relevance and references (pending)

To be integrated: academically supported subsequent developments, modern descendants or applications, and the completed bibliography. Separate historical evidence from the technical analysis of the implementation above.
