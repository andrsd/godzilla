// SPDX-FileCopyrightText: 2023 David Andrs <andrsd@gmail.com>
// SPDX-License-Identifier: MIT

#pragma once

#include "godzilla/Error.h"
#include "godzilla/Exception.h"
#include "godzilla/Types.h"
#include "godzilla/Assert.h"
#include "godzilla/Allocators.h"
#include <cstring>
#include <initializer_list>
#include <vector>

namespace godzilla {

template <typename T, Int N>
class DenseVector;

template <typename T>
using DynDenseVector = DenseVector<T, -1>;

template <typename T, Int N>
class DenseMatrixSymm;

/// Dense matrix with `ROWS` rows and `COLS` columns
///
/// Entries are stored in row-major format
/// @tparam T Data type of matrix entries
/// @tparam ROWS Number of rows
/// @tparam COLS Number of columns
template <typename T, Int ROWS, Int COLS = ROWS>
class DenseMatrix {
public:
    using value_type = T;

    DenseMatrix() = default;

    DenseMatrix(const DenseMatrixSymm<T, ROWS> & m)
    {
        static_assert(COLS == ROWS,
                      "Unable to construct rectangular matrix from a symmetric matrix");
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) = m(i, j);
    }

    /// Get the number of rows
    ///
    /// @return The number of rows
    int
    get_num_rows() const
    {
        return ROWS;
    }

    /// Get the number of columns
    ///
    /// @return The number of columns
    int
    get_num_cols() const
    {
        return COLS;
    }

    /// Get entry at specified location for reading
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the specified location
    const T &
    get(Int row, Int col) const
    {
        GODZILLA_ASSERT_TRUE((row >= 0) && (row < ROWS), "Row index out of bounds");
        GODZILLA_ASSERT_TRUE((col >= 0) && (col < COLS), "Column index out of bounds");
        return this->values_[idx(row, col)];
    }

    /// Obtain a column from the matrix
    ///
    /// @param idx Index of the column
    /// @return Column as a DenseVector
    DenseMatrix<T, ROWS, 1>
    column(Int idx) const
    {
        DenseMatrix<T, ROWS, 1> col;
        for (Int row = 0; row < ROWS; ++row)
            col(row, 0) = get(row, idx);
        return col;
    }

    /// Obtain a column from the matrix
    ///
    /// @param idx Index of the column
    /// @return Column as a DenseVector
    DenseMatrix<T, 1, COLS>
    row(Int idx) const
    {
        DenseMatrix<T, 1, COLS> row;
        for (Int col = 0; col < COLS; ++col)
            row(0, col) = get(idx, col);
        return row;
    }

    /// Get entry at specified location for writing
    ///
    /// @param row Row number
    /// @param col Column number
    /// @return Entry at the specified location
    T &
    set(Int row, Int col)
    {
        GODZILLA_ASSERT_TRUE((row >= 0) && (row < ROWS), "Row index out of bounds");
        GODZILLA_ASSERT_TRUE((col >= 0) && (col < COLS), "Column index out of bounds");
        return this->values_[idx(row, col)];
    }

    /// Set value at a specified location
    ///
    /// @param row Row number
    /// @param col Column number
    /// @param val Value to set at position (row, col)
    void
    set(Int row, Int col, const T & val)
    {
        GODZILLA_ASSERT_TRUE((row >= 0) && (row < ROWS), "Row index out of bounds");
        GODZILLA_ASSERT_TRUE((col >= 0) && (col < COLS), "Column index out of bounds");
        this->values_[idx(row, col)] = val;
    }

    /// Set a matrix row at once
    ///
    /// This is a convenience method
    /// @param row Row number
    /// @param vals Values of the row. `vals` must have `COLS` values.
    void
    set_row(Int row, const std::vector<T> & vals)
    {
        GODZILLA_ASSERT_TRUE(vals.size() == COLS,
                             "Number of values to assigned does not match the number of columns");
        for (Int i = 0; i < COLS; ++i)
            set(row, i) = vals[i];
    }

    void
    set_row(Int row, std::initializer_list<T> vals)
    {
        GODZILLA_ASSERT_TRUE(static_cast<Int>(vals.size()) == COLS,
                             "Number of values to assigned does not match the number of columns");
        Int i = 0;
        for (const T & val : vals)
            set(row, i++) = val;
    }

    /// Set a matrix row at once
    ///
    /// This is a convenience method
    /// @param row Row number
    /// @param vals Values of the row
    void
    set_row(Int row, const DenseVector<T, COLS> & vals)
    {
        for (Int i = 0; i < COLS; ++i)
            set(row, i) = vals(i);
    }

    void
    set_row(Int row, const DenseMatrix<T, 1, COLS> & vals)
    {
        for (Int i = 0; i < COLS; ++i)
            set(row, i) = vals(0, i);
    }

    void
    set_col(Int col, std::initializer_list<T> vals)
    {
        GODZILLA_ASSERT_TRUE(vals.size() == ROWS,
                             "Number of values to assigned does not match the number of rows");
        Int i = 0;
        for (const T & val : vals)
            set(i++, col) = val;
    }

    void
    set_col(Int col, const std::vector<T> & vals)
    {
        GODZILLA_ASSERT_TRUE(vals.size() == ROWS,
                             "Number of values to assigned does not match the number of rows");
        for (Int i = 0; i < ROWS; ++i)
            set(i, col) = vals[i];
    }

    /// Set a matrix column at once
    ///
    /// This is a convenience method
    /// @param col Column number
    /// @param vals Values of the column
    void
    set_col(Int col, const DenseVector<T, ROWS> & vals)
    {
        for (Int i = 0; i < ROWS; ++i)
            set(i, col) = vals(i);
    }

    /// Set all matrix entries to zero, i.e. mat[i,j] = 0.
    void
    zero()
    {
        zero_impl(std::is_fundamental<T>());
    }

    /// Set `alpha` into all matrix entries, i.e. mat[i, j] = alpha
    ///
    /// @param alpha Value to set into matrix entries
    void
    set_values(const T & alpha)
    {
        for (Int i = 0; i < ROWS * COLS; ++i)
            this->values_[i] = alpha;
    }

