#pragma once

#include <cstddef>

namespace heritage {

class SortBuffer {
public:
    explicit SortBuffer(std::size_t size);
    ~SortBuffer() noexcept;

    SortBuffer(const SortBuffer& other);
    SortBuffer& operator=(const SortBuffer& other);

    SortBuffer(SortBuffer&& other) noexcept;
    SortBuffer& operator=(SortBuffer&& other) noexcept;

    int* begin() noexcept;
    const int* begin() const noexcept;

    int* end() noexcept;
    const int* end() const noexcept;

    std::size_t size() const noexcept;

private:
    int* data_;
    std::size_t size_;
};

} // namespace heritage
