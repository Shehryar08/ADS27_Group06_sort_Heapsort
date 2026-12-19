#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
mkdir -p build results
CXX=${CXX:-g++}
flags=(-std=c++20 -O2 -Wall -Wextra -Werror -Iinclude)
sources=(src/SortBuffer.cpp src/WilliamsHeapSort.cpp tests/test_williams.cpp)
"$CXX" "${flags[@]}" "${sources[@]}" -o build/test_williams
{
  echo "Compiler: $("$CXX" --version | head -n 1)"
  echo 'Flags: -std=c++20 -O2 -Wall -Wextra -Werror'
  ./build/test_williams
} 2>&1 | tee results/historical_test_results.txt
"$CXX" "${flags[@]}" -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  "${sources[@]}" -o build/test_williams_asan
{
  echo 'AddressSanitizer + UndefinedBehaviorSanitizer; leak detection enabled'
  ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build/test_williams_asan
  echo 'PASS: historical reconstruction sanitizer run exited successfully.'
} 2>&1 | tee results/historical_memory_safety.txt
"$CXX" "${flags[@]}" src/SortBuffer.cpp src/HeapSort.cpp src/WilliamsHeapSort.cpp \
  benchmarks/compare_variants.cpp -o build/compare_variants
./build/compare_variants > results/historical_comparison.csv.tmp
mv results/historical_comparison.csv.tmp results/historical_comparison.csv
echo 'PASS: nine deterministic variant comparisons generated in results/historical_comparison.csv.'
