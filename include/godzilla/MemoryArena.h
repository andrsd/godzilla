// SPDX-FileCopyrightText: 2025 David Andrs <andrsd@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include "godzilla/Assert.h"
#include <cstddef>
#include <cstdint>
#include <limits>

namespace godzilla {

/// Memory arena stores contiguous memory
class MemoryArena {
public:
    using Marker = std::size_t;

    /// Create an arena with `capacity` bytes
    explicit MemoryArena(std::size_t capacity) :
        capacity_(capacity),
        buffer_(new char[capacity]),
        offset_(0)
    {
    }

    ~MemoryArena() { delete[] this->buffer_; }

    MemoryArena(const MemoryArena &) = delete;
    MemoryArena & operator=(const MemoryArena &) = delete;

    MemoryArena(MemoryArena && other) noexcept :
        capacity_(other.capacity_),
        buffer_(other.buffer_),
        offset_(other.offset_)
    {
        other.capacity_ = 0;
        other.buffer_ = nullptr;
        other.offset_ = 0;
    }

    MemoryArena &
    operator=(MemoryArena && other) noexcept
    {
        if (this != &other) {
            delete[] this->buffer_;
            this->capacity_ = other.capacity_;
            this->buffer_ = other.buffer_;
            this->offset_ = other.offset_;
            other.capacity_ = 0;
            other.buffer_ = nullptr;
            other.offset_ = 0;
        }
        return *this;
    }

    /// Allocate `n_bytes` from arena with given `alignment`
    ///
    /// @param n_bytes Number of bytes to allocate
    /// @param alignment Required alignment in bytes (must be a power of two)
    /// @return Pointer to the allocated memory
    void *
    allocate(std::size_t n_bytes, std::size_t alignment = alignof(std::max_align_t))
    {
        expect_true(alignment > 0 && (alignment & (alignment - 1)) == 0,
                    "Alignment must be a power of two");
        uintptr_t cur_addr = reinterpret_cast<uintptr_t>(this->buffer_ + this->offset_);
        uintptr_t aligned_addr = (cur_addr + (alignment - 1)) & ~(alignment - 1);
        std::size_t aligned_offset = aligned_addr - reinterpret_cast<uintptr_t>(this->buffer_);
        expect_true(aligned_offset <= this->capacity_ &&
                        n_bytes <= this->capacity_ - aligned_offset,
                    "Arena out of memory");
        this->offset_ = aligned_offset + n_bytes;
        return this->buffer_ + aligned_offset;
    }

    /// Allocate `n` entries of type `T` from arena
    ///
    /// @tparam T Type of elements to allocate
    /// @param n Number of elements to allocate
    /// @return Pointer to the allocated memory
    template <typename T>
    T *
    allocate(std::size_t n)
    {
        expect_true(n == 0 || n <= std::numeric_limits<std::size_t>::max() / sizeof(T),
                    "Allocation size overflow");
        return static_cast<T *>(allocate(n * sizeof(T), alignof(T)));
    }

    /// Reset the arena to start allocating from the beginning
    void
    reset()
    {
        this->offset_ = 0;
    }

    /// Get marker pointing at the beginning of free space in arena
    Marker
    mark() const
    {
        return this->offset_;
    }

    /// Set internal allocation point to marker
    void
    rewind(Marker m)
    {
        this->offset_ = m;
    }

    /// Get capacity of the arena in bytes
    std::size_t
    capacity() const
    {
        return this->capacity_;
    }

private:
    std::size_t capacity_;
    char * buffer_;
    std::size_t offset_;
};

} // namespace godzilla