    /// Multiply all entries by a scalar value
    ///
    /// @param alpha Value to multiple the matrix entries with
    void
    scale(Real alpha)
    {
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) *= alpha;
    }

    /// Add matrix `x` to this matrix
    ///
    /// @param x Matrix to add
    void
    add(const DenseMatrix<T, ROWS, COLS> & x)
    {
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) += x.get(i, j);
    }

    /// Add matrix `x` to this matrix
    ///
    /// @param x Matrix to add
    void
    add(const DenseMatrixSymm<T, ROWS> & x)
    {
        static_assert(ROWS == COLS, "Unable to add symmetric matrix to a rectangular matrix");
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) += x.get(i, j);
    }

    /// Subtract matrix `x` from this matrix
    ///
    /// @param x Matrix to subtract
    void
    subtract(const DenseMatrix<T, ROWS, COLS> & x)
    {
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) -= x.get(i, j);
    }

    /// Subtract matrix `x` from this matrix
    ///
    /// @param x Matrix to subtract
    void
    subtract(const DenseMatrixSymm<T, ROWS> & x)
    {
        static_assert(ROWS == COLS, "Unable to subtract symmetric matrix to a rectangular matrix");
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) -= x.get(i, j);
    }

    /// Multiply the matrix by a vector
    ///
    /// Vector size must be equal to the number of columns
    /// @param x Vector to multiply by
    /// @return Resulting vector
    DenseVector<T, ROWS>
    mult(const DenseVector<T, COLS> & x) const
    {
        DenseVector<T, ROWS> res;
        for (Int i = 0; i < ROWS; ++i) {
            T prod = 0.;
            for (Int j = 0; j < COLS; ++j)
                prod += get(i, j) * x(j);
            res(i) = prod;
        }
        return res;
    }

    template <Int ROWS2>
    DenseMatrix<T, ROWS, ROWS2>
    mult(const DenseMatrix<T, COLS, ROWS2> & x) const
    {
        DenseMatrix<T, ROWS, ROWS2> res;
        for (Int i = 0; i < ROWS; ++i) {
            for (Int j = 0; j < ROWS2; ++j) {
                T prod = 0.;
                for (Int k = 0; k < COLS; ++k)
                    prod += get(i, k) * x(k, j);
                res(i, j) = prod;
            }
        }
        return res;
    }

    DenseMatrix<T, ROWS, COLS>
    mult(const DenseMatrixSymm<T, COLS> & x) const
    {
        DenseMatrix<T, ROWS, COLS> res;
        for (Int i = 0; i < ROWS; ++i) {
            for (Int j = 0; j < COLS; ++j) {
                T prod = 0.;
                for (Int k = 0; k < COLS; ++k)
                    prod += get(i, k) * x(k, j);
                res(i, j) = prod;
            }
        }
        return res;
    }

    /// Compute transpose
    ///
    /// @return Transposed matrix
    DenseMatrix<T, COLS, ROWS>
    transpose() const
    {
        DenseMatrix<T, COLS, ROWS> tr;
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                tr(j, i) = get(i, j);
        return tr;
    }

    /// Get diagonal of the matrix as a DenseVector
    ///
    /// @return Matrix diagonal as a vector
    DenseVector<T, COLS>
    diagonal() const
    {
        static_assert(ROWS == COLS, "Unable to get diagonal of a rectangular matrix");
        DenseVector<T, COLS> diag;
        for (Int i = 0; i < COLS; ++i)
            diag(i) = get(i, i);
        return diag;
    }

    // operators

    /// Get a value at position (row, col) for reading
    ///
    /// @param row Row number
    /// @param col Col number
    /// @return Value at the position (row, col)
    const T &
    operator()(Int row, Int col) const
    {
        return get(row, col);
    }

    /// Get a value at position (row, col) for writing
    ///
    /// @param row Row number
    /// @param col Col number
    /// @return Value at position (row, col)
    T &
    operator()(Int row, Int col)
    {
        return set(row, col);
    }

    DenseMatrix<T, ROWS, COLS>
    operator-() const
    {
        DenseMatrix<T, ROWS, COLS> res;
        for (Int i = 0; i < ROWS * COLS; ++i)
            res.values_[i] = -this->values_[i];
        return res;
    }

    /// Add matrix `a` to this matrix and return the result
    ///
    /// @param a Matrix to add
    /// @return Resulting matrix
    DenseMatrix<T, ROWS, COLS>
    operator+(const DenseMatrix<T, ROWS, COLS> & a) const
    {
        DenseMatrix<T, ROWS, COLS> res;
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                res(i, j) = this->get(i, j) + a.get(i, j);
        return res;
    }

    /// Add matrix `a` to this matrix and return the result
    ///
    /// This matrix must be a square matrix
    /// @param a Matrix to add
    /// @return Resulting matrix
    DenseMatrix<T, ROWS>
    operator+(const DenseMatrixSymm<T, ROWS> & a) const
    {
        static_assert(ROWS == COLS, "Unable to add symmetric matrix to a rectangular matrix");
        DenseMatrix<T, ROWS> res;
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                res(i, j) = this->get(i, j) + a.get(i, j);
        return res;
    }

    /// Add matrix to this matrix
    ///
    /// @param a Matrix to add
    /// @return Resulting matrix, i.e. `this + a`
    DenseMatrix<T, ROWS, COLS> &
    operator+=(const DenseMatrix<T, ROWS, COLS> & a)
    {
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) += a.get(i, j);
        return *this;
    }

    /// Subtract matrix `a` from this matrix and return the result
    ///
    /// @param a Matrix to subtract
    /// @return Resulting matrix
    DenseMatrix<T, ROWS, COLS>
    operator-(const DenseMatrix<T, ROWS, COLS> & a) const
    {
        DenseMatrix<T, ROWS, COLS> res;
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                res(i, j) = this->get(i, j) - a.get(i, j);
        return res;
    }

    /// Subtract matrix `a` from this matrix and return the result
    ///
    /// This matrix must be a square matrix
    /// @param a Matrix to subtract
    /// @return Resulting matrix
    DenseMatrix<T, ROWS>
    operator-(const DenseMatrixSymm<T, ROWS> & a) const
    {
        static_assert(ROWS == COLS, "Unable to subtract symmetric matrix to a rectangular matrix");
        DenseMatrix<T, ROWS> res;
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                res(i, j) = this->get(i, j) - a.get(i, j);
        return res;
    }

    /// Multiply this matrix with a scalar value
    ///
    /// @param alpha Value to multiply with
    /// @return Resulting matrix
    DenseMatrix<T, ROWS, COLS>
    operator*(Real alpha) const
    {
        DenseMatrix<T, ROWS, COLS> m(*this);
        m.scale(alpha);
        return m;
    }

    /// Multiply this matrix with a vector
    ///
    /// @param rhs Vector to multiply with
    /// @return Resulting vector
    DenseVector<T, ROWS>
    operator*(const DenseVector<T, COLS> & rhs) const
    {
        return mult(rhs);
    }

    template <Int ROWS2>
    DenseMatrix<T, ROWS, ROWS2>
    operator*(const DenseMatrix<T, COLS, ROWS2> & x) const
    {
        return mult(x);
    }

    DenseMatrix<T, ROWS, COLS>
    operator*(const DenseMatrixSymm<T, COLS> & x) const
    {
        return mult(x);
    }

    DenseMatrix<T, ROWS> &
    operator=(const DenseMatrixSymm<T, ROWS> & m)
    {
        static_assert(ROWS == COLS, "Unable to assign symmetric matrix to a rectangular matrix");
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < COLS; ++j)
                set(i, j) = m(i, j);
        return *this;
    }

    /// Get access to the underlying data
    ///
    /// WARNING: Avoid using this API as much as you can
    /// @return Pointer to the underlying matrix entries
    T *
    data()
    {
        return &this->values_[0];
    }

    /// Get access to the underlying data
    ///
    /// WARNING: Avoid using this API as much as you can
    /// @return Pointer to the underlying matrix entries
    const T *
    data() const
    {
        return &this->values_[0];
    }

    static DenseMatrix<T, ROWS, ROWS>
    create_symm(const std::vector<T> & vals)
    {
        GODZILLA_ASSERT_TRUE(vals.size() == (ROWS * (ROWS + 1) / 2),
                             "Incorrect number of values to assign into a symmetric matrix");
        DenseMatrix<T, ROWS, ROWS> res;
        // store upper triangular
        for (Int i = 0, k = 0; i < ROWS; ++i)
            for (Int j = i; j < ROWS; ++j, ++k)
                res(i, j) = vals[k];
        // create lower triangular
        for (Int i = 0; i < ROWS; ++i)
            for (Int j = 0; j < i; ++j)
                res(i, j) = res(j, i);
        return res;
    }

    static DenseMatrix<T, ROWS, ROWS>
    create_diagonal(const DenseVector<T, ROWS> & vals)
    {
        DenseMatrix<T, ROWS, ROWS> res;
        res.zero();
        for (Int i = 0; i < ROWS; ++i)
            res(i, i) = vals(i);
        return res;
    }

