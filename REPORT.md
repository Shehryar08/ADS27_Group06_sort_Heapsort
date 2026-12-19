# Algorithmic Heritage Initiative — Heap Sort (1964)

**Group 06 · Algorithms and Data Structures, Part I · University of Trento · 2026–2027**

## 1. Historical origin and research question

In June 1964 J. W. J. Williams published Algorithm 232, *Heapsort*, in *Communications of the ACM*, volume 7, number 6, pages 347–348 [1]. The primary source records receipt on 1 October 1963, revision on 15 February 1964, and Williams's affiliation with Elliott Bros. (London) Ltd., Borehamwood, England. We use both the publication record and a scan of the algorithm reproduced in *Collected Algorithms from CACM* [1]. This is a historical primary source, not a reconstruction taken only from a modern algorithms textbook.

Our research question is how the compact heap representation and minimum-selection procedures in Williams's original paper evolved into the in-place heapsort used in modern implementations, and which of their design trade-offs remain observable today. We reconstruct Williams's four procedures from the primary source and implement a separate reference version; we then study a modern, iterative max-heap version with automated correctness checks and reproducible experiments.

## 2. Author, motivating problem and computational setting

### The author and application context

Williams (known as Bill) was a computer scientist associated with Elliott Brothers during the early 1960s. The company's importance to British computing and its surviving 803 systems are documented by The National Museum of Computing [2]. His obituary reports that he subsequently moved from the United Kingdom to Ottawa in 1974, worked at Bell-Northern Research and Nortel, and retired in 1995 [3].

Williams's January 1964 article on the Elliott Simulator Package provides useful contemporaneous context [4]. It describes a package of ALGOL procedures for simulation, with processing of event sequences and dynamic storage. Selecting the smallest time stamp among pending events is a natural priority-based operation in discrete-event simulation. This explains why efficient selection can matter beyond one-off sorting. It is not evidence that the simulator specifically used Algorithm 232; Williams's own heapsort paper separately identifies repeated selection of the least member of a changing collection as an application [1].

### Why the algorithm was needed

Williams explicitly related his work to earlier tree-based sorting methods and sought to remove the need for stored links between nodes [1]. An array of contiguous keys can encode a complete binary tree through arithmetic on positions, so no additional next, parent or child pointer fields are needed. A conventional linked tree generally stores both values and link information; the implicit representation leaves more storage available for useful data. Maintaining a heap does not require the entire array to be sorted or every pair of nodes to be ordered.

The original paper identifies three applications: replacement-selection sorting (useful when generating sorted runs), sorting an array, and repeatedly finding the least element as new items arrive [1]. Thus the contribution is both a sorting technique and a way to maintain a compact priority structure.

### Computational limits of the period

A contemporaneous October 1962 description of the Elliott 803 reports a basic memory of 4,096 words of 39 bits and a working rate of roughly 1,500 operations per second [5]. An account of the machine's architecture describes serial arithmetic, limited address fields and comparatively costly arithmetic instructions [6]. The National Museum of Computing also documents surviving 803 hardware and its ALGOL-60 compiler [2]. These sources give an example of the limited-memory, word-oriented machines of the era; they do not establish which machine Williams used for Algorithm 232 or the number of cycles his algorithm took on it.

This context explains the paper's assumptions: keys fit in individual machine words, occupy consecutive array positions, and do not require explicit tree links. Arithmetic on indices replaces storage-intensive pointer fields, while limiting movements along a tree path avoids unnecessary scanning. The modern implementation retains the compact layout, but uses C++ `int` values, a raw contiguous dynamically allocated buffer and zero-based indices instead of assuming historical word sizes. The execution environment for our modern experiments is very different; the historical machine information must not be used to predict modern runtimes.

### Earlier sorting approaches and their trade-offs

Sorting was already well studied by the time Williams published Algorithm 232. Knuth credits John von Neumann with proposing merging in 1945 [7]. Shell's 1959 method improved insertion-based sorting by organising comparisons across decreasing gaps [8]. Hoare published an algorithmic description of quicksort in 1961 and a fuller article in 1962 [9]. These approaches offered different trade-offs; the conventional merging variant uses additional storage, while partition-based quicksort has good expected performance but can take quadratic time on unfavourable inputs [9, 14].

