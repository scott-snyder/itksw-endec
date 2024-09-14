#pragma once

#include <cstdint>
#include <random>

#include "interfaces/ItkChip.hpp"
#include "interfaces/Hit.hpp"
#include "interfaces/EventDataOutput.hpp"
using Hit = itk::data::Hit;
namespace itkpix::endec {
namespace detail {
template <typename Frontend = itkpix::frontend::ItkChip>
class HitMapGenerator {
 public:
  HitMapGenerator(float occupancy, uint32_t seed)
      : seed_(seed), occupancy_(static_cast<int>(occupancy * 1000000)) {
    generator_.seed(seed_);
  }

  template <typename... DataOutputs>
    requires(itkpix::concepts::DecoderOutput<DataOutputs, Hit> && ...)
  void generate(DataOutputs&... outputs) {
    Frontend::iterate_by_q_core([this, &outputs...](uint16_t col, uint16_t row) {
      auto hit_prob = hitProb_(generator_);
      if (hit_prob < occupancy_) {
        auto tot = totProb_(generator_);
        (outputs.add_hit({col, row, tot}), ...);
      }
    });
  }

 private:
  uint32_t seed_{};
  int occupancy_;
  std::mt19937 generator_{seed_};
  std::uniform_int_distribution<uint32_t> hitProb_{0, 1000000};
  std::uniform_int_distribution<uint8_t> totProb_{1, 15};
};
}
using HitMapGenerator = detail::HitMapGenerator<>;
}