protected:
    void
    zero_impl(std::true_type)
    {
        set_values(0);
    }

    void
    zero_impl(std::false_type)
    {
        for (Int i = 0; i < ROWS * COLS; ++i)
            this->values_[i].zero();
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
        return row * COLS + col;
    }

    /// Array that stores the matrix entries
    T values_[ROWS * COLS];

public:
    static DenseVector<T, ROWS>
    solve_lower(const DenseMatrix<T, ROWS> & L, const DenseVector<T, ROWS> & b)
    {
        DenseVector<T, ROWS> x;
        for (Int i = 0; i < ROWS; ++i) {
            x(i) = b(i);
            for (Int j = 0; j < i; ++j)
                x(i) -= L(i, j) * x(j);
            x(i) /= L(i, i);
        }
        return x;
    }

    static DenseVector<T, ROWS>
    solve_upper(const DenseMatrix<T, ROWS> & U, const DenseVector<T, ROWS> & b)
    {
        DenseVector<T, ROWS> x;
        for (Int i = ROWS - 1; i >= 0; --i) {
            x(i) = b(i);
            for (Int j = i + 1; j < ROWS; ++j)
                x(i) -= U(i, j) * x(j);
            x(i) /= U(i, i);
        }
        return x;
    }

    static std::tuple<DenseMatrix<T, ROWS, ROWS>, DenseMatrix<T, ROWS, ROWS>>
    lu_decomposition(const DenseMatrix<T, ROWS, ROWS> & A)
    {
        DenseMatrix<T, ROWS, ROWS> L, U;
        for (Int i = 0; i < ROWS; ++i) {
            for (Int j = 0; j < ROWS; ++j) {
                if (i <= j) {
                    U(i, j) = A(i, j);
                    for (Int k = 0; k < i; ++k)
                        U(i, j) -= L(i, k) * U(k, j);

                    if (i == j)
                        L(i, j) = 1;
                    else
                        L(i, j) = 0;
                }
                else {
                    L(i, j) = A(i, j);
                    for (Int k = 0; k < j; ++k)
                        L(i, j) -= L(i, k) * U(k, j);

                    L(i, j) /= U(j, j);
                    U(i, j) = 0;
                }
            }
        }
        return { L, U };
    }

    static DenseMatrix<T, ROWS>
    inverse(const DenseMatrix<T, ROWS> & mat)
    {
        DenseMatrix<T, ROWS> inv;
        auto [L, U] = lu_decomposition(mat);
        DenseVector<T, ROWS> e;
        for (int i = 0; i < ROWS; ++i) {
            e.zero();
            e(i) = 1.;
            auto y = solve_lower(L, e);
            auto x = solve_upper(U, y);
            inv.set_col(i, x);
        }
        return inv;
    }
};

// ---

template <typename T, Int N>
inline T
determinant(const DenseMatrix<T, N, N> & /* mat */)
{
    throw NotImplementedException(
        fmt::format("Determinant is not implemented for {}x{} matrices, yet", N, N));
}

template <typename T>
inline T
determinant(const DenseMatrix<T, 1, 1> & mat)
{
    return mat.data()[0];
}

template <typename T>
inline T
determinant(const DenseMatrix<T, 2, 2> & mat)
{
    const T * values = mat.data();
    return values[0] * values[3] - values[2] * values[1];
}