Most directly, Williams cites Floyd's 1962 Treesort (Algorithm 113), Kaupe's Algorithms 143 and 144, and Iverson's tournament method [1, 10]. His insertion procedure repairs order from a leaf toward the root, whereas his combined insertion/extraction procedure repairs order downwards from the root. The combination of these directions is a historically important design choice. Floyd's earlier Treesort is a documented antecedent, not evidence that all kinds of tree sorting are equivalent; the distinguishing feature of Williams's heap is the implicit dense array representation.

## 3. Reconstruction of Williams's Algorithm 232

### Historical notation and contract

The primary source contains four ALGOL-style procedures rather than a standalone, fully specified ascending-array sorting driver [1]. Williams uses a **min heap** with logical indices 1 through n:

- Parent of i, for i > 1: floor(i/2).
- Children of i: 2i and 2i+1, when within the active range.
- Invariant: A[floor(j/2)] ≤ A[j] for 2 ≤ j ≤ n; the root A[1] is a minimum.

For instance, A = [1, 4, 3, 7, 5] is a valid min heap but not a sorted array. The following pseudocode is our reconstruction of the published logic using structured loops and explicit return values. It retains the original one-based notation to make the mapping legible. We use `size` to mean the number of active keys, distinguish this from physical buffer capacity, and explicitly preserve the input value before moving existing keys. The checks for empty heaps and missing children are modern clarifications described below; the pseudocode is not a verbatim transcription.

### INHEAP(A, size, key): insert a key

Precondition: A[1..size] is a min heap and storage for the added element exists. Return the updated size.

```text
size ← size + 1
hole ← size
while hole > 1:
    parent ← floor(hole / 2)
    if A[parent] ≤ key:
        break
    A[hole] ← A[parent]
    hole ← parent
A[hole] ← key
return size
```

The ancestors that are larger than the incoming key move one position down along the insertion path; the key occupies the remaining hole. This preserves the ordering of unaffected subtrees and restores the heap along that path. At most the height of the heap is traversed, so insertion is O(log n) worst case.

### SWOPHEAP(A, size, key): add then extract a minimum

Precondition: A[1..size] is a min heap. Return the smallest key among the existing keys and the incoming key; the remaining heap keeps the original size.

```text
if size = 0:
    return key
if key ≤ A[1]:
    return key
minimum ← A[1]
hole ← 1
while 2 × hole ≤ size:
    child ← 2 × hole
    if child + 1 ≤ size and A[child + 1] < A[child]:
        child ← child + 1
    if A[child] ≥ key:
        break
    A[hole] ← A[child]
    hole ← child
A[hole] ← key
return minimum
```

If the incoming value is itself a minimum, the procedure returns it without moving any heap key. Otherwise the old root is returned, the smaller child is moved upwards as necessary and the incoming key fills the final hole. This restores min-heap order in O(log n) worst-case work. It is logically equivalent to insertion followed by minimum extraction but need not physically perform both operations.

### OUTHEAP(A, size): extract the existing minimum

Precondition: size ≥ 1 and A[1..size] is a min heap. Return the removed key and updated size.

```text
last ← A[size]
size ← size - 1
minimum ← SWOPHEAP(A, size, last)
return (minimum, size)
```

Removing the last leaf leaves a heap; applying the combined operation to that shortened heap with the removed leaf preserves exactly the multiset of all original keys except the smallest. For a one-element heap, the result is that single element and the new heap is empty.

### SETHEAP(A, n): construct the original heap

```text
if n < 2:
    return
size ← 1
for i ← 2 to n:
    key ← A[i]
    size ← INHEAP(A, size, key)
```

After processing position i, the first i keys form a min heap. Each next element is inserted into the existing prefix. For a decreasing sequence of distinct values, insertion can move each new minimum through a logarithmic-height path, so the worst-case construction is Θ(n log n). This differs from Floyd's later bottom-up construction, whose total height sum is O(n).

