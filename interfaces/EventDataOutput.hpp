#pragma once

namespace itk::itkpix::endec {
#include <concepts>
#include <cstdint>
template <class T>
concept EventDataOutput = requires(T a, uint16_t b) {
  { T(uint16_t{}) } -> std::same_as<T>;
  { a.add_hit(b, b, b) } -> std::same_as<void>;
};
}