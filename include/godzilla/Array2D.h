// SPDX-FileCopyrightText: 2023 David Andrs <andrsd@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include "godzilla/Types.h"
#include "godzilla/Assert.h"
#include "godzilla/Allocators.h"
#include <utility>

namespace godzilla {

template <typename T>
class Array2D {
public:
    /// Create empty array
    Array2D(Allocator<T> & allocator = Allocator<T>::default_allocator()) :
        allocator_(&allocator),
        n_rows_(-1),
        n_cols_(-1),
        data_(nullptr)
    {
    }

    /// Create an array with `rows` rows and `cols` columns
    ///
    /// @param rows Number of rows
    /// @param cols Number of columns
    Array2D(Int rows, Int cols, Allocator<T> & allocator = Allocator<T>::default_allocator()) :
        allocator_(&allocator),
        n_rows_(rows),
        n_cols_(cols),
        data_(nullptr)
    {
        if (rows > 0 && cols > 0)
            this->data_ = this->allocator_->allocate(rows * cols);
    }

    Array2D(const Array2D & other) :
        allocator_(other.allocator_),
        n_rows_(other.n_rows_),
        n_cols_(other.n_cols_),
        data_(nullptr)
    {
        if (this->n_rows_ > 0 && this->n_cols_ > 0 && other.data_ != nullptr) {
            this->data_ = this->allocator_->allocate(this->n_rows_ * this->n_cols_);
            for (Int i = 0; i < this->n_rows_ * this->n_cols_; ++i)
                this->data_[i] = other.data_[i];
        }
    }

    Array2D(const Array2D & other, Allocator<T> & allocator) :
        allocator_(&allocator),
        n_rows_(other.n_rows_),
        n_cols_(other.n_cols_),
        data_(nullptr)
    {
        if (this->n_rows_ > 0 && this->n_cols_ > 0 && other.data_ != nullptr) {
            this->data_ = this->allocator_->allocate(this->n_rows_ * this->n_cols_);
            for (Int i = 0; i < this->n_rows_ * this->n_cols_; ++i)
                this->data_[i] = other.data_[i];
        }
    }

    Array2D(Array2D && other) noexcept :
        allocator_(other.allocator_),
        n_rows_(std::exchange(other.n_rows_, -1)),
        n_cols_(std::exchange(other.n_cols_, -1)),
        data_(std::exchange(other.data_, nullptr))
    {
        other.allocator_ = &Allocator<T>::default_allocator();
    }

    ~Array2D() { destroy(); }

    Array2D &
    operator=(const Array2D & other)
    {
        if (this != &other) {
            destroy();
            this->allocator_ = other.allocator_;
            this->n_rows_ = other.n_rows_;
            this->n_cols_ = other.n_cols_;
            if (this->n_rows_ > 0 && this->n_cols_ > 0 && other.data_ != nullptr) {
                this->data_ = this->allocator_->allocate(this->n_rows_ * this->n_cols_);
                for (Int i = 0; i < this->n_rows_ * this->n_cols_; ++i)
                    this->data_[i] = other.data_[i];
            }
        }
        return *this;
    }

    Array2D &
    operator=(Array2D && other) noexcept
    {
        if (this != &other) {
            destroy();
            this->allocator_ = other.allocator_;
            this->n_rows_ = std::exchange(other.n_rows_, -1);
            this->n_cols_ = std::exchange(other.n_cols_, -1);
            this->data_ = std::exchange(other.data_, nullptr);
            other.allocator_ = &Allocator<T>::default_allocator();
        }
        return *this;
    }

    explicit
    operator bool() const
    {
        return this->data_ != nullptr;
    }

    /// Get number of rows
    ///
    /// @return Number of rows
    Int
    get_num_rows() const
    {
        return this->n_rows_;
    }

    /// Get number of columns
    ///
    /// @return Number of columns
    Int
    get_num_cols() const
    {
        return this->n_cols_;
    }

    /// Allocate memory for the array
    ///
    /// @param rows Number of rows
    /// @param cols Number of columns
    void
    create(Int rows, Int cols)
    {
        destroy();
        this->n_rows_ = rows;
        this->n_cols_ = cols;
        if (rows > 0 && cols > 0)
            this->data_ = this->allocator_->allocate(rows * cols);
    }

    /// Set all entiries to zero
    void
    zero()
    {
        GODZILLA_ASSERT_TRUE(this->data_ != nullptr, "Internal data storage is not allocated");
        for (Int i = 0; i < this->n_rows_ * this->n_cols_; ++i)
            this->data_[i] = 0;
    }

    /// Free memory allocated by the array
    void
    destroy()
    {
        if (this->data_ != nullptr) {
            this->allocator_->deallocate(this->data_, this->n_rows_ * this->n_cols_);
            this->data_ = nullptr;
        }
        this->n_rows_ = -1;
        this->n_cols_ = -1;
    }

    /// Get the allocator
    ///
    /// @return The allocator
    Allocator<T> *
    get_allocator() const
    {
        return this->allocator_;
    }

    /// Get entry at specified location for reading
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the specified location
    const T &
    get(Int row, Int col) const
    {
        GODZILLA_ASSERT_TRUE(this->data_ != nullptr, "Internal data storage is not allocated");
        GODZILLA_ASSERT_TRUE((row >= 0) && (row < this->n_rows_), "Row index out of bounds");
        GODZILLA_ASSERT_TRUE((col >= 0) && (col < this->n_cols_), "Column index out of bounds");
        return this->data_[idx(row, col)];
    }

    /// Assign a value into all entries
    ///
    /// @param val Value to assign
    void
    set(const T & val)
    {
        GODZILLA_ASSERT_TRUE(this->data_ != nullptr, "Internal data storage is not allocated");
        for (Int i = 0; i < this->n_rows_ * this->n_cols_; ++i)
            this->data_[i] = val;
    }

    /// Get entry at specified location for writing
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the specified location
    T &
    set(Int row, Int col)
    {
        GODZILLA_ASSERT_TRUE(this->data_ != nullptr, "Internal data storage is not allocated");
        GODZILLA_ASSERT_TRUE((row >= 0) && (row < this->n_rows_), "Row index out of bounds");
        GODZILLA_ASSERT_TRUE((col >= 0) && (col < this->n_cols_), "Column index out of bounds");
        return this->data_[idx(row, col)];
    }

    /// Get an entry from a location for reading
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the (row, col) location
    const T &
    operator()(Int row, Int col) const
    {
        return get(row, col);
    }

    /// Get an entry from a location for writing
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the (row, col) location
    T &
    operator()(Int row, Int col)
    {
        return set(row, col);
    }

private:
    /// Mapping function from (row, col) to the offset into the internal array that stores the
    /// matrix entries
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Offset into the `values` array that contains the entry at position (row, col)
    Int
    idx(Int row, Int col) const
    {
        return row * this->n_cols_ + col;
    }

    /// Allocator
    Allocator<T> * allocator_;
    /// Number of rows
    Int n_rows_;
    /// Number of columns
    Int n_cols_;
    /// Array elements
    T * data_;
};

} // namespace godzilla