### Ascending sort driver (our documented adaptation)

Williams gives the heap primitives and proposes their use in sorting but does not print this entire ascending-sort wrapper [1]. For comparison with the professor's interface, our reference driver uses a separate output buffer, extracts the minima in ascending order, and copies them back into the original buffer:

```text
WILLIAMS_SORT(A, n):
    if n < 2:
        return
    allocate B[1..n]
    SETHEAP(A, n)
    size ← n
    for i ← 1 to n:
        (B[i], size) ← OUTHEAP(A, size)
    for i ← 1 to n:
        A[i] ← B[i]
    release B
```

At every extraction, the output prefix contains the smallest keys already removed, in ascending order; all remaining keys are held in the heap prefix. The next extraction appends the least remaining value, preserving that invariant. After n iterations the heap is empty and the output has every original key exactly once. Because the heap operations modify the original buffer, the output is kept separate until all extraction is complete.

### Historical ambiguities, C++ mapping and deliberate decisions

| Source property or ambiguity | Our explicit decision and rationale |
|---|---|
| `SETHEAP` begins with one valid key and performs insertion; the printed loop does not separately handle n = 0 or n = 1 | Return before reading data for both cases. Treat the first element as the initial heap only when n ≥ 2. |
| `SWOPHEAP` describes the empty case but initially refers to the first array element | Return the incoming value immediately when the active heap is empty, with no array access. This satisfies the stated contract. |
| The printed `SWOPHEAP` can place the incoming key in A[n+1] to handle a missing right child | Check the actual child bound explicitly and do not read/write a sentinel beyond the active heap. When a missing child would have been represented by the incoming key, it cannot require a downward shift. |
| One-based ALGOL notation and size updates through procedure parameters | Translate to C++ zero-based storage and explicit reference parameters or return values: parent `(i-1)/2`, children `2*i+1`, `2*i+2`. |
| Historical path repair uses assignments of larger ancestors or smaller children, not complete swaps at every level | Retain hole-based movement in `src/WilliamsHeapSort.cpp`. The supplied swaps metric remains zero for this reconstruction; internal key shifts are not represented by that metric. |
| Historical paper concerns individual machine-word items, and does not specify a whole ascending-array driver | Use `int` and the required `SortBuffer`; add a separate owned temporary buffer for the output and record its allocation and transfers. This data movement and O(n) auxiliary-space choice are properties of our wrapper, not attributed to Williams's brief paper. |
| Child-index arithmetic, empty arrays and ownership on a modern machine | Use guarded `std::size_t` arithmetic in the C++ implementation and RAII ownership through the raw-pointer `SortBuffer`. Test empty, singleton, integer limits, duplicates and large arrays. |

A later historical example reinforces the need for such distinctions: Richard L. Sites's 1974 study of Floyd's Treesort3 analysed termination and machine arithmetic limitations, including cases involving comparison on the CDC 6600 [12]. Correct abstract heap logic does not automatically ensure safe array bounds or machine arithmetic. Our checks concern the C++ representations used here, not a claim that the original code was incorrect on every historical machine.

### From Williams to our modern implementation

Floyd published Algorithm 245, *Treesort 3*, in December 1964 [11]. His text explicitly distinguishes his revised method from Williams by sorting within the array. The reproduced program repairs subtrees starting at the last internal nodes and works toward the root, then repeatedly moves the maximum into its final position. Floyd uses hole-style movement within subtrees and combines the root repair with the extraction loop; our modern version uses swaps at each repair level, a separate build pass and zero-based indices. It preserves the same modern heap-sort strategy but is not a verbatim reproduction of either historical source.