template <typename T>
inline T
determinant(const DenseMatrix<T, 3, 3> & mat)
{
    const T * values = mat.data();
    return values[0] * values[4] * values[8] + values[3] * values[7] * values[2] +
           values[1] * values[5] * values[6] -
           (values[6] * values[4] * values[2] + values[1] * values[3] * values[8] +
            values[5] * values[7] * values[0]);
}

/// Transpose DenseMatrix<T, M, N>
///
/// @tparam T Data type
/// @tparam N Number of rows in the input "matrix", but number of columns in the resulting matrix
/// @tparam M Number of columns in the input "matrix", but number of rows in the resulting matrix
/// @param a Input "matrix"
/// @return Transposed version of DenseMatrix<T> with values from `a`
template <typename T, Int N, Int M>
inline DenseMatrix<T, N, M>
transpose(const DenseMatrix<T, M, N> & a)
{
    DenseMatrix<T, N, M> res;
    for (Int i = 0; i < N; ++i)
        for (Int j = 0; j < M; ++j)
            res(i, j) = a(j, i);
    return res;
}

//

template <typename T, Int M, Int N = M>
inline DenseMatrix<T, M, N>
operator*(Real alpha, const DenseMatrix<T, M, N> & a)
{
    DenseMatrix<T, M, N> res;
    for (Int i = 0; i < M; ++i)
        for (Int j = 0; j < N; ++j)
            res(i, j) = alpha * a(i, j);
    return res;
}

// Output

template <typename T, Int M, Int N>
std::ostream &
operator<<(std::ostream & os, const DenseMatrix<T, M, N> & obj)
{
    for (Int i = 0; i < M; ++i) {
        os << "(";
        for (Int j = 0; j < N; ++j) {
            os << obj(i, j);
            if (j < N - 1)
                os << ", ";
        }
        os << ")" << std::endl;
    }
    return os;
}

// Dynamic dense maatrix

template <typename T>
using DynDenseMatrix = DenseMatrix<T, -1, -1>;

/// Dense matrix with `ROWS` rows and `COLS` columns
///
/// Entries are stored in row-major format
/// @tparam T Data type of matrix entries
/// @tparam ROWS Number of rows
/// @tparam COLS Number of columns
template <typename T>
class DenseMatrix<T, -1, -1> {
public:
    using value_type = T;

    DenseMatrix(Allocator<T> & allocator = Allocator<T>::default_allocator()) :
        allocator_(&allocator),
        rows_(0),
        cols_(0),
        values_(nullptr)
    {
    }

    DenseMatrix(Int rows, Int cols, Allocator<T> & allocator = Allocator<T>::default_allocator()) :
        allocator_(&allocator),
        rows_(rows),
        cols_(cols),
        values_(nullptr)
    {
        if (rows * cols > 0)
            this->values_ = this->allocator_->allocate(rows * cols);
    }

    DenseMatrix(Int rows,
                Int cols,
                const T & val,
                Allocator<T> & allocator = Allocator<T>::default_allocator()) :
        allocator_(&allocator),
        rows_(rows),
        cols_(cols),
        values_(nullptr)
    {
        if (rows * cols > 0) {
            this->values_ = this->allocator_->allocate(rows * cols);
            set_values(val);
        }
    }

    DenseMatrix(const DenseMatrix & other) :
        allocator_(other.allocator_),
        rows_(other.rows_),
        cols_(other.cols_),
        values_(nullptr)
    {
        if (this->rows_ * this->cols_ > 0) {
            this->values_ = this->allocator_->allocate(this->rows_ * this->cols_);
            for (Int i = 0; i < this->rows_ * this->cols_; ++i)
                this->values_[i] = other.values_[i];
        }
    }

    DenseMatrix(const DenseMatrix & other, Allocator<T> & allocator) :
        allocator_(&allocator),
        rows_(other.rows_),
        cols_(other.cols_),
        values_(nullptr)
    {
        if (this->rows_ * this->cols_ > 0) {
            this->values_ = this->allocator_->allocate(this->rows_ * this->cols_);
            for (Int i = 0; i < this->rows_ * this->cols_; ++i)
                this->values_[i] = other.values_[i];
        }
    }

    DenseMatrix(DenseMatrix && other) noexcept :
        allocator_(other.allocator_),
        rows_(other.rows_),
        cols_(other.cols_),
        values_(other.values_)
    {
        other.values_ = nullptr;
        other.rows_ = 0;
        other.cols_ = 0;
        other.allocator_ = &Allocator<T>::default_allocator();
    }

    ~DenseMatrix() { release(); }

    DenseMatrix<T, -1, -1> &
    operator=(const DenseMatrix<T, -1, -1> & other)
    {
        if (this != &other) {
            release();
            this->allocator_ = other.allocator_;
            this->rows_ = other.rows_;
            this->cols_ = other.cols_;
            if (this->rows_ * this->cols_ > 0) {
                this->values_ = this->allocator_->allocate(this->rows_ * this->cols_);
                std::memcpy(this->values_, other.values_, this->rows_ * this->cols_ * sizeof(T));
            }
        }
        return *this;
    }

    DenseMatrix<T, -1, -1> &
    operator=(DenseMatrix<T, -1, -1> && other) noexcept
    {
        if (this != &other) {
            release();
            this->allocator_ = other.allocator_;
            this->rows_ = other.rows_;
            this->cols_ = other.cols_;
            this->values_ = other.values_;
            other.values_ = nullptr;
            other.rows_ = 0;
            other.cols_ = 0;
            other.allocator_ = &Allocator<T>::default_allocator();
        }
        return *this;
    }

    /// Get the number of rows
    ///
    /// @return The number of rows
    Int
    get_num_rows() const
    {
        return this->rows_;
    }

    /// Get the number of columns
    ///
    /// @return The number of columns
    Int
    get_num_cols() const
    {
        return this->cols_;
    }

    /// Get entry at specified location for reading
    ///
    /// @param i Row number
    /// @param j Column number
    /// @return Entry at the specified location
    const T &
    get(Int i, Int j) const
    {
        if (((i >= 0) && (i < this->rows_)) && ((j >= 0) && (j < this->cols_)))
            return this->values_[idx(i, j)];
        else
            throw Exception(fmt::format("Index ({}, {}) is out of matrix dimensions ({}, {})",
                                        i,
                                        j,
                                        this->rows_,
                                        this->cols_));
    }

