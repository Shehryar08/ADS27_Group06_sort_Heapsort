#include "HeapSort.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>

void test_case(std::size_t n, int mode) {
    heritage::SortBuffer values(n);
    int* expected = new int[n];

    std::uint32_t state = 123456789u;

    for (std::size_t i = 0; i < n; ++i) {
        if (mode == 0) {
            state = state * 1664525u + 1013904223u;
            values.begin()[i] = static_cast<int>(state % 2001u) - 1000;
        } else if (mode == 1) {
            values.begin()[i] = static_cast<int>(i);
        } else if (mode == 2) {
            values.begin()[i] = static_cast<int>(n - i);
        } else {
            values.begin()[i] = 7;
        }

        expected[i] = values.begin()[i];
    }

    std::sort(expected, expected + n);

    heritage::SortMetrics metrics;
    heritage::sort(values, metrics);

    for (std::size_t i = 0; i < n; ++i) {
        assert(values.begin()[i] == expected[i]);
    }

    delete[] expected;
}

int main() {
    for (std::size_t n = 0; n <= 512; ++n) {
        for (int mode = 0; mode < 4; ++mode) {
            test_case(n, mode);
        }
    }

    return 0;
}
