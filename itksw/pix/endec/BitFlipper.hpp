#pragma once

#include <cstdint>
#include <cassert>
#include <random>

#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitMapView.hpp"
#include "itksw/pix/endec/utils.hpp"

namespace itksw::pix::endec {

class BitFlipper {
private:
  void flip_bit(std::span<uint64_t> frames, uint64_t bit_pos) {
    int bit_idx = bit_pos & 0b111111; // 0 - 63
    uint64_t frame_idx = bit_pos >> 6;
    // std::cout << "Frame before: " << std::hex << frames[frame_idx] << std::endl;
    assert(frame_idx < frames.size());
    frames[frame_idx] = bit_flip(frames[frame_idx], bit_idx);
    // std::cout << "Frame after: " << std::hex << frames[frame_idx] << std::endl;
    flip_count_ ++;
  }

public:
  BitFlipper(uint32_t seed, double bit_error_rate)
    : seed_(seed), rng_(seed) {
    set_ber(bit_error_rate);
  }

  void set_ber(double bit_error_rate) {
    ber_ = bit_error_rate;

    // Draw the first flip
    std::exponential_distribution next_flip_dist(ber_);
    next_flip_ = static_cast<uint64_t>(next_flip_dist(rng_));
    // std::cout << "Next flip in " << next_flip_ << "bits" << std::endl;
  }

  // Draw the distance to the next bit flip according to
  // the exponential distribution, rather than
  // checking every individual bit.
  // (Since we expect bit flips to be rare this is a lot faster)
  void flip(std::span<uint64_t> frames) {
    uint64_t N_bits = frames.size() * 64;
    uint64_t bit_pos = 0;

    do {
      if (next_flip_ == 0) {
        std::exponential_distribution next_flip_dist(ber_);
        next_flip_ = static_cast<uint64_t>(next_flip_dist(rng_));
        // std::cout << "Next flip in " << next_flip_ << "bits" << std::endl;
      }
      bit_pos += next_flip_;
      if (bit_pos < N_bits) {
        flip_bit(frames, bit_pos);
        next_flip_ = 0;
      }
    } while (bit_pos < N_bits);

    // store overshoot for next invocation
    next_flip_ = bit_pos - N_bits;
    
    bit_count_ += N_bits;
  }

  uint64_t get_flip_count() {
    return flip_count_;
  }

  uint64_t get_bit_count() {
    return bit_count_;
  }
  
private:
  uint64_t flip_count_ = 0;
  uint64_t bit_count_ = 0;
  uint64_t next_flip_ = 0;
  
  double ber_;
  uint32_t seed_;
  std::mt19937 rng_;
};

}