    /// Obtain a column from the matrix
    ///
    /// @param col Index of the column
    /// @return Column as a DenseVector
    DynDenseMatrix<T>
    column(Int col) const
    {
        DynDenseMatrix<T> res(this->rows_, 1);
#ifdef NDEBUG
        for (Int idx = col, i = 0; i < this->rows_; ++i, idx += this->cols_)
            res.data(i) = data(idx);
#else
        for (Int i = 0; i < this->rows_; ++i)
            res(i, 0) = get(i, col);
#endif
        return res;
    }

    /// Obtain a column from the matrix
    ///
    /// @param row Index of the column
    /// @return Column as a DenseVector
    DynDenseMatrix<T>
    row(Int row) const
    {
        DynDenseMatrix<T> res(1, this->cols_);
#ifdef NDEBUG
        for (Int idx = row * this->cols_, i = 0; i < this->cols_; ++i, ++idx)
            res.data(i) = data(idx);
#else
        for (Int j = 0; j < this->cols_; ++j)
            res(0, j) = get(row, j);
#endif
        return res;
    }

    /// Resize the matrix
    ///
    /// @param m Number of rows
    /// @param n Number of columns
    void
    resize(Int m, Int n)
    {
        if (this->values_ != nullptr)
            release();
        this->rows_ = m;
        this->cols_ = n;
        if (m * n > 0)
            this->values_ = this->allocator_->allocate(m * n);
        else
            this->values_ = nullptr;
    }

    /// Get entry at specified location for writing
    ///
    /// @param i Row number
    /// @param j Column number
    /// @return Entry at the specified location
    T &
    set(Int i, Int j)
    {
        if (((i >= 0) && (i < this->rows_)) && ((j >= 0) && (j < this->cols_)))
            return this->values_[idx(i, j)];
        else
            throw Exception(fmt::format("Index ({}, {}) is out of matrix dimensions ({}, {})",
                                        i,
                                        j,
                                        this->rows_,
                                        this->cols_));
    }

    /// Set value at a specified location
    ///
    /// @param i Row number
    /// @param j Column number
    /// @param val Value to set at position (i, j)
    void
    set(Int i, Int j, const T & val)
    {
        if (((i >= 0) && (i < this->rows_)) && ((j >= 0) && (j < this->cols_)))
            this->values_[idx(i, j)] = val;
        else
            throw Exception(fmt::format("Index ({}, {}) is out of matrix dimensions ({}, {})",
                                        i,
                                        j,
                                        this->rows_,
                                        this->cols_));
    }

    /// Set a matrix row at once
    ///
    /// This is a convenience method
    /// @param row Row number
    /// @param vals Values of the row. `vals` must have `columns` values.
    void
    set_row(Int row, std::initializer_list<T> vals)
    {
        if (static_cast<Int>(vals.size()) == this->cols_) {
#ifdef NDEBUG
            for (Int idx = row * this->cols_, i = 0; i < this->cols_; ++i, ++idx)
                data(idx) = std::data(vals)[i];
#else
            for (Int i = 0; i < this->cols_; ++i)
                set(row, i) = std::data(vals)[i];
#endif
        }
        else
            throw Exception(
                fmt::format("Number of values ({}) must match the number of columns ({})",
                            vals.size(),
                            this->cols_));
    }

    /// Set a matrix row at once
    ///
    /// This is a convenience method
    /// @param row Row number
    /// @param vals Values of the row
    void
    set_row(Int row, const DynDenseVector<T> & vals)
    {
        if (vals.size() == this->cols_) {
#ifdef NDEBUG
            for (Int idx = row * this->cols_, i = 0; i < this->cols_; ++i, ++idx)
                data(idx) = vals(i);
#else
            for (Int i = 0; i < this->cols_; ++i)
                set(row, i) = vals(i);
#endif
        }
        else
            throw Exception(fmt::format("Number of values ({}) must match the number of rows ({})",
                                        vals.size(),
                                        this->rows_));
    }

    void
    set_row(Int row, const DynDenseMatrix<T> & vals)
    {
        if (vals.get_num_rows() == 1) {
            if (vals.get_num_cols() == this->cols_) {
#ifdef NDEBUG
                for (Int idx = row * this->cols_, i = 0; i < this->cols_; ++i, ++idx)
                    data(idx) = vals.data(i);
#else
                for (Int i = 0; i < this->cols_; ++i)
                    set(row, i) = vals(0, i);
#endif
            }
            else
                throw Exception(
                    fmt::format("Number of values ({}) must match the number of columns ({})",
                                vals.get_num_cols(),
                                this->cols_));
        }
        else
            throw Exception(fmt::format("Row matrix must have just one row"));
    }

    void
    set_col(Int col, std::initializer_list<T> vals)
    {
        if (static_cast<Int>(vals.size()) == this->rows_) {
#ifdef NDEBUG
            for (Int idx = col, i = 0; i < this->rows_; ++i, idx += this->cols_)
                data(idx) = std::data(vals)[i];
#else
            for (Int i = 0; i < this->rows_; ++i)
                set(i, col) = std::data(vals)[i];
#endif
        }
        else
            throw Exception(fmt::format("Number of values ({}) must match the number of rows ({})",
                                        vals.size(),
                                        this->rows_));
    }

    void
    set_col(Int col, const std::vector<T> & vals)
    {
        if (static_cast<Int>(vals.size()) == this->rows_) {
#ifdef NDEBUG
            for (Int idx = col, i = 0; i < this->rows_; ++i, idx += this->cols_)
                data(idx) = vals[i];
#else
            for (Int i = 0; i < this->rows_; ++i)
                set(i, col) = vals[i];
#endif
        }
        else
            throw Exception(fmt::format("Number of values ({}) must match the number of rows ({})",
                                        vals.size(),
                                        this->rows_));
    }

    void
    set_col(Int col, const DynDenseVector<T> & vals)
    {
        if (vals.size() == this->rows_) {
#ifdef NDEBUG
            for (Int idx = col, i = 0; i < this->rows_; ++i, idx += this->cols_)
                data(idx) = vals(i);
#else
            for (Int i = 0; i < this->rows_; ++i)
                set(i, col) = vals(i);
#endif
        }
        else
            throw Exception(fmt::format("Number of values ({}) must match the number of rows ({})",
                                        vals.size(),
                                        this->rows_));
    }

