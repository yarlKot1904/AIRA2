#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

#include "Array.hpp"

namespace {
struct CopyOnly {
  explicit CopyOnly(int value) noexcept : value(value) {}
  CopyOnly(const CopyOnly&) = default;
  CopyOnly(CopyOnly&&) = delete;
  CopyOnly& operator=(const CopyOnly&) = delete;
  CopyOnly& operator=(CopyOnly&&) = delete;

  int value;
};

struct Tracked {
  static inline int constructions = 0;
  static inline int destructions = 0;

  int value;

  explicit Tracked(int value = 0) noexcept : value(value) { ++constructions; }

  Tracked(const Tracked& other) noexcept : value(other.value) {
    ++constructions;
  }

  Tracked(Tracked&& other) noexcept : value(other.value) { ++constructions; }

  Tracked& operator=(const Tracked&) = default;
  Tracked& operator=(Tracked&&) noexcept = default;

  ~Tracked() noexcept { ++destructions; }
};

}  // namespace

// ArrayState
TEST(ArrayState, DefaultArrIsEmpty) {
  const Array<int> arr{};

  EXPECT_EQ(arr.size(), 0);
}
TEST(ArrayState, SupportNonDefaultConstructor) {
  struct Element {
    explicit Element(int value) : value(value) {}

    int value;
  };

  const Array<Element> array{};
  EXPECT_EQ(array.size(), 0);
}

