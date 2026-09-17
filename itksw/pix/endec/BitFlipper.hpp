// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstdint>
#include <random>
#include <span>

#include "itksw/pix/defs/BitUtils.hpp"

namespace itksw::pix::endec {

class BitFlipper {
   public:
    BitFlipper(uint32_t seed, double bit_error_rate) : seed_(seed), rng_(seed) {
        set_ber(bit_error_rate);
    }

    void set_ber(double bit_error_rate) {
        assert(bit_error_rate < 1);
        assert(bit_error_rate >= 0);
        ber_ = bit_error_rate;

        // Draw the first flip
        draw_next();
    }

    // Draw the distance to the next bit flip according to
    // the exponential distribution, rather than
    // checking every individual bit.
    // (Since we expect bit flips to be rare this is a lot faster)
    void flip(std::span<uint64_t> frames) {
        size_t n_bits = frames.size() * 64;
        size_t bit_pos = 0;

        if (ber_ == 0.0) {
            bit_count_ += n_bits;
            return;
        }

        do {
            if (next_flip_ == 0) {
                draw_next();
            }
            bit_pos += next_flip_;
            if (bit_pos < n_bits) {
                flip_bit(frames, bit_pos);
                next_flip_ = 0;
            }
        } while (bit_pos < n_bits);

        // store overshoot for next invocation
        next_flip_ = bit_pos - n_bits;

        bit_count_ += n_bits;
    }

    size_t get_flip_count() const {
        return flip_count_;
    }

    size_t get_bit_count() const {
        return bit_count_;
    }

   private:
    void draw_next() {
        std::geometric_distribution next_flip_dist(ber_);
        next_flip_ = static_cast<size_t>(next_flip_dist(rng_));
        // std::cout << "Next flip in " << next_flip_ << "bits" << std::endl;
    }

    size_t flip_count_ = 0;
    size_t bit_count_ = 0;
    size_t next_flip_ = 0;

    double ber_ = 0.0;
    uint32_t seed_ = 0;
    std::mt19937 rng_;

    void flip_bit(std::span<uint64_t> frames, size_t bit_pos) {
        size_t bit_idx = bit_pos & 0b111111;  // 0 - 63
        size_t frame_idx = bit_pos >> 6;
        // std::cout << "Frame before: " << std::hex << frames[frame_idx] << std::endl;
        assert(frame_idx < frames.size());
        frames[frame_idx] = defs::bit_flip(frames[frame_idx], bit_idx);
        // std::cout << "Frame after: " << std::hex << frames[frame_idx] << std::endl;
        flip_count_++;
    }
};

}  // namespace itksw::pix::endec
