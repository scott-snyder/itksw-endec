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
          data_size_(data_size),
          frame_size_(frame_size) {
        assert(frame_size > 1 && frame_size <= 64);
    }

    inline MemStreamState get_position() const {
        return state_;
    }

    inline void set_position(MemStreamState state) {
        assert(state.index <= data_size_);
        assert(state.bit <= frame_size_);
        state_ = state;
    }

    inline bool fetch(size_t N_bits, uint64_t* out) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;
        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res == FetchResult::Okay) {
            state_ = copy_state;
        }
        return res == FetchResult::Okay;
    }

    inline bool peek(size_t N_bits, uint64_t* out, bool pad = false) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;

        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res != FetchResult::Okay) {
            if (pad) {
                *out = *out << N_bits_int;
                return true;
            }
            return false;
        }
        return true;
    }

    inline std::optional<intf::EventErrorCode> reached_eos() {
        if (defs::bit_extract(data_[state_.index], state_.bit, 0) != 0) {
            return intf::EventErrorCode::DATA_AFTER_EOS;
        }
        for (size_t idx = state_.index + 1; idx < data_size_; idx++) {
            if (defs::read_header(data_[idx]) == 1) {
                break;
            }
            if (defs::bit_extract(data_[idx], frame_size_ - 1, 0) != 0) {
                return intf::EventErrorCode::DATA_AFTER_EOS;
            }
        }
        return {};
    }

   private:
    inline FetchResult read(MemStreamState* state_ref, int* N_bits_ref, uint64_t* out) {
        assert(*N_bits_ref <= 64);

        *out = 0;
        while (*N_bits_ref > 0) {
            if (state_ref->bit == 0) {
                if (state_ref->index + 1 >= data_size_) {
                    return FetchResult::EndOfData;
                }

                state_ref->index += 1;
                state_ref->bit = frame_size_;
            }

            int bits_to_read = std::min(*N_bits_ref, static_cast<int>(state_ref->bit));
            int top_bit = static_cast<int>(state_ref->bit) - 1;
            int bot_bit = static_cast<int>(state_ref->bit) - bits_to_read;
            uint64_t data_from_cur_frame = defs::bit_extract(data_[state_ref->index], top_bit, bot_bit);
            *out = (*out << bits_to_read) | data_from_cur_frame;
            *N_bits_ref -= bits_to_read;
            state_ref->bit -= bits_to_read;
        }

        return FetchResult::Okay;
    }

    MemStreamState state_;
    const uint64_t* data_;
    const size_t data_size_;
    const size_t frame_size_;
};

}  // namespace itksw::pix::endec