// ArrayConstructor
TEST(ArrayConstruction, DefaultCapacity) {
  const Array<int> array;

  EXPECT_EQ(array.size(), 0u);
  EXPECT_EQ(array.capacity(), 8u);
}
TEST(ArrayConstruction, CustomCapacity) {
  const Array<int> array(32);

  EXPECT_EQ(array.size(), 0u);
  EXPECT_EQ(array.capacity(), 32u);
}
TEST(ArrayConstruction, ZeroCapacity) {
  const Array<int> array(0);

  EXPECT_EQ(array.size(), 0u);
  EXPECT_EQ(array.capacity(), 0u);
}
TEST(ArrayConstruction, DoesNotConstructUnusedElements) {
  Tracked::constructions = 0;
  Tracked::destructions = 0;

  {
    Array<Tracked> array(10);

    EXPECT_EQ(array.capacity(), 10u);
    EXPECT_EQ(Tracked::constructions, 0);
  }

  EXPECT_EQ(Tracked::destructions, 0);
}
// ArrayInsertion
TEST(ArrayInsertion, AppendAndGrow) {
  Array<int> array(2);

  EXPECT_EQ(array.insert(10), 0u);
  EXPECT_EQ(array.insert(20), 1u);
  EXPECT_EQ(array.insert(30), 2u);

  EXPECT_EQ(array.size(), 3u);
  EXPECT_EQ(array.capacity(), 4u);

  EXPECT_EQ(array[0], 10);
  EXPECT_EQ(array[1], 20);
  EXPECT_EQ(array[2], 30);
}
TEST(ArrayInsertion, InsertAtIndex) {
  Array<int> array(4);

  array.insert(10);
  array.insert(30);

  EXPECT_EQ(array.insert(1, 20), 1u);

  EXPECT_EQ(array.size(), 3u);
  EXPECT_EQ(array.capacity(), 4u);

  EXPECT_EQ(array[0], 10);
  EXPECT_EQ(array[1], 20);
  EXPECT_EQ(array[2], 30);
}
TEST(ArrayInsertion, InsertFromSameArray) {
  Array<std::string> array(2);

  array.insert("A");
  array.insert("B");

  array.insert(0, array[1]);

  EXPECT_EQ(array.size(), 3u);
  EXPECT_EQ(array.capacity(), 4u);

  EXPECT_EQ(array[0], "B");
  EXPECT_EQ(array[1], "A");
  EXPECT_EQ(array[2], "B");
}
TEST(ArrayInsertion, InsertsCopyOnlyElements) {
  Array<CopyOnly> array(3);
  array.insert(CopyOnly(10));
  array.insert(CopyOnly(30));
  const CopyOnly* const original_buffer = array.begin();

  EXPECT_EQ(array.insert(1, CopyOnly(20)), 1u);
  ASSERT_EQ(array.size(), 3u);
  EXPECT_EQ(array.capacity(), 3u);
  EXPECT_EQ(array.begin(), original_buffer);
  EXPECT_EQ(array[0].value, 10);
  EXPECT_EQ(array[1].value, 20);
  EXPECT_EQ(array[2].value, 30);

  EXPECT_EQ(array.insert(0, array[2]), 0u);
  ASSERT_EQ(array.size(), 4u);
  EXPECT_EQ(array.capacity(), 6u);
  EXPECT_EQ(array[0].value, 30);
  EXPECT_EQ(array[1].value, 10);
  EXPECT_EQ(array[2].value, 20);
  EXPECT_EQ(array[3].value, 30);
}
// ArrayRemoval
TEST(ArrayRemoval, RemoveFromMiddle) {
  Array<int> array(4);

  array.insert(10);
  array.insert(20);
  array.insert(30);

  array.remove(1);

  EXPECT_EQ(array.size(), 2u);
  EXPECT_EQ(array.capacity(), 4u);

  EXPECT_EQ(array[0], 10);
  EXPECT_EQ(array[1], 30);
}
TEST(ArrayRemoval, RemoveOnlyElement) {
  Array<int> array(4);

  array.insert(42);
  array.remove(0);

  EXPECT_EQ(array.size(), 0u);
  EXPECT_EQ(array.capacity(), 4u);
}
TEST(ArrayRemoval, RemovesFirstAndLastWithoutAssignment) {
  Array<CopyOnly> array(3);
  array.insert(CopyOnly(10));
  array.insert(CopyOnly(20));
  array.insert(CopyOnly(30));
  const CopyOnly* const original_buffer = array.begin();

  array.remove(0);
  ASSERT_EQ(array.size(), 2u);
  EXPECT_EQ(array[0].value, 20);
  EXPECT_EQ(array[1].value, 30);

  array.remove(array.size() - 1);
  ASSERT_EQ(array.size(), 1u);
  EXPECT_EQ(array[0].value, 20);
  EXPECT_EQ(array.capacity(), 3u);
  EXPECT_EQ(array.begin(), original_buffer);
}
// ArrayCopy
TEST(ArrayCopy, CopyConstructor) {
  Array<std::string> original(4);
  original.insert("Hello");

  Array<std::string> copy(original);

  EXPECT_EQ(copy.size(), 1u);
  EXPECT_EQ(copy.capacity(), 4u);
  EXPECT_EQ(copy[0], "Hello");

  copy[0] = "World";

  EXPECT_EQ(original[0], "Hello");
  EXPECT_EQ(copy[0], "World");
}
TEST(ArrayCopy, CopyAssignment) {
  Array<int> original(4);
  original.insert(10);
  original.insert(20);

  Array<int> copy(1);
  copy.insert(99);

  copy = original;

  EXPECT_EQ(copy.size(), 2u);
  EXPECT_EQ(copy.capacity(), 4u);
  EXPECT_EQ(copy[0], 10);
  EXPECT_EQ(copy[1], 20);

  copy[0] = 100;

  EXPECT_EQ(original[0], 10);
}
// ArrayMove
TEST(ArrayMove, MoveConstructor) {
  Array<int> original(4);
  original.insert(42);

  int* address = &original[0];

  Array<int> moved(std::move(original));

  EXPECT_EQ(moved.size(), 1u);
  EXPECT_EQ(moved.capacity(), 4u);
  EXPECT_EQ(moved[0], 42);

  EXPECT_EQ(&moved[0], address);

  EXPECT_EQ(original.size(), 0u);
  EXPECT_EQ(original.capacity(), 0u);

  original.insert(100);

  EXPECT_EQ(original[0], 100);
}
TEST(ArrayMove, MoveAssignment) {
  Array<std::string> original(4);
  original.insert("Hello");

  Array<std::string> moved(2);
  moved.insert("Old value");

  moved = std::move(original);

  EXPECT_EQ(moved.size(), 1u);
  EXPECT_EQ(moved[0], "Hello");

  EXPECT_EQ(original.size(), 0u);
  EXPECT_EQ(original.capacity(), 0u);
}
// Iterator
TEST(ArrayIterator, ForwardTraversal) {
  Array<int> array;

  array.insert(10);
  array.insert(20);

  auto it = array.iterator();

  ASSERT_TRUE(it.hasNext());
  EXPECT_EQ(it.get(), 10);

  it.set(100);
  EXPECT_EQ(array[0], 100);

  ++it;

  ASSERT_TRUE(it.hasNext());
  EXPECT_EQ(*it, 20);

  it.next();

  EXPECT_FALSE(it.hasNext());
}
TEST(ArrayIterator, ReverseTraversal) {
  Array<int> array;

  array.insert(10);
  array.insert(20);

  auto it = array.reverseIterator();

  EXPECT_EQ(it.get(), 20);

  it.next();
  EXPECT_EQ(it.get(), 10);

  it.next();
  EXPECT_FALSE(it.hasNext());
}

