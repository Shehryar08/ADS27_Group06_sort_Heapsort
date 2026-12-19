#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build results
CXX=${CXX:-g++}
flags=(-std=c++20 -O2 -Wall -Wextra -Werror -Iinclude)
sources=(src/SortBuffer.cpp src/HeapSort.cpp tests/test_heapsort.cpp)
"$CXX" "${flags[@]}" "${sources[@]}" -o build/test_heapsort
{
  echo "Compiler: $("$CXX" --version | head -n 1)"
  echo 'Flags: -std=c++20 -O2 -Wall -Wextra -Werror'
  ./build/test_heapsort
} 2>&1 | tee results/test_results.txt
"$CXX" "${flags[@]}" -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  "${sources[@]}" -o build/test_heapsort_asan
{
  echo 'AddressSanitizer + UndefinedBehaviorSanitizer; leak detection enabled'
  ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build/test_heapsort_asan
  echo 'PASS: sanitizer run exited successfully.'
} 2>&1 | tee results/memory_safety.txt
