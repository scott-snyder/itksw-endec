#pragma once

#include <concepts>

namespace itk::itkpix::endec::codec {
template <class T>
concept HitData = requires(T hit) {
  { hit.col } -> std::same_as<uint16_t &>;
  { hit.row } -> std::same_as<uint16_t &>;
  { hit.tot } -> std::same_as<uint16_t &>;
};

template <typename T, typename HitType>
concept DecoderOutput = requires(T a, uint16_t tag, HitType hit, HitType *data, size_t n)
{
  requires HitData<HitType>;
  { a.start_event(tag) } -> std::same_as<void>;
  { a.end_event() } -> std::same_as<void>;
  { a.add_hit(hit) }-> std::same_as<void>;
  { a.add_hits(data, n) }-> std::same_as<void>;
};
}
