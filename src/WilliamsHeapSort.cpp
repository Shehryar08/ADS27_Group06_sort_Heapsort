#include "WilliamsHeapSort.hpp"

#include <cstddef>

namespace heritage::williams {
namespace {
// INHEAP: add key to a heap containing active elements. As in the original,
// create a hole and shift ancestors downward rather than swapping keys.
void inheap(int* const a, std::size_t& active, const int key, SortMetrics& m) noexcept {
    std::size_t hole = active++;
    while (hole != 0) {
        const std::size_t parent = (hole - 1) / 2;
        ++m.comparisons;
        if (!(key < a[parent])) break;
        a[hole] = a[parent];
        hole = parent;
    }
    a[hole] = key;
}

// SWOPHEAP: logically insert key and extract the smallest, preserving size.
// An explicit empty guard and child bounds replace the original sentinel slot.
int swopheap(int* const a, const std::size_t active, const int key,
             SortMetrics& m) noexcept {
    if (active == 0) return key;
    ++m.comparisons;
    if (key <= a[0]) return key;
    const int minimum = a[0];
    std::size_t hole = 0;
    // Avoid overflow in calculation of the left child and unsigned underflow.
    while (active >= 2 && hole <= (active - 2) / 2) {
        std::size_t child = 2 * hole + 1;
        if (child + 1 < active) {
            ++m.comparisons;
            if (a[child + 1] < a[child]) ++child;
        }
        ++m.comparisons;
        if (!(a[child] < key)) break;
        a[hole] = a[child];
        hole = child;
    }
    a[hole] = key;
    return minimum;
}

// OUTHEAP: shorten the heap by removing its last leaf, then combine that
// leaf with the shortened heap via SWOPHEAP to extract the old minimum.
// Precondition: active > 0.
int outheap(int* const a, std::size_t& active, SortMetrics& m) noexcept {
    const int last = a[active - 1];
    --active;
    return swopheap(a, active, last, m);
}

// SETHEAP: grow a min heap by repeated INHEAP insertions (not Floyd's build).
void setheap(int* const a, const std::size_t n, SortMetrics& m) noexcept {
    if (n < 2) return;
    std::size_t active = 1;
    for (std::size_t i = 1; i < n; ++i) {
        const int key = a[i]; // copy before shifting the existing heap
        inheap(a, active, key, m);
    }
}
} // namespace

void sort(SortBuffer& buf, SortMetrics& m) {
    m.reset();
    ScopedTimer timer(m.elapsed_us);
    const std::size_t n = buf.size();
    if (n < 2) return;
    // The historical paper provides heap operations, not this sorting wrapper.
    // An auxiliary raw array owned by SortBuffer collects the minima, then
    // its ordered sequence is copied into buf. Count the scratchpad, not buf.
    SortBuffer output(n);
    ++m.alloc_count;
    m.peak_aux_bytes = n * sizeof(int);
    int* const a = buf.begin();
    int* const ordered = output.begin();
    setheap(a, n, m);
    std::size_t active = n;
    for (std::size_t i = 0; i < n; ++i) {
        ordered[i] = outheap(a, active, m);
        ++m.buffer_moves;
    }
    for (std::size_t i = 0; i < n; ++i) {
        a[i] = ordered[i];
        ++m.buffer_moves;
    }
    // Internal shifts are not index-to-index swaps or auxiliary-buffer moves.
    // The SortMetrics interface has no separate counter for internal shifts.
}
} // namespace heritage::williams