| Feature | Williams source / our reference wrapper | Main modern implementation |
|---|---|---|
| Public routine | `heritage::williams::sort(SortBuffer&, SortMetrics&)` | `heritage::sort(SortBuffer&, SortMetrics&)` (required interface) |
| Source indexing | 1-based; reconstructed in C++ as 0-based | 0-based |
| Heap invariant | Min heap | Max heap |
| Construction | Repeated INHEAP insertion, Θ(n log n) worst case | Bottom-up sift-down, Θ(n) |
| Extraction | Repeated OUTHEAP, based on SWOPHEAP | Move maximum to end and repair shortened heap |
| Internal heap movement | Hole-based assignments | In-place index swaps |
| Ascending output | Our separate output-and-copy driver | In-place sorted suffix |
| Overall worst-case time | Θ(n log n) | Θ(n log n) |
| Auxiliary sorting storage | Θ(n), due to our output driver | Θ(1), ignoring input storage |

Both approaches satisfy a heap invariant and use the same professor-provided metrics types. The separate historical version supplies executable evidence that we understand the source itself; the required main entry point retains the tested modern implementation and its original 210-trial experimental dataset. We do not present those timings as measurements of Williams's reference version.

## 4. Historical reconstruction validation and controlled counter comparison

Run `bash scripts/run_historical_checks.sh` from the repository root. This compiles the Williams-style reference using the professor's flags, exercises it against `std::sort`, then repeats with AddressSanitizer, leak detection and UndefinedBehaviorSanitizer enabled before writing a deterministic comparison CSV.

The historical suite contains **29,575 sorting cases**: 29,524 exhaustive small arrays over {-1, 0, 1}, six targeted boundary cases, and 45 larger cases on five distributions. It includes a one-million-element array, values at the limits of `int`, and exact metric checks. The normal suite passed on the experimental machine using GCC 13.3.0. The repeated AddressSanitizer and UndefinedBehaviorSanitizer run with leak detection enabled also passed, with no errors or leaks reported. The actual results are recorded in `results/historical_test_results.txt` and `results/historical_memory_safety.txt` after execution.

The comparison program (`benchmarks/compare_variants.cpp`) uses the same deterministic input for both versions, verifies every output against `std::sort`, and records comparisons, swaps and scratchpad metrics in `results/historical_comparison.csv`. It uses n = 1,000, 10,000 and 100,000, each with a pseudorandom workload (MT19937 seed 20261219), descending distinct keys and equal keys. These nine paired cases compare hardware-independent counts, not elapsed times. The expected counts below were obtained by executing the two implementations with the fixed inputs in the development environment; the provided script reproduces them locally. Byte counts assume four-byte `int` values.

| n = 100,000 | Williams reference: comparisons | Modern: comparisons | Reference scratch bytes | Modern scratch bytes |
|---|---:|---:|---:|---:|
| Random | 3,159,898 | 3,019,713 | 400,000 | 0 |
| Reverse | 4,356,838 | 2,926,640 | 400,000 | 0 |
| All equal | 199,998 | 299,994 | 400,000 | 0 |

On descending distinct inputs, repeated min-heap insertion repeatedly moves new minima toward the root, while the same input already forms a max heap in the modern version. The historical variant makes about 49% more key comparisons at n = 100,000 on this workload; the counts include both build and extraction, so they do not separately measure construction complexity. On equal keys, the reconstructed historical algorithm performs one failed sift-up comparison per added key and one successful `key ≤ root` comparison for each nonempty shortened heap: 2(n−1) key comparisons for n ≥ 2. For the output wrapper, it performs exactly 2n transfers to/from the auxiliary buffer, allocates one scratchpad of n integers and records zero index swaps, even though its internal shifts on nonuniform inputs are not represented by `element_swaps`. Our modern implementation's equal-key count of 3n−6 for n ≥ 3 is different because it checks children directly. A lower comparison count or zero swaps is not equivalent to a faster or more memory-efficient sort; the movement strategies and counters are different. The nine cases complement the main experiments without replacing their measured results.

## 5. Technical analysis of the implemented Heap Sort

The implementation sorts a contiguous `SortBuffer` of `int` values in ascending order using an iterative max heap and the interface `heritage::sort(SortBuffer&, SortMetrics&)`. It uses zero-based indexing: a node at index `i` has children at `2*i+1` and `2*i+2` when those indices are within the active heap. Bottom-up heap construction and repeated root extraction are distinct phases. The analysis below describes the **implemented bottom-up version**; its relationship to Williams’s original construction is explained in Sections 3 and 4 above.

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

