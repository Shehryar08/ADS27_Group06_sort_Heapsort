#include "HeapSort.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using heritage::SortBuffer;
using heritage::SortMetrics;
std::size_t sorting_cases = 0;

void require(bool condition, const std::string& context) {
    if (!condition) throw std::runtime_error(context);
}

void check_sort(const std::vector<int>& input, const std::string& label) {
    SortBuffer buffer(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) buffer.begin()[i] = input[i];
    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    SortMetrics m;
    // Deliberately dirty every counter to test reset-on-sort behaviour.
    m.comparisons = m.element_swaps = m.buffer_moves = 999;
    m.alloc_count = m.peak_aux_bytes = 999;
    m.elapsed_us = -1.0;
    heritage::sort(buffer, m);

    require(buffer.size() == input.size(), label + ": size changed");
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (buffer.begin()[i] != expected[i]) {
            throw std::runtime_error(label + ": oracle mismatch at index " + std::to_string(i));
        }
    }
    require(m.alloc_count == 0 && m.peak_aux_bytes == 0 && m.buffer_moves == 0,
            label + ": unexpected scratchpad allocation or move");
    require(m.elapsed_us >= 0.0, label + ": timer not reset");
    if (input.size() < 2) {
        require(m.comparisons == 0 && m.element_swaps == 0, label + ": invalid trivial-case counters");
    } else if (input.size() == 2) {
        require(m.comparisons == 1, label + ": expected one key comparison");
        const std::uint64_t swaps = input[0] < input[1] ? 2 : 1;
        require(m.element_swaps == swaps, label + ": unexpected swap count");
    }
    if (input.size() >= 3 && std::all_of(input.begin(), input.end(),
                                        [&](int x) { return x == input.front(); })) {
        // Bottom-up heap build: n-1 comparisons. Extraction: 2(n-3)+1.
        require(m.comparisons == 3 * input.size() - 6, label + ": all-equal comparison count");
        require(m.element_swaps == input.size() - 1, label + ": all-equal swap count");
    }
    ++sorting_cases;
}

void test_edges() {
    check_sort({}, "empty");
    check_sort({42}, "single");
    check_sort({2, 1}, "two descending");
    check_sort({1, 2}, "two ascending");
    check_sort({7, 7}, "two equal");
    check_sort({5, -2, 5, 0, -2, 3}, "duplicates and negatives");
    check_sort({-8, -9, -1, -3}, "negative only");
    check_sort({std::numeric_limits<int>::max(), 0, std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max(), std::numeric_limits<int>::min()}, "integer limits");
    check_sort({1, 2, 3, 4, 5}, "ascending");
    check_sort({5, 4, 3, 2, 1}, "descending");
    check_sort(std::vector<int>(1000, -7), "all equal 1000");
}

void test_exhaustive() {
    // All arrays of lengths 0..9 over {-1, 0, 1}: 29,524 cases.
    std::size_t combinations = 1;
    for (std::size_t n = 0; n <= 9; ++n, combinations *= 3) {
        for (std::size_t code = 0; code < combinations; ++code) {
            std::vector<int> input(n);
            std::size_t value = code;
            for (int& x : input) { x = static_cast<int>(value % 3) - 1; value /= 3; }
            check_sort(input, "exhaustive n=" + std::to_string(n) + " case=" + std::to_string(code));
        }
    }
}

void test_distributions() {
    std::mt19937 rng(20261219u);
    // Include sizes either side of complete binary heap boundaries.
    for (std::size_t n : std::array<std::size_t, 16>{2, 3, 7, 8, 9, 15, 16, 17, 127, 128, 129,
                                                   1000, 10000, 65535, 100000, 1000000}) {
        std::vector<int> input(n);
        for (int& x : input) x = static_cast<int>(rng() % 2000001u) - 1000000;
        check_sort(input, "seeded random n=" + std::to_string(n));
        std::iota(input.begin(), input.end(), 0);
        check_sort(input, "sorted n=" + std::to_string(n));
        std::reverse(input.begin(), input.end());
        check_sort(input, "reverse n=" + std::to_string(n));
        for (int& x : input) x = static_cast<int>(rng() % 5u) - 2;
        check_sort(input, "few unique n=" + std::to_string(n));
        std::fill(input.begin(), input.end(), 7);
        check_sort(input, "all equal n=" + std::to_string(n));
    }
    for (int trial = 0; trial < 100; ++trial) {
        std::vector<int> input(rng() % 2049u);
        for (int& x : input) x = static_cast<int>(rng() % 2000001u) - 1000000;
        check_sort(input, "random length trial=" + std::to_string(trial));
    }
}

void test_ownership() {
    SortBuffer empty(0);
    require(empty.begin() == empty.end() && empty.size() == 0, "empty range");
    SortBuffer a(3);
    a.begin()[0] = 8; a.begin()[1] = -2; a.begin()[2] = 4;
    require(a.end() - a.begin() == 3, "contiguous range");
    const SortBuffer& const_a = a;
    require(const_a.end() - const_a.begin() == 3, "const range");
    SortBuffer b(a);
    b.begin()[0] = 99;
    require(a.begin()[0] == 8 && b.begin()[1] == -2, "copy constructor is not a deep copy");
    SortBuffer c(1);
    c = a;
    c.begin()[0] = 7;
    require(c.size() == 3 && a.begin()[0] == 8, "copy assignment is not a deep copy");
    SortBuffer d(std::move(c));
    require(d.size() == 3 && d.begin()[0] == 7 && c.size() == 0, "move constructor");
    SortBuffer e(10);
    e = std::move(d);
    require(e.size() == 3 && e.begin()[0] == 7 && d.size() == 0, "move assignment");
    const SortBuffer& same = e;
    e = same;
    require(e.size() == 3 && e.begin()[0] == 7, "self copy assignment");
    SortBuffer* self = &e;
    e = std::move(*self);
    require(e.size() == 3 && e.begin()[0] == 7, "self move assignment");
    b = empty;
    require(b.size() == 0 && b.begin() == b.end(), "assign empty buffer");
    b = a;
    require(b.size() == 3 && b.begin()[0] == 8, "assign into empty buffer");
    SortBuffer f(empty);
    require(f.size() == 0 && f.begin() == f.end(), "copy empty buffer");
    SortMetrics m;
    heritage::sort(c, m);
    require(m.comparisons == 0 && m.element_swaps == 0, "sort moved-from buffer");
}
} // namespace

int main() {
    try {
        test_edges();
        test_exhaustive();
        test_distributions();
        test_ownership();
        std::cout << "PASS: " << sorting_cases << " sorting cases against std::sort.\n"
                  << "PASS: boundary cases, metrics, and SortBuffer ownership checks.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
