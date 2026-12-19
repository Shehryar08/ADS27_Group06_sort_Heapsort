#pragma once

#include "SortBuffer.hpp"
#include "metrics.hpp"

namespace heritage::williams {
// Historical reconstruction of Williams (1964), Algorithm 232.
// Sorts ascending via a min heap, repeated insertion, and minimum extraction.
// An owned temporary output buffer is a documented modern sorting driver;
// metrics use the professor's definitions and reset on every call.
void sort(SortBuffer& buf, SortMetrics& m);
} // namespace heritage::williams