    /// Set all matrix entries to zero, i.e. mat[i,j] = 0.
    void
    zero()
    {
        zero_impl(std::is_fundamental<T>());
    }

    /// Set `alpha` into all matrix entries, i.e. mat[i, j] = alpha
    ///
    /// @param alpha Value to set into matrix entries
    void
    set_values(const T & alpha)
    {
        for (Int i = 0; i < this->rows_ * this->cols_; ++i)
            this->values_[i] = alpha;
    }

    /// Multiply all entries by a scalar value
    ///
    /// @param alpha Value to multiple the matrix entries with
    void
    scale(Real alpha)
    {
#ifdef NDEBUG
        for (Int idx = 0, i = 0; i < this->rows_; ++i)
            for (Int j = 0; j < this->cols_; ++j, ++idx)
                this->data(idx) *= alpha;
#else
        for (Int i = 0; i < this->rows_; ++i)
            for (Int j = 0; j < this->cols_; ++j)
                set(i, j) *= alpha;
#endif
    }

    /// Add matrix `x` to this matrix
    ///
    /// @param x Matrix to add
    void
    add(const DynDenseMatrix<T> & x)
    {
        if ((this->rows_ == x.rows_) && (this->cols_ == x.cols_)) {
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    this->data(idx) += x.data(idx);
#else
            for (Int i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j)
                    set(i, j) += x.get(i, j);
#endif
        }
        else
            throw Exception(
                fmt::format("Matrix dimensions ({}, {}) must match the operand dimensions({}, {})",
                            this->rows_,
                            this->cols_,
                            x.rows_,
                            x.cols_));
    }

    /// Subtract matrix `x` from this matrix
    ///
    /// @param x Matrix to subtract
    void
    subtract(const DynDenseMatrix<T> & x)
    {
        if ((this->rows_ == x.rows_) && (this->cols_ == x.cols_)) {
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    this->data(idx) -= x.data(idx);
#else
            for (Int i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j)
                    set(i, j) -= x.get(i, j);
#endif
        }
        else
            throw Exception(
                fmt::format("Matrix dimensions ({}, {}) must match the operand dimensions({}, {})",
                            this->rows_,
                            this->cols_,
                            x.rows_,
                            x.cols_));
    }

