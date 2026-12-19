#include "WilliamsHeapSort.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::size_t cases = 0;
void check(const std::vector<int>& input) {
    heritage::SortBuffer b(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) b.begin()[i] = input[i];
    auto reference = input;
    std::sort(reference.begin(), reference.end());
    heritage::SortMetrics m;
    m.comparisons = m.element_swaps = m.buffer_moves = 999;
    m.alloc_count = m.peak_aux_bytes = 999;
    m.elapsed_us = -1.0;
    heritage::williams::sort(b, m);
    for (std::size_t i = 0; i < reference.size(); ++i) {
        if (b.begin()[i] != reference[i]) throw std::runtime_error("oracle mismatch, n=" + std::to_string(input.size()));
    }
    const std::size_t n = input.size();
    if (b.size() != n || m.element_swaps != 0 || m.elapsed_us < 0.0 ||
        m.alloc_count != (n < 2 ? 0u : 1u) || m.peak_aux_bytes != (n < 2 ? 0 : n * sizeof(int)) ||
        m.buffer_moves != (n < 2 ? 0 : 2 * n)) throw std::runtime_error("incorrect metrics or size");
    if (n < 2 && m.comparisons != 0) throw std::runtime_error("trivial case comparisons");
    if (n == 2 && m.comparisons != 2) throw std::runtime_error("two-element comparisons");
    if (n >= 2 && std::all_of(input.begin(), input.end(), [&](int x) { return x == input.front(); }) &&
        m.comparisons != 2 * (n - 1)) throw std::runtime_error("all-equal comparison formula");
    ++cases;
}
}

int main() {
    try {
        check({}); check({1}); check({1, 2}); check({2, 1}); check({2, 2});
        check({std::numeric_limits<int>::min(), 0, std::numeric_limits<int>::max(), -1,
               std::numeric_limits<int>::min()});
        std::size_t combinations = 1;
        for (std::size_t n = 0; n <= 9; ++n, combinations *= 3) {
            for (std::size_t code = 0; code < combinations; ++code) {
                std::vector<int> input(n);
                std::size_t x = code;
                for (int& v : input) { v = static_cast<int>(x % 3) - 1; x /= 3; }
                check(input);
            }
        }
        std::mt19937 rng(20261219u);
        for (std::size_t n : std::array<std::size_t, 9>{7, 8, 9, 127, 128, 129, 1000, 100000, 1000000}) {
            std::vector<int> input(n);
            for (int& x : input) x = static_cast<int>(rng() % 2000001u) - 1000000;
            check(input);
            std::iota(input.begin(), input.end(), 0); check(input);
            std::reverse(input.begin(), input.end()); check(input);
            std::fill(input.begin(), input.end(), 7); check(input);
            for (int& x : input) x = static_cast<int>(rng() % 5u) - 2;
            check(input);
        }
        std::cout << "PASS: " << cases << " historical reconstruction sorting cases against std::sort.\n"
                  << "PASS: boundary cases and exact historical auxiliary-memory/operation metrics.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
