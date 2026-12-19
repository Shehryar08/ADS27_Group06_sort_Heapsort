#include "HeapSort.hpp"
#include "WilliamsHeapSort.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

// Deterministic counter comparison, not a timing experiment. Historical and
// modern implementations have different movement/auxiliary-storage semantics.
int main() {
    try {
        constexpr unsigned seed = 20261219u;
        std::cout << "n,distribution,seed,williams_comparisons,williams_swaps,williams_buffer_moves,williams_alloc_count,williams_peak_aux_bytes,modern_comparisons,modern_swaps,modern_buffer_moves,modern_alloc_count,modern_peak_aux_bytes\n";
        for (std::size_t n : std::array<std::size_t, 3>{1000, 10000, 100000}) {
            for (std::string_view kind : {"random", "reverse", "all_equal"}) {
                std::vector<int> input(n);
                if (kind == "random") {
                    std::mt19937 rng(seed);
                    for (int& x : input) x = static_cast<int>(rng() % 2000001u) - 1000000;
                } else if (kind == "reverse") {
                    std::iota(input.begin(), input.end(), 0);
                    std::reverse(input.begin(), input.end());
                } else {
                    std::fill(input.begin(), input.end(), 7);
                }
                heritage::SortBuffer historical(n), modern(n);
                std::copy(input.begin(), input.end(), historical.begin());
                std::copy(input.begin(), input.end(), modern.begin());
                heritage::SortMetrics h, m;
                heritage::williams::sort(historical, h);
                heritage::sort(modern, m);
                std::sort(input.begin(), input.end());
                if (!std::equal(input.begin(), input.end(), historical.begin()) ||
                    !std::equal(input.begin(), input.end(), modern.begin())) {
                    throw std::runtime_error("variant comparison oracle mismatch");
                }
                std::cout << n << ',' << kind << ',' << seed << ',' << h.comparisons << ','
                          << h.element_swaps << ',' << h.buffer_moves << ',' << h.alloc_count << ','
                          << h.peak_aux_bytes << ',' << m.comparisons << ',' << m.element_swaps << ','
                          << m.buffer_moves << ',' << m.alloc_count << ',' << m.peak_aux_bytes << '\n';
            }
        }
        if (!std::cout) throw std::runtime_error("failed to write counter comparison");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n'; return 1;
    }
}
