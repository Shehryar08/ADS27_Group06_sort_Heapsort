#pragma once

#include "SortBuffer.hpp"
#include "metrics.hpp"

namespace heritage {

// Sorts buf in ascending order in place using a max heap.
// Metrics are reset at the start of each call.
void sort(SortBuffer& buf, SortMetrics& metrics);

} // namespace heritage