    /// Multiply the matrix by a vector
    ///
    /// Vector size must be equal to the number of columns
    /// @param x Vector to multiply by
    /// @return Resulting vector
    DynDenseVector<T>
    mult(const DynDenseVector<T> & x) const
    {
        if (this->cols_ == x.size()) {
            DynDenseVector<T> res(this->rows_);
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i) {
                T prod = 0.;
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    prod += data(idx) * x(j);
                res(i) = prod;
            }
#else
            for (Int i = 0; i < this->rows_; ++i) {
                T prod = 0.;
                for (Int j = 0; j < this->cols_; ++j)
                    prod += get(i, j) * x(j);
                res(i) = prod;
            }
#endif
            return res;
        }
        throw Exception(fmt::format("Number of columns ({}) must match the vector size ({})",
                                    this->cols_,
                                    x.size()));
    }

    DynDenseMatrix<T>
    mult(const DynDenseMatrix<T> & x) const
    {
        if (this->cols_ == x.rows_) {
            DynDenseMatrix<T> res(this->rows_, x.cols_);
#ifdef NDEBUG
            for (Int i = 0; i < x.cols_; ++i) {
                for (Int idx = 0, res_idx = i, j = 0; j < this->rows_; ++j, res_idx += x.cols_) {
                    T prod = 0.;
                    for (Int x_idx = i, k = 0; k < this->cols_; ++k, ++idx, x_idx += x.cols_)
                        prod += data(idx) * x.data(x_idx);
                    res.data(res_idx) = prod;
                }
            }
#else
            for (Int i = 0; i < this->rows_; ++i) {
                for (Int j = 0; j < x.cols_; ++j) {
                    T prod = 0.;
                    for (Int k = 0; k < this->cols_; ++k)
                        prod += get(i, k) * x(k, j);
                    res(i, j) = prod;
                }
            }
#endif
            return res;
        }
        else
            throw Exception(fmt::format("Number of columns ({}) must match number of rows ({})",
                                        this->cols_,
                                        x.rows_));
    }

    /// Get diagonal of the matrix as a DynDenseVector
    ///
    /// @return Matrix diagonal as a vector
    DynDenseVector<T>
    diagonal() const
    {
        if (this->rows_ == this->cols_) {
            DynDenseVector<T> diag(this->rows_);
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i, idx += this->cols_ + 1)
                diag.data(i) = this->data(idx);
#else
            for (Int i = 0; i < this->cols_; ++i)
                diag(i) = get(i, i);
#endif
            return diag;
        }
        else
            throw Exception("Diagonal can be obtained only for square matrices");
    }

    /// Transpose the matrix
    ///
    /// @return Transposed matrix
    DynDenseMatrix<T>
    transposed() const
    {
        DynDenseMatrix<T> tr(this->cols_, this->rows_);
#ifdef NDEBUG
        for (Int idx = 0, i = 0; i < this->rows_; ++i)
            for (Int tr_idx = i, j = 0; j < this->cols_; ++j, ++idx, tr_idx += this->rows_)
                tr.data(tr_idx) = data(idx);
#else
        for (Int i = 0; i < this->rows_; ++i)
            for (Int j = 0; j < this->cols_; ++j)
                tr(j, i) = get(i, j);
#endif
        return tr;
    }

    // operators

    /// Get a value at position (i, j) for reading
    ///
    /// @param i Row number
    /// @param j Col number
    /// @return Value at the position (i, j)
    const T &
    operator()(Int i, Int j) const
    {
        return get(i, j);
    }

    /// Get a value at position (i, j) for writing
    ///
    /// @param i Row number
    /// @param j Col number
    /// @return Value at position (i, j)
    T &
    operator()(Int i, Int j)
    {
        return set(i, j);
    }

    DynDenseMatrix<T>
    operator-() const
    {
        DynDenseMatrix<T> res(this->rows_, this->cols_);
#ifdef NDEBUG
        for (Int idx = 0, i = 0; i < this->rows_; ++i)
            for (Int j = 0; j < this->cols_; ++j, ++idx)
                res.data(idx) = -this->data(idx);
#else
        for (Int i = 0; i < this->rows_ * this->cols_; ++i)
            res.values_[i] = -this->values_[i];
#endif
        return res;
    }

    /// Add matrix `a` to this matrix and return the result
    ///
    /// @param a Matrix to add
    /// @return Resulting matrix
    DynDenseMatrix<T>
    operator+(const DynDenseMatrix<T> & a) const
    {
        if ((a.rows_ == this->rows_) && (a.cols_ == this->cols_)) {
            DynDenseMatrix<T> res(this->rows_, this->cols_);
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    res.data(idx) = this->data(idx) + a.data(idx);
#else
            for (Int i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j)
                    res(i, j) = this->get(i, j) + a.get(i, j);
#endif
            return res;
        }
        else
            throw Exception(
                fmt::format("Number of rows and columns must match (rows: {} != {}, cols {} != {})",
                            this->rows_,
                            a.rows_,
                            this->cols_,
                            a.cols_));
    }

    /// Add matrix to this matrix
    ///
    /// @param a Matrix to add
    /// @return Resulting matrix, i.e. `this + a`
    DynDenseMatrix<T> &
    operator+=(const DynDenseMatrix<T> & a)
    {
        if ((a.rows_ == this->rows_) && (a.cols_ == this->cols_)) {
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    this->data(idx) += a.data(idx);
#else
            for (Int i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j)
                    set(i, j) += a.get(i, j);
#endif
            return *this;
        }
        else
            throw Exception(
                fmt::format("Number of rows and columns must match (rows: {} != {}, cols {} != {})",
                            this->rows_,
                            a.rows_,
                            this->cols_,
                            a.cols_));
    }

    /// Subtract matrix `a` from this matrix and return the result
    ///
    /// @param a Matrix to subtract
    /// @return Resulting matrix
    DynDenseMatrix<T>
    operator-(const DynDenseMatrix<T> & a) const
    {
        if ((a.rows_ == this->rows_) && (a.cols_ == this->cols_)) {
            DynDenseMatrix<T> res(this->rows_, this->cols_);
#ifdef NDEBUG
            for (Int idx = 0, i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j, ++idx)
                    res.data(idx) = this->data(idx) - a.data(idx);
#else
            for (Int i = 0; i < this->rows_; ++i)
                for (Int j = 0; j < this->cols_; ++j)
                    res(i, j) = this->get(i, j) - a.get(i, j);
#endif
            return res;
        }
        else
            throw Exception(
                fmt::format("Number of rows and columns must match (rows: {} != {}, cols {} != {})",
                            this->rows_,
                            a.rows_,
                            this->cols_,
                            a.cols_));
    }

    /// Multiply this matrix with a scalar value
    ///
    /// @param alpha Value to multiply with
    /// @return Resulting matrix
    DynDenseMatrix<T>
    operator*(Real alpha) const
    {
        DynDenseMatrix<T> m(*this);
        m.scale(alpha);
        return m;
    }

    /// Multiply this matrix with a vector
    ///
    /// @param rhs Vector to multiply with
    /// @return Resulting vector
    DynDenseVector<T>
    operator*(const DynDenseVector<T> & rhs) const
    {
        return mult(rhs);
    }

    DynDenseMatrix<T>
    operator*(const DynDenseMatrix<T> & x) const
    {
        return mult(x);
    }

    /// Get access to the underlying data
    ///
    /// WARNING: Avoid using this API as much as you can
    /// @return Pointer to the underlying matrix entries
    T *
    data()
    {
        return this->values_;
    }

    /// Get access to the underlying data
    ///
    /// WARNING: Avoid using this API as much as you can
    /// @return Pointer to the underlying matrix entries
    const T *
    data() const
    {
        return this->values_;
    }

    static DynDenseMatrix<T>
    create_diagonal(const std::vector<T> & vals)
    {
        DynDenseMatrix<T> res(vals.size(), vals.size());
        res.zero();
#ifdef NDEBUG
        for (Int idx = 0, i = 0; i < static_cast<Int>(vals.size()); ++i, idx += res.cols_ + 1)
            res.data(idx) = vals[i];
#else
        for (Int i = 0; i < static_cast<Int>(vals.size()); ++i)
            res(i, i) = vals[i];
#endif
        return res;
    }

protected:
    void
    zero_impl(std::true_type)
    {
        set_values(0);
    }

    void
    zero_impl(std::false_type)
    {
        for (Int i = 0; i < this->rows_ * this->cols_; ++i)
            this->values_[i].zero();
    }

private:
    /// Mapping function from (row, col) to the offset into the internal array that stores the
    /// matrix entries
    ///
    /// @param i Row number
    /// @param j Column number
    /// @return Offset into the `values` array that contains the entry at position (row, col)
    Int
    idx(Int i, Int j) const
    {
        return i * this->cols_ + j;
    }

    T &
    data(Int idx)
    {
        return this->values_[idx];
    }

    T
    data(Int idx) const
    {
        return this->values_[idx];
    }

    void
    release()
    {
        if (this->values_ != nullptr) {
            this->allocator_->deallocate(this->values_, this->rows_ * this->cols_);
            this->values_ = nullptr;
            this->rows_ = 0;
            this->cols_ = 0;
        }
    }

    /// Memory allocator
    Allocator<T> * allocator_;
    /// Number of rows
    Int rows_;
    /// Number of columns
    Int cols_;
    /// Array that stores the matrix entries
    T * values_;

public:
    /// Get the allocator
    ///
    /// @return The allocator
    Allocator<T> *
    get_allocator() const
    {
        return this->allocator_;
    }