## 6. Correctness testing and memory safety

The automated validation suite (`tests/test_heapsort.cpp`) compares every output element with a trusted `std::sort` reference. This checks both nondecreasing order and preservation of the input multiset. The program fails explicitly on a mismatch, independently of whether assertions are enabled. Cases include empty and singleton buffers, duplicates, negative integers, extreme values (`INT_MIN` and `INT_MAX`), ascending and descending inputs, all-equal keys, five-key distributions, and sizes bordering complete binary heap boundaries. Random inputs use recorded fixed seeds for reproducibility.

The suite includes 29,524 exhaustive cases covering every array of length 0 through 9 over the alphabet {-1, 0, 1}, plus 191 targeted and generated cases, for **29,715 sorting cases** in total. The largest tested array contains 1,000,000 integers. Additional ownership checks cover deep copies, move construction and assignment, empty buffers, self-assignment, and sorting a moved-from buffer. Counter checks ensure that metrics reset on each call, zero or one element produces no comparisons or swaps, exact counts hold for two-element and all-equal cases, and auxiliary-memory counters remain zero.

All 29,715 cases passed on the experimental machine using GCC 13.3.0, C++20 and `-O2 -Wall -Wextra -Werror`. The same suite passed again with `-fsanitize=address,undefined -fno-omit-frame-pointer`, with AddressSanitizer leak detection enabled and sanitizer errors configured to halt execution. No sanitizer errors or memory leaks were reported for the tested executions. This is strong empirical evidence for correctness and memory safety, not a proof of memory safety for every possible execution.

Reproduction: `bash scripts/run_tests.sh`. The actual logs are available in [`results/test_results.txt`](results/test_results.txt) and [`results/memory_safety.txt`](results/memory_safety.txt). Umair's earlier smoke tests also passed when compiled using the required flags and when run under AddressSanitizer with leak detection enabled.

## 7. Experimental evaluation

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

## 8. Evolution, real-world relevance and legacy

The historical development did not end with Floyd. Dijkstra's published 1982 Smoothsort paper [13] addresses the lack of adaptability of conventional heapsort to nearly ordered data, retaining the logarithmic worst-case factor while providing linear performance on sufficiently ordered inputs. This differs from the early-stop equal-key case identified for our implementation: Smoothsort adapts to order in the sequence, not merely equality of keys.

Schaffer and Sedgewick published a more detailed analysis of heapsort in 1993 [15], studying the number of key movements for files with distinct keys and the implications for modified variants. Their assumptions matter: distinct-key best-case bounds on movements must not be confused with our equal-key input family, which allows the repair loop to stop early. Moreover, our professor-provided metrics distinguish index swaps and scratchpad transfers, so they cannot be equated directly with all the key assignments analysed in that paper.

In 1997 Musser proposed introspective sorting [14]. The algorithm begins with quicksort-style partitioning while monitoring the partition-depth limit and uses heapsort on problematic subproblems to bound the worst-case cost. This combines the typical speed of partitioning with heapsort's O(n log n) worst-case guarantee, at the price of hybrid control logic. This is a specific descendant of the heap-sort idea rather than merely another data structure based on trees.

### A concrete modern example: the GCC C++ standard library

The publicly documented GCC 13.1 libstdc++ source contains `__introsort_loop`, which calls `__partial_sort` on the entire remaining range when the depth limit becomes zero; that helper performs heap selection and heap sorting [16]. This is a real case of heap-based sorting in a widely used compiler's standard library. The C++ standard requires the comparison bound of `std::sort`, not that every implementation use this particular hybrid [17]. This is relevant to our project, whose correctness oracle is the GCC 13-family `std::sort`: it is an independently developed sorting routine against which we compare values, not an instrumented version of our submitted algorithm. We do not measure its execution time or claim that all `std::sort` implementations use heapsort.

### Heaps as reusable priority structures

