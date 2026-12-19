#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
mkdir -p build results/graphs
CXX=${CXX:-g++}
"$CXX" -std=c++20 -O2 -Wall -Wextra -Werror -Iinclude \
  src/SortBuffer.cpp src/HeapSort.cpp benchmarks/benchmark.cpp -o build/benchmark
{
  echo "Date: $(date -Iseconds)"
  if [[ -r /etc/os-release ]]; then grep '^PRETTY_NAME=' /etc/os-release; fi
  echo "Kernel: $(uname -srmo)"
  echo "Compiler: $("$CXX" --version | head -n 1)"
  echo 'Flags: -std=c++20 -O2 -Wall -Wextra -Werror'
  if command -v lscpu >/dev/null; then
    lscpu | grep -E '^(Architecture:|Model name:|CPU\(s\):|Thread\(s\) per core:|Core\(s\) per socket:|L1d cache:|L2 cache:|L3 cache:)' || true
  fi
  if [[ -r /proc/meminfo ]]; then grep '^MemTotal:' /proc/meminfo; fi
  echo 'Measurement: instrumented sort, one warm-up and seven measured trials per (size, distribution).'
  echo 'Seed: 20261219 + 10000*size_index + 100*distribution_index + trial (trial=1..7).'
  echo 'Oracle, input creation, input copy, and CSV writes are outside internal sort timer.'
} > results/environment.txt
./build/benchmark > results/results.csv.tmp
mv results/results.csv.tmp results/results.csv
python3 scripts/plot_results.py
printf '\nGenerated %s measured trials.\n' "$(($(wc -l < results/results.csv) - 1))"
