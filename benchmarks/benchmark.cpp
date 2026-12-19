#include "HeapSort.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <locale>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
constexpr std::array<std::size_t, 6> sizes{100, 1000, 10000, 100000, 500000, 1000000};
constexpr std::array<std::string_view, 5> distributions{"random", "sorted", "reverse", "few_unique", "all_equal"};
constexpr unsigned repetitions = 7;
constexpr std::uint32_t base_seed = 20261219u;

std::vector<int> generate(std::size_t n, std::string_view distribution, std::uint32_t seed) {
    std::mt19937 rng(seed);
    std::vector<int> values(n);
    if (distribution == "random") {
        for (int& x : values) x = static_cast<int>(rng() % 2000001u) - 1000000;
    } else if (distribution == "sorted") {
        std::iota(values.begin(), values.end(), 0);
    } else if (distribution == "reverse") {
        std::iota(values.begin(), values.end(), 0);
        std::reverse(values.begin(), values.end());
    } else if (distribution == "few_unique") {
        for (int& x : values) x = static_cast<int>(rng() % 5u) - 2;
    } else if (distribution == "all_equal") {
        std::fill(values.begin(), values.end(), 7);
    } else {
        throw std::runtime_error("unknown distribution");
    }
    return values;
}

heritage::SortMetrics measure(std::size_t n, std::string_view distribution, std::uint32_t seed) {
    auto input = generate(n, distribution, seed);
    heritage::SortBuffer buffer(n);
    std::copy(input.begin(), input.end(), buffer.begin());
    heritage::SortMetrics m;
    // The timer is internal to heritage::sort: input generation, copying,
    // allocation of the input buffer, reference sorting and I/O are excluded.
    heritage::sort(buffer, m);
    std::sort(input.begin(), input.end());
    if (!std::equal(input.begin(), input.end(), buffer.begin())) {
        throw std::runtime_error("sort failed oracle check");
    }
    if (m.alloc_count || m.buffer_moves || m.peak_aux_bytes) {
        throw std::runtime_error("unexpected auxiliary-memory metrics");
    }
    return m;
}
} // namespace

int main() {
    try {
        std::cout.imbue(std::locale::classic());
        std::cout << "n,distribution,trial,seed,comparisons,element_swaps,buffer_moves,alloc_count,peak_aux_bytes,elapsed_us\n"
                  << std::fixed << std::setprecision(6);
        for (std::size_t si = 0; si < sizes.size(); ++si) {
            for (std::size_t di = 0; di < distributions.size(); ++di) {
                const auto n = sizes[si];
                const auto distribution = distributions[di];
                const auto seed_base = base_seed + static_cast<std::uint32_t>(10000 * si + 100 * di);
                (void)measure(n, distribution, seed_base); // one unrecorded warm-up per group
                for (unsigned trial = 1; trial <= repetitions; ++trial) {
                    const std::uint32_t seed = seed_base + trial;
                    const auto m = measure(n, distribution, seed);
                    std::cout << n << ',' << distribution << ',' << trial << ',' << seed << ','
                              << m.comparisons << ',' << m.element_swaps << ',' << m.buffer_moves << ','
                              << m.alloc_count << ',' << m.peak_aux_bytes << ',' << m.elapsed_us << '\n';
                }
            }
        }
        if (!std::cout) throw std::runtime_error("failed to write benchmark output");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Benchmark failed: " << e.what() << '\n';
        return 1;
    }
}
