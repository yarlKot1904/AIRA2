#ifndef DYNAMICARRAY_INCLUDE_ARRAY_HPP_
#define DYNAMICARRAY_INCLUDE_ARRAY_HPP_

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>
#include <utility>

#include "ArrayIterator.hpp"

template <typename T>
class Array final {
 public:
  using size_type = std::size_t;
  using Iterator = ArrayIterator<T, false>;
  using ConstIterator = ArrayIterator<T, true>;

  Array() noexcept : Array(kDefaultCapacity) {}

  explicit Array(size_type capacity) noexcept
      : data_(Allocate(capacity)), capacity_(capacity) {}

  ~Array() noexcept {
    DestroyRange(data_, size_);
    Deallocate(data_);
  }

  Array(const Array& other) noexcept
      : data_(Allocate(other.capacity_)), capacity_(other.capacity_) {
    for (; size_ < other.size_; ++size_) {
      ::new (static_cast<void*>(data_ + size_)) T(other[size_]);
    }
  }

  Array(Array&& other) noexcept
      : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }

  Array& operator=(const Array& other) noexcept {
    if (this != &other) {
      Array copy(other);
      swap(copy);
    }
    return *this;
  }

  Array& operator=(Array&& other) noexcept {
    if (this != &other) {
      Array tmp(std::move(other));
      swap(tmp);
    }
    return *this;
  }

  void swap(Array& other) noexcept {
    T* old_data = data_;
    size_type old_size = size_;
    size_type old_capacity = capacity_;

    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;

    other.data_ = old_data;
    other.size_ = old_size;
    other.capacity_ = old_capacity;
  }

  size_type size() const noexcept { return size_; }

  size_type capacity() const noexcept { return capacity_; }

  size_type insert(const T& value) noexcept {
    if (size_ == capacity_) {
      T tmp(value);
      Reallocate(NextCapacity());
      ::new (static_cast<void*>(data_ + size_))
          T(std::move_if_noexcept(tmp));
    } else {
      ::new (static_cast<void*>(data_ + size_)) T(value);
    }
    return size_++;
  }

  size_type insert(int index, const T& value) noexcept {
    assert(index >= 0);
    const size_type position = static_cast<size_type>(index);
    assert(position <= size_);

    if (position == size_) {
      return insert(value);
    }

    T tmp(value);
    if (size_ == capacity_) {
      Reallocate(NextCapacity());
    }

    for (size_type i = size_; i > position; --i) {
      ::new (static_cast<void*>(data_ + i))
          T(std::move_if_noexcept(data_[i - 1]));
      data_[i - 1].~T();
    }
    ::new (static_cast<void*>(data_ + position)) T(std::move_if_noexcept(tmp));

    ++size_;
    return position;
  }

  void remove(size_type index) noexcept {
    assert(index < size_);

    data_[index].~T();
    for (size_type i = index; i + 1 < size_; ++i) {
      ::new (static_cast<void*>(data_ + i))
          T(std::move_if_noexcept(data_[i + 1]));
      data_[i + 1].~T();
    }
    --size_;
  }

  T& operator[](size_type index) noexcept {
    assert(index < size_);
    return data_[index];
  }

  const T& operator[](size_type index) const noexcept {
    assert(index < size_);
    return data_[index];
  }

  Iterator iterator() noexcept { return Iterator(this, 0, 1); }

  ConstIterator iterator() const noexcept { return ConstIterator(this, 0, 1); }

  Iterator reverseIterator() noexcept {
    return Iterator(this, static_cast<std::ptrdiff_t>(size_) - 1, -1);
  }

  ConstIterator reverseIterator() const noexcept {
    return ConstIterator(this, static_cast<std::ptrdiff_t>(size_) - 1, -1);
  }

  ConstIterator constIterator() const noexcept { return iterator(); }

  ConstIterator reverseConstIterator() const noexcept {
    return reverseIterator();
  }

  T* begin() noexcept { return data_; }

  T* end() noexcept { return size_ == 0 ? data_ : data_ + size_; }

  const T* begin() const noexcept { return data_; }

  const T* end() const noexcept { data_ + size_; }

  const T* cbegin() const noexcept { return begin(); }

  const T* cend() const noexcept { return end(); }

 private:
  static_assert(alignof(T) <= alignof(std::max_align_t),
                "malloc does not support over-aligned types");

  static constexpr size_type kDefaultCapacity = 8;

  T* data_ = nullptr;
  size_type size_ = 0;
  size_type capacity_ = 0;

  static constexpr size_type MaxCapacity() noexcept {
    constexpr size_type by_bytes =
        std::numeric_limits<size_type>::max() / sizeof(T);
    constexpr size_type by_difference =
        static_cast<size_type>(std::numeric_limits<std::ptrdiff_t>::max());
    return by_bytes < by_difference ? by_bytes : by_difference;
  }

  static T* Allocate(size_type capacity) noexcept {
    if (capacity == 0) {
      return nullptr;
    }
    if (capacity > MaxCapacity()) {
      std::abort();
    }

    void* raw = std::malloc(capacity * sizeof(T));
    if (raw == nullptr) {
      std::abort();
    }
    return static_cast<T*>(raw);
  }

  static void Deallocate(T* data) noexcept { std::free(data); }

  static void DestroyRange(T* data, size_type count) noexcept {
    while (count > 0) {
      data[--count].~T();
    }
  }

  size_type NextCapacity() const noexcept {
    const size_type limit = MaxCapacity();
    if (capacity_ == limit) {
      std::abort();
    }
    if (capacity_ == 0) {
      return 1;
    }
    return capacity_ > limit / 2 ? limit : capacity_ * 2;
  }

  void Reallocate(size_type new_capacity) noexcept {
    T* new_data = Allocate(new_capacity);
    for (size_type i = 0; i < size_; ++i) {
      ::new (static_cast<void*>(new_data + i))
          T(std::move_if_noexcept(data_[i]));
    }

    DestroyRange(data_, size_);
    Deallocate(data_);
    data_ = new_data;
    capacity_ = new_capacity;
  }
};

#endif  // DYNAMICARRAY_INCLUDE_ARRAY_HPP_
