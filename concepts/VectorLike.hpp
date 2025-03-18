#pragma once

#include <concepts>
#include <ranges>

namespace itk::itkpix::endec::codec {
template <typename T, typename ValueType>
concept VectorLike =
    std::ranges::range<T> && std::ranges::contiguous_range<T> && requires(T t, ValueType value, size_t i) {
      { t.push_back(value) } -> std::same_as<void>;
      { t[i] } -> std::same_as<ValueType&>;
      { t.size() } -> std::same_as<size_t>;
      { t.reserve(i) } -> std::same_as<void>;
      { t.capacity() } -> std::same_as<size_t>;
      { t.clear() } -> std::same_as<void>;
    };
}
