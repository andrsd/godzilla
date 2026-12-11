#include <gmock/gmock.h>
#include "godzilla/MemoryArena.h"
#include "godzilla/Allocators.h"

using namespace godzilla;

TEST(MemoryArenaTest, long_strings_are_allocated_from_arena)
{
    // C++ is dickulus
    using String = std::basic_string<char, std::char_traits<char>, MemoryArenaAllocator<char>>;

    MemoryArena arena(1024);
    MemoryArenaAllocator<char> alloc(arena);
    EXPECT_EQ(arena.mark(), 0);

    String str1("I need a very long string that has more than 26 bytes I think", alloc);
#ifdef __clang__
    EXPECT_EQ(arena.mark(), 64);
#else
    EXPECT_EQ(arena.mark(), 62);
#endif
}

TEST(MemoryArenaTest, small_strings_are_not_allocated_from_arena)
{
    // C++ is dickulus
    using String = std::basic_string<char, std::char_traits<char>, MemoryArenaAllocator<char>>;

    MemoryArena arena(1024);
    MemoryArenaAllocator<char> alloc(arena);
    EXPECT_EQ(arena.mark(), 0);

    String str1("a", alloc);
    EXPECT_EQ(arena.mark(), 0);
}

TEST(MemoryArenaTest, rewind_in_arena)
{
    // C++ is dickulus
    using String = std::basic_string<char, std::char_traits<char>, MemoryArenaAllocator<char>>;

    MemoryArena arena(1024);
    MemoryArenaAllocator<char> alloc(arena);
    EXPECT_EQ(arena.mark(), 0);

    String str1("I need a very long string that has more than 26 bytes I think", alloc);
#ifdef __clang__
    EXPECT_EQ(arena.mark(), 64);
#else
    EXPECT_EQ(arena.mark(), 62);
#endif
    {
        auto marker = arena.mark();
        String str2("Avoiding small string allocation optimization by using long text", alloc);
#ifdef __clang__
        EXPECT_EQ(arena.mark(), 136);
#else
        EXPECT_EQ(arena.mark(), 127);
#endif
        arena.rewind(marker);
    }
#ifdef __clang__
    EXPECT_EQ(arena.mark(), 64);
#else
    EXPECT_EQ(arena.mark(), 62);
#endif
}

TEST(MemoryArenaTest, reset_arena)
{
    // C++ is dickulus
    using String = std::basic_string<char, std::char_traits<char>, MemoryArenaAllocator<char>>;

    MemoryArena arena(1024);
    MemoryArenaAllocator<char> alloc(arena);

    String str1("A very long string that has more than 24 characters", alloc);

    arena.reset();
    EXPECT_EQ(arena.mark(), 0);

    // this will override str1
    String str2("Avoiding small string allocation optimization by using long text", alloc);
    EXPECT_EQ(str1, "Avoiding small string allocation optimization by us");
}

TEST(MemoryArenaTest, capacity)
{
    MemoryArena arena(512);
    EXPECT_EQ(arena.capacity(), 512);
}

TEST(MemoryArenaTest, connect_two_allocators_of_different_types)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<int> int_alloc(arena);
    MemoryArenaAllocator<double> double_alloc(arena);

    int * ints = int_alloc.allocate(4);
    for (int i = 0; i < 4; ++i)
        ints[i] = (i + 1) * 10;

    double * doubles = double_alloc.allocate(3);
    doubles[0] = 1.23;
    doubles[1] = 4.56;
    doubles[2] = 7.89;

    EXPECT_EQ(reinterpret_cast<uintptr_t>(doubles) % alignof(double), 0);
    for (int i = 0; i < 4; ++i)
        EXPECT_EQ(ints[i], (i + 1) * 10);

    EXPECT_DOUBLE_EQ(doubles[0], 1.23);
    EXPECT_DOUBLE_EQ(doubles[1], 4.56);
    EXPECT_DOUBLE_EQ(doubles[2], 7.89);
}

TEST(MemoryArenaTest, rebind_allocator)
{
    MemoryArena arena(1024);
    MemoryArenaAllocator<int> int_alloc(arena);
    MemoryArenaAllocator<double> double_alloc(int_alloc);

    int * ints = int_alloc.allocate(2);
    double * doubles = double_alloc.allocate(2);
    ints[0] = 42;
    ints[1] = 84;
    doubles[0] = 3.14159;
    doubles[1] = 2.71828;

    EXPECT_EQ(ints[0], 42);
    EXPECT_EQ(ints[1], 84);
    EXPECT_DOUBLE_EQ(doubles[0], 3.14159);
    EXPECT_DOUBLE_EQ(doubles[1], 2.71828);
}

TEST(MemoryArenaDeathTest, out_of_memory)
{
    MemoryArena arena(16);
    MemoryArenaAllocator<int> alloc(arena);
    EXPECT_DEATH(alloc.allocate(10), "Arena out of memory");
}