public:
    static DenseVector<T, -1>
    solve_lower(const DenseMatrix<T, -1> & L, const DenseVector<T, -1> & b)
    {
        auto n = b.get_num_rows();
        DenseVector<T, -1> x(n);
        for (Int i = 0; i < n; ++i) {
            x(i) = b(i);
            for (Int j = 0; j < i; ++j)
                x(i) -= L(i, j) * x(j);
            x(i) /= L(i, i);
        }
        return x;
    }

    static DenseVector<T, -1>
    solve_upper(const DenseMatrix<T, -1> & U, const DenseVector<T, -1> & b)
    {
        auto n = b.get_num_rows();
        DenseVector<T, -1> x(n);
        for (Int i = n - 1; i >= 0; --i) {
            x(i) = b(i);
            for (Int j = i + 1; j < n; ++j)
                x(i) -= U(i, j) * x(j);
            x(i) /= U(i, i);
        }
        return x;
    }

    static std::tuple<DenseMatrix<T, -1, -1>, DenseMatrix<T, -1, -1>>
    lu_decomposition(const DynDenseMatrix<T> & A)
    {
        auto n = A.get_num_rows();
        DynDenseMatrix<T> L(n, n), U(n, n);
        for (Int i = 0; i < n; ++i) {
            for (Int j = 0; j < n; ++j) {
                if (i <= j) {
                    U(i, j) = A(i, j);
                    for (Int k = 0; k < i; ++k)
                        U(i, j) -= L(i, k) * U(k, j);

                    if (i == j)
                        L(i, j) = 1;
                    else
                        L(i, j) = 0;
                }
                else {
                    L(i, j) = A(i, j);
                    for (Int k = 0; k < j; ++k)
                        L(i, j) -= L(i, k) * U(k, j);

                    L(i, j) /= U(j, j);
                    U(i, j) = 0;
                }
            }
        }
        return { L, U };
    }

    static DenseMatrix<T, -1>
    inverse(const DenseMatrix<T, -1> & mat)
    {
        if (mat.get_num_rows() != mat.get_num_cols())
            throw Exception("Matrix must be square to be inverted");
        auto n = mat.get_num_rows();
        DynDenseMatrix<T> inv(n, n);
        auto [L, U] = lu_decomposition(mat);
        DenseVector<T, -1> e(n);
        for (Int i = 0; i < n; ++i) {
            e.zero();
            e(i) = 1.;
            auto y = solve_lower(L, e);
            auto x = solve_upper(U, y);
            inv.set_col(i, x);
        }
        return inv;
    }
};

/// Compute transpose
///
/// @param mat Matrix to transpose
/// @return Transposed matrix
template <typename T>
inline DynDenseMatrix<T>
transpose(const DynDenseMatrix<T> & mat)
{
    return mat.transposed();
}

template <typename T>
inline DynDenseMatrix<T>
operator*(Real alpha, const DynDenseMatrix<T> & a)
{
    DynDenseMatrix<T> res(a.get_num_rows(), a.get_num_cols());
    for (Int i = 0; i < a.get_num_rows() * a.get_num_cols(); ++i)
        res.data()[i] = alpha * a.data()[i];
    return res;
}

template <typename T>
std::ostream &
operator<<(std::ostream & os, const DynDenseMatrix<T> & obj)
{
    for (Int i = 0; i < obj.get_num_rows(); ++i) {
        os << "(";
        for (Int j = 0; j < obj.get_num_cols(); ++j) {
            os << obj(i, j);
            if (j < obj.get_num_cols() - 1)
                os << ", ";
        }
        os << ")" << std::endl;
    }
    return os;
}

/// Compute LU decomposition of a matrix
///
/// @param A Matrix to decompose
/// @return Tuple of matrices L and U
template <Int N>
inline std::tuple<DenseMatrix<Real, N, N>, DenseMatrix<Real, N, N>>
lu_decomposition(const DenseMatrix<Real, N> & A)
{
    return DenseMatrix<Real, N>::lu_decomposition(A);
}

/// Compute inverse of this matrix
///
/// @param mat Matrix to invert
/// @return Inverted matrix
template <Int N>
inline DenseMatrix<Real, N>
inverse(const DenseMatrix<Real, N> & mat)
{
    return DenseMatrix<Real, N>::inverse(mat);
}

template <>
inline DenseMatrix<Real, 1>
inverse(const DenseMatrix<Real, 1> & mat)
{
    DenseMatrix<Real, 1> inv;
    inv(0, 0) = 1. / mat.data()[0];
    return inv;
}

template <>
inline DenseMatrix<Real, 2>
inverse(const DenseMatrix<Real, 2> & mat)
{
    Real det = determinant(mat);
    if (det == 0.)
        throw Exception("Inverting of a matrix failed: matrix is singular.");

    DenseMatrix<Real, 2> inv;
    inv.data()[0] = mat.data()[3];
    inv.data()[1] = -mat.data()[1];
    inv.data()[2] = -mat.data()[2];
    inv.data()[3] = mat.data()[0];
    inv.scale(1. / det);
    return inv;
}

template <>
inline DenseMatrix<Real, 3>
inverse(const DenseMatrix<Real, 3> & mat)
{
    Real det = determinant(mat);
    if (det == 0.)
        throw Exception("Inverting of a matrix failed: matrix is singular.");

    DenseMatrix<Real, 3> inv;
    inv(0, 0) = (mat.data()[4] * mat.data()[8] - mat.data()[5] * mat.data()[7]);
    inv(1, 0) = -(mat.data()[3] * mat.data()[8] - mat.data()[5] * mat.data()[6]);
    inv(2, 0) = (mat.data()[3] * mat.data()[7] - mat.data()[4] * mat.data()[6]);
    inv(0, 1) = -(mat.data()[1] * mat.data()[8] - mat.data()[2] * mat.data()[7]);
    inv(1, 1) = (mat.data()[0] * mat.data()[8] - mat.data()[2] * mat.data()[6]);
    inv(2, 1) = -(mat.data()[0] * mat.data()[7] - mat.data()[1] * mat.data()[6]);
    inv(0, 2) = (mat.data()[1] * mat.data()[5] - mat.data()[2] * mat.data()[4]);
    inv(1, 2) = -(mat.data()[0] * mat.data()[5] - mat.data()[2] * mat.data()[3]);
    inv(2, 2) = (mat.data()[0] * mat.data()[4] - mat.data()[1] * mat.data()[3]);
    inv.scale(1. / det);
    return inv;
}

} // namespace godzilla
