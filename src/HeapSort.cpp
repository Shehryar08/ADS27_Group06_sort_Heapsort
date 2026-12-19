#include "HeapSort.hpp"

#include <cstddef>
#include <utility>

#include "metrics.hpp"

namespace heritage {
namespace {

// Restores the max-heap property in the subtree rooted at root.
// heap_size is the number of elements currently belonging to the heap.
void heapify(int* data,
             const std::size_t heap_size,
             std::size_t root,
             SortMetrics& metrics) noexcept {
    while (heap_size >= 2 && root <= (heap_size - 2) / 2) {
        const std::size_t left = (2 * root) + 1;
        const std::size_t right = left + 1;
        std::size_t largest = root;

        ++metrics.comparisons;
        if (data[left] > data[largest]) {
            largest = left;
        }

        if (right < heap_size) {
            ++metrics.comparisons;
            if (data[right] > data[largest]) {
                largest = right;
            }
        }

        if (largest == root) {
            return;
        }

        std::swap(data[root], data[largest]);
        ++metrics.element_swaps;
        root = largest;
    }
}

void build_max_heap(int* data,
                    const std::size_t size,
                    SortMetrics& metrics) noexcept {
    for (std::size_t i = size / 2; i > 0; --i) {
        heapify(data, size, i - 1, metrics);
    }
}

} // namespace

void sort(SortBuffer& buf, SortMetrics& metrics) {
    metrics.reset();
    ScopedTimer timer(metrics.elapsed_us);

    const std::size_t size = buf.size();
    if (size < 2) {
        return;
    }

    int* const data = buf.begin();
    build_max_heap(data, size, metrics);

    for (std::size_t heap_size = size; heap_size > 1; --heap_size) {
        std::swap(data[0], data[heap_size - 1]);
        ++metrics.element_swaps;

        heapify(data, heap_size - 1, 0, metrics);
    }
}

} // namespace heritage
