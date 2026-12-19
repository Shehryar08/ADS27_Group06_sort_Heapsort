#include "SortBuffer.hpp"

#include <algorithm>
#include <utility>

namespace heritage {

SortBuffer::SortBuffer(const std::size_t size)
    : data_(size == 0 ? nullptr : new int[size]{}),
      size_(size) {}

SortBuffer::~SortBuffer() noexcept {
    delete[] data_;
}

SortBuffer::SortBuffer(const SortBuffer& other)
    : data_(other.size_ == 0 ? nullptr : new int[other.size_]),
      size_(other.size_) {
    if (size_ > 0) {
        std::copy(other.data_, other.data_ + size_, data_);
    }
}

SortBuffer& SortBuffer::operator=(const SortBuffer& other) {
    if (this != &other) {
        int* new_data = other.size_ == 0 ? nullptr : new int[other.size_];
        if (other.size_ > 0) {
            std::copy(other.data_, other.data_ + other.size_, new_data);
        }

        delete[] data_;
        data_ = new_data;
        size_ = other.size_;
    }
    return *this;
}

SortBuffer::SortBuffer(SortBuffer&& other) noexcept
    : data_(other.data_),
      size_(other.size_) {
    other.data_ = nullptr;
    other.size_ = 0;
}

SortBuffer& SortBuffer::operator=(SortBuffer&& other) noexcept {
    if (this != &other) {
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;

        other.data_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

int* SortBuffer::begin() noexcept {
    return data_;
}

const int* SortBuffer::begin() const noexcept {
    return data_;
}

int* SortBuffer::end() noexcept {
    return data_ == nullptr ? nullptr : data_ + size_;
}

const int* SortBuffer::end() const noexcept {
    return data_ == nullptr ? nullptr : data_ + size_;
}

std::size_t SortBuffer::size() const noexcept {
    return size_;
}

} // namespace heritage
