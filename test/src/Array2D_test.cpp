#include "gmock/gmock.h"
#include "godzilla/Array2D.h"

using namespace godzilla;

TEST(Array2DTest, create)
{
    Array2D<Real> arr;
    arr.create(2, 5);
    EXPECT_EQ(arr.get_num_rows(), 2);
    EXPECT_EQ(arr.get_num_cols(), 5);
    arr.destroy();
}

TEST(Array2DTest, zero)
{
    Array2D<Real> arr;
    arr.create(2, 5);
    for (Int i = 0; i < 2; ++i)
        for (Int j = 0; j < 5; ++j)
            arr(i, j) = 1.;
    arr.zero();
    for (Int i = 0; i < 2; ++i)
        for (Int j = 0; j < 5; ++j)
            EXPECT_EQ(arr(i, j), 0.);
    arr.destroy();
}

TEST(Array2DTest, default_allocator)
{
    Array2D<Real> arr(2, 5);
    EXPECT_EQ(arr.get_allocator(), &DefaultAllocator<Real>::get());
}

TEST(Array2DTest, arena_allocator_ctor)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);
    EXPECT_EQ(arena.mark(), 0);

    Array2D<Real> arr(2, 5, alloc);
    EXPECT_EQ(arena.mark(), 10 * sizeof(Real));
    EXPECT_EQ(arr.get_allocator(), &alloc);

    arr(0, 0) = 42.;
    EXPECT_DOUBLE_EQ(arr(0, 0), 42.);
}

TEST(Array2DTest, arena_allocator_empty_and_create)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);

    Array2D<Real> arr(alloc);
    EXPECT_EQ(arena.mark(), 0);
    EXPECT_EQ(arr.get_allocator(), &alloc);

    arr.create(3, 4);
    EXPECT_EQ(arena.mark(), 12 * sizeof(Real));
}

TEST(Array2DTest, arena_allocator_copy)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);

    Array2D<Real> arr(2, 2, alloc);
    arr.set(7.0);

    Array2D<Real> copy(arr);
    EXPECT_EQ(arena.mark(), 8 * sizeof(Real));
    EXPECT_EQ(copy.get_allocator(), &alloc);
    EXPECT_DOUBLE_EQ(copy(0, 0), 7.0);
}

TEST(Array2DTest, arena_allocator_move)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);

    Array2D<Real> arr(2, 2, alloc);
    arr.set(8.0);

    Array2D<Real> moved(std::move(arr));
    EXPECT_EQ(moved.get_allocator(), &alloc);
    EXPECT_DOUBLE_EQ(moved(0, 0), 8.0);
    EXPECT_FALSE(arr);
    EXPECT_EQ(arr.get_allocator(), &DefaultAllocator<Real>::get());
}

TEST(Array2DTest, arena_allocator_assign)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);

    Array2D<Real> a(2, 2, alloc);
    a.set(1.0);

    Array2D<Real> b;
    b = a;
    EXPECT_EQ(b.get_allocator(), &alloc);
    EXPECT_DOUBLE_EQ(b(0, 0), 1.0);
}

TEST(Array2DTest, arena_allocator_move_assign)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<Real> alloc(arena);

    Array2D<Real> a;
    Array2D<Real> b(2, 2, alloc);
    b.set(55.0);

    a = std::move(b);
    EXPECT_EQ(a.get_allocator(), &alloc);
    EXPECT_DOUBLE_EQ(a(0, 0), 55.0);
    EXPECT_FALSE(b);
    EXPECT_EQ(b.get_allocator(), &DefaultAllocator<Real>::get());
}