Python's documented `heapq` standard-library module [18] exposes a zero-based min heap and supports inserting, removing the minimum, combined push/pop, and linear-time heapification. There is a direct conceptual connection to Williams's INHEAP, OUTHEAP, SWOPHEAP and SETHEAP, although the exact implementation and construction cost have changed. The `heappushpop` interface is particularly close to SWOPHEAP's logical insert-then-extract contract, while `heapify` uses the improved linear-time approach. A min heap's root makes the next-priority item available without a full sorted array, useful in event-driven simulations, scheduling and graph-search queues. The precise program using the priority structure determines how ties, priorities and changing tasks are represented.

Williams's central innovation—the implicit, densely packed tree with efficient priority operations—therefore remains useful even where pure heapsort is not the fastest general-purpose sorting routine. The source-to-code comparison and our observed measurements illustrate the legacy: algorithms can retain their structural idea while changing heap polarity, construction method, movement strategy and storage usage to meet new application and hardware requirements.

## 9. Conclusion

Williams's Algorithm 232 combined an implicit binary min heap, insertion along an upward path and minimum replacement/extraction along a downward path. Its compact representation addressed storage concerns in early computers and supported both sorting and repeated priority selection. The separately tested historical reconstruction preserves these operations while clarifying array bounds and the ascending-output driver. Floyd's later bottom-up in-place method provides the conceptual bridge to our required modern C++20 max-heap implementation.

The modern implementation's reproducible evaluation on 210 actual trials and 29,715 validated correctness cases shows how theoretical guarantees, input distributions and concrete operation counts complement empirical measurements. The historical reference and its deterministic count comparison highlight how later algorithm design choices change both cost and memory layout. Together, the two implementations make the origin, adaptation, experimental behaviour and modern relevance visible without pretending that one variant is a literal reproduction of the other.

## References

