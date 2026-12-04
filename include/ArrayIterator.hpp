#ifndef DYNAMICARRAY_INCLUDE_ARRAY_ITERATOR_HPP_
#define DYNAMICARRAY_INCLUDE_ARRAY_ITERATOR_HPP_

#include <cassert>
#include <cstddef>
#include <type_traits>

template <typename T>
class Array;

template <typename T, bool IsConst>
class ArrayIterator final {
 public:
  using reference = std::conditional_t<IsConst, const T&, T&>;

  bool hasNext() const noexcept {
    return index_ >= 0 && static_cast<std::size_t>(index_) < array_->size();
  }

  reference get() const noexcept {
    assert(hasNext());
    return (*array_)[static_cast<std::size_t>(index_)];
  }

  void set(const T& value) noexcept
    requires(!IsConst)
  {
    get() = value;
  }

  void next() noexcept {
    assert(hasNext());
    index_ += step_;
  }

  reference operator*() const noexcept { return get(); }

  ArrayIterator& operator++() noexcept {
    next();
    return *this;
  }

  ArrayIterator operator++(int) noexcept {
    ArrayIterator old = *this;
    next();
    return old;
  }

 private:
  using ArrayPtr = std::conditional_t<IsConst, const Array<T>*, Array<T>*>;

  ArrayIterator(ArrayPtr array, std::ptrdiff_t index,
                std::ptrdiff_t step) noexcept
      : array_(array), index_(index), step_(step) {}

  friend class Array<T>;

  ArrayPtr array_;
  std::ptrdiff_t index_;
  std::ptrdiff_t step_;
};

#endif  // DYNAMICARRAY_INCLUDE_ARRAY_ITERATOR_HPP_