TEST(ArrayIterator, ConstTraversal) {
  Array<int> array;
  array.insert(42);

  const Array<int>& constArray = array;
  auto it = constArray.constIterator();

  static_assert(std::is_same_v<decltype(it.get()), const int&>);

  EXPECT_EQ(it.get(), 42);
}
TEST(ArrayIterator, EmptyArray) {
  Array<int> array(0);

  EXPECT_FALSE(array.iterator().hasNext());
  EXPECT_FALSE(array.reverseIterator().hasNext());

  EXPECT_EQ(array.begin(), array.end());
}
TEST(ArrayIterator, RangeBasedFor) {
  Array<int> array;

  array.insert(10);
  array.insert(20);

  for (int& value : array) {
    value *= 2;
  }

  EXPECT_EQ(array[0], 20);
  EXPECT_EQ(array[1], 40);
}
// ArrayLifeTime
TEST(ArrayLifetime, ObjectLifetime) {
  Tracked::constructions = 0;
  Tracked::destructions = 0;

  {
    Array<Tracked> array(1);

    array.insert(Tracked(10));

    EXPECT_EQ(Tracked::constructions - Tracked::destructions, 1);

    array.insert(Tracked(20));
    array.insert(1, Tracked(15));

    EXPECT_EQ(Tracked::constructions - Tracked::destructions, 3);

    array.remove(1);

    EXPECT_EQ(Tracked::constructions - Tracked::destructions, 2);

    Array<Tracked> copy(array);

    EXPECT_EQ(Tracked::constructions - Tracked::destructions, 4);
  }

  EXPECT_EQ(Tracked::constructions, Tracked::destructions);
}

TEST(ArrayInsertion, LongStringsWithRepeatedGrowth) {
  Array<std::string> array(1);

  for (std::size_t i = 0; i < 10; ++i) {
    std::string value(64, static_cast<char>('a' + i));
    EXPECT_EQ(array.insert(value), i);
  }

  ASSERT_EQ(array.size(), 10u);
  EXPECT_EQ(array.capacity(), 16u);

  for (std::size_t i = 0; i < 10; ++i) {
    EXPECT_EQ(array[i], std::string(64, static_cast<char>('a' + i)));
  }
}

TEST(ArrayAssignment, SelfAssignment) {
  Array<int> array;
  array.insert(42);

  const Array<int>& same = array;
  array = same;
  Array<int>& movable = array;
  array = std::move(movable);

  ASSERT_EQ(array.size(), 1u);
  EXPECT_EQ(array[0], 42);
}
