// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>

#include "itksw/pix/defs/BitUtils.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

/**
 * @brief An input to DecStream that reads variable-length bit tokens from already-filtered frames.
 */
class MemStreamProvider2 {
   public:
    MemStreamProvider2(const uint64_t* data, size_t data_size, size_t frame_size)
        : state_(MemStreamState{.index = 0, .bit = frame_size}),
          data_(data),
          DATA_SIZE(data_size),
          FRAME_SIZE(frame_size) {
        assert(frame_size > 1 && frame_size <= 64);
    }

    MemStreamState get_position() const {
        return state_;
    }

    MemStreamContext get_context() const {
        return MemStreamContext{.data = std::span<const uint64_t>(data_, DATA_SIZE), .frame_size = FRAME_SIZE};
    }

    void set_position(MemStreamState state) {
        assert(state.index <= DATA_SIZE);
        assert(state.bit <= FRAME_SIZE);
        state_ = state;
    }

    bool fetch(size_t n_bits, uint64_t* out) {
        assert(n_bits <= 64);
        int n_bits_int = static_cast<int>(n_bits);
        MemStreamState copy_state = state_;
        FetchResult res = read(&copy_state, &n_bits_int, out);
        if (res == FetchResult::OKAY) {
            state_ = copy_state;
        }
        return res == FetchResult::OKAY;
    }

    bool skip(size_t n_bits) {
        // Fast-forward the read cursor without extracting bits. Since this provider walks a
        // straight run of already-filtered frames, the position advances arithmetically.
        if (n_bits <= state_.bit) {
            state_.bit -= n_bits;
            return true;
        }
        size_t n = n_bits - state_.bit;
        size_t full_frames = n / FRAME_SIZE;
        size_t remaining = n % FRAME_SIZE;
        if (state_.index + 1 + full_frames >= DATA_SIZE) {
            return false;
        }
        state_.index += 1 + full_frames;
        state_.bit = FRAME_SIZE - remaining;
        return true;
    }

    bool peek(size_t n_bits, uint64_t* out, bool pad = false) {
        assert(n_bits <= 64);
        int n_bits_int = static_cast<int>(n_bits);
        MemStreamState copy_state = state_;

        FetchResult res = read(&copy_state, &n_bits_int, out);
        if (res != FetchResult::OKAY) {
            if (pad) {
                *out = *out << n_bits_int;
                return true;
            }
            return false;
        }
        return true;
    }

    std::optional<intf::EventErrorCode> reached_eos() {
        if (defs::bit_extract(data_[state_.index], state_.bit, 0) != 0) {
            return intf::EventErrorCode::DATA_AFTER_EOS;
        }
        for (size_t idx = state_.index + 1; idx < DATA_SIZE; idx++) {
            if (defs::read_header(data_[idx]) == 1) {
                break;
            }
            if (defs::bit_extract(data_[idx], FRAME_SIZE - 1, 0) != 0) {
                return intf::EventErrorCode::DATA_AFTER_EOS;
            }
        }
        return {};
    }

   private:
    FetchResult read(MemStreamState* state_ref, int* n_bits_ref, uint64_t* out) {
        assert(*n_bits_ref <= 64);

        *out = 0;
        while (*n_bits_ref > 0) {
            if (state_ref->bit == 0) {
                if (state_ref->index + 1 >= DATA_SIZE) {
                    return FetchResult::END_OF_DATA;
                }

                state_ref->index += 1;
                state_ref->bit = FRAME_SIZE;
            }

            int bits_to_read = std::min(*n_bits_ref, static_cast<int>(state_ref->bit));
            int top_bit = static_cast<int>(state_ref->bit) - 1;
            int bot_bit = static_cast<int>(state_ref->bit) - bits_to_read;
            uint64_t data_from_cur_frame = defs::bit_extract(data_[state_ref->index], top_bit, bot_bit);
            *out = (*out << bits_to_read) | data_from_cur_frame;
            *n_bits_ref -= bits_to_read;
            state_ref->bit -= bits_to_read;
        }

        return FetchResult::OKAY;
    }

    MemStreamState state_;
    const uint64_t* data_;
    const size_t DATA_SIZE;
    const size_t FRAME_SIZE;
};

}  // namespace itksw::pix::endec