1. **Primary source:** J. W. J. Williams, “Algorithm 232: Heapsort,” *Communications of the ACM*, 7(6), 347–348, June 1964. [Article-specific DOI](https://doi.org/10.1145/512274.3734138). [Original Algorithms section DOI](https://doi.org/10.1145/512274.512284). [Scan reproduced in Collected Algorithms from ACM, vol. 2, p. 232-P 1-0 (PDF page 19)](https://bitsavers.trailing-edge.com/pdf/acm/collected_algorithms_from_acm/Collected_Algorithms_from_ACM_Volume_2_Algorithms_221-492_1980.pdf#page=19). The last source is the accessible facsimile of the algorithm supplied during the historical research, not a modern retelling.
2. The National Museum of Computing, “Elliott Brothers Computers.” [Museum collection and history](https://www.tnmoc.org/elliott-brothers-computers).
3. “J.W.J. Williams Obituary,” *Ottawa Citizen*, 4 October 2012. [Archived obituary](https://www.legacy.com/us/obituaries/legacyremembers/j-w-j-williams-obituary?id=44007949).
4. J. W. J. Williams, “E.S.P. The Elliott Simulator Package,” *The Computer Journal*, 6(4), 328–331, 1964. [DOI](https://doi.org/10.1093/comjnl/6.4.328).
5. “One if by land ...,” *Computers and Automation*, October 1962, advertisement-era industry report on the Elliott 503 and 803. [Archived issue, PDF page 34](https://ftpmirror.your.org/pub/misc/bitsavers/magazines/Computers_And_Automation/196210.pdf#page=34).
6. Computer Conservation Society, *Computer Resurrection*, issue 3, historical account of the Elliott 803. [Archived issue](https://www.cs.man.ac.uk/CCS/res/res03.htm).
7. D. E. Knuth, *The Art of Computer Programming*, vol. 3: *Sorting and Searching*, 2nd ed., Addison-Wesley, 1998, §5.2.4, pp. 158–168. See also E. W. Weisstein, [“Merge Sort,” MathWorld](https://mathworld.wolfram.com/MergeSort.html), which credits Knuth's historical attribution to John von Neumann.
8. D. L. Shell, “A High-Speed Sorting Procedure,” *Communications of the ACM*, 2(7), 30–32, 1959. See P. E. Black and A. S. Kagel, [“Shell sort,” NIST Dictionary of Algorithms and Data Structures](https://xlinux.nist.gov/dads/HTML/shellsort.html).
9. C. A. R. Hoare, “Algorithm 64: Quicksort,” *Communications of the ACM*, 4(7), 321, 1961, [DOI](https://doi.org/10.1145/366622.366644); “Quicksort,” *The Computer Journal*, 5(1), 10–16, 1962, [DOI](https://doi.org/10.1093/comjnl/5.1.10).
10. K. E. Iverson, *A Programming Language*, John Wiley & Sons, 1962, pp. 223–226; the tournament-sort reference is identified by Williams [1] and [NIST's tournament-sort entry](https://xlinux.nist.gov/dads/HTML/tournamentSort.html). R. W. Floyd, Algorithm 113, *Communications of the ACM*, 5(8), 434, 1962; A. F. Kaupe Jr., Algorithms 143 and 144, *Communications of the ACM*, 5(12), 604, 1962 (as identified in Williams's contemporary references [1]). [Facsimile of the earlier Floyd algorithm](https://bitsavers.org/pdf/acm/collected_algorithms_from_acm/Collected_Algorithms_from_ACM_Volume_1_Algorithms_1-220_1980.pdf#page=158).
11. R. W. Floyd, “Algorithm 245: Treesort,” *Communications of the ACM*, 7(12), 701, December 1964. The reproduced algorithm is entitled *TREESORT 3*. [DOI](https://doi.org/10.1145/355588.365103); [facsimile and certifications, PDF page 37](https://bitsavers.trailing-edge.com/pdf/acm/collected_algorithms_from_acm/Collected_Algorithms_from_ACM_Volume_2_Algorithms_221-492_1980.pdf#page=37).
12. R. L. Sites, *Certification of Algorithm 245 [M1] TREESORT3: Proof of Clean Termination — A New Kind of Partial Certification*, Stanford technical report collection, CS-TR-74-417, 1974. [Archived report, including Floyd's algorithm](https://bitsavers.trailing-edge.com/pdf/stanford/Stanford_CS_TR_Collection_2025-12-12/OCR/CS-TR-74-417-ocr.pdf).
13. E. W. Dijkstra, “Smoothsort, an alternative for sorting in situ,” *Science of Computer Programming*, 1(3), 223–233, May 1982. [DOI](https://doi.org/10.1016/0167-6423(82)90016-8); [author's manuscript, EWD 796a](https://www.cs.utexas.edu/~EWD/transcriptions/EWD07xx/EWD796a.html).
14. D. R. Musser, “Introspective Sorting and Selection Algorithms,” *Software: Practice and Experience*, 27(8), 983–993, 1997. [DOI](https://onlinelibrary.wiley.com/doi/abs/10.1002/%28SICI%291097-024X%28199708%2927%3A8%3C983%3A%3AAID-SPE117%3E3.0.CO%3B2-%23); [author's project description](https://www.cs.rpi.edu/~musser/gp/algorithms.html).
15. R. Schaffer and R. Sedgewick, “The Analysis of Heapsort,” *Journal of Algorithms*, 15(1), 76–100, 1993. [DOI](https://doi.org/10.1006/jagm.1993.1031).
16. GNU Project, GCC 13.1 libstdc++ source, `stl_algo.h`, particularly `__introsort_loop` and `__partial_sort`. [Official source documentation](https://gcc.gnu.org/onlinedocs/gcc-13.1.0/libstdc%2B%2B/api/a00698_source.html).
17. cppreference, [“std::sort”](https://en.cppreference.com/w/cpp/algorithm/sort), C++ standard-library comparison complexity and implementation notes.
18. Python Software Foundation, [“heapq — Heap queue algorithm”](https://docs.python.org/3/library/heapq.html), Python standard-library documentation.

Online resources reviewed 19 December 2026. Project-specific measurements, scripts, logs and graphs are cited by their repository paths in the technical analysis. Haider's historical research and source scan form the basis of the historical sections; the structured pseudocode, comparisons, modern bounds and separate executable reconstruction are subsequent group integration work, not verbatim material from the papers.
