#pragma once

#include <cstdint>
#include <cassert>
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/DecStreamDefs.hpp"
#include "itkpix-endec/DataFormat.hpp"

namespace itksw::itkpix::endec {

struct MemStreamState {
    uint64_t cur_frame;
    // Number of valid bits within cur_frame, from LSB
    // A read may leave this at 0, in which case a new read must fetch
    // the next word at the beginning.
    int cur_bits_; // int so that we can compare cur_bits_ - X <= 0 without having to worry about underflow
    // cur_index_ can be -1, signalling we are still reading leftover
    // from a previous decoding run.
    std::intptr_t cur_index_;
};

class MemStreamProvider {
public:
    MemStreamProvider
        (uint64_t leftover
         , size_t leftover_bits
         , const uint64_t* data
         , size_t data_size
         , DataFormat format
         );

    inline FetchResult fetch(size_t N_bits, uint64_t* out) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;
        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res == FetchResult::Okay) {
            state_ = copy_state;
        }
        return res;
    }

    inline bool peek(size_t N_bits, uint64_t* out, bool pad=false) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;

        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res != FetchResult::Okay) {
            if (pad) {
                // We have some unread bits, need to shift by that amount
                *out = *out << N_bits_int;
                return true;
            }
            else {
                return false;
            }
        }
        else {
            return true;
        }
    }

    std::optional<itk::itkpix::endec::EventError> reached_eos();

    bool get_leftover(uint64_t* bits_out, size_t* N_bits_out);
private:
    inline size_t bits_left(const MemStreamState& state) const {
        assert(state.cur_index_ < data_size_);
        return state.cur_bits_ + (data_size_ - 1 - state.cur_index_) * (64 - reserved_bits_);
    }
    
    // Reads N_bits_ref bits from the stream into out.
    // The FetchResult after reading is returned.
    // The referenced state is modified.
    // In case of an early return N_bits_ref contains the number
    // of bits which were not read.
    // In case of a successful read, it is 0.
    inline FetchResult read
        (MemStreamState* state_ref, int* N_bits_ref, uint64_t* out) {

        assert(*N_bits_ref <= 64); // Can't output more on uint64_t out

        // Now build the output without further checks
        *out = 0;
        do {
            // check if we need to get a new fram
            if (state_ref->cur_bits_ == 0) {
                // End of stream signalled in current frame for RD53C
                if (format_.chip_type == ChipType::RD53C
                    && bit_extract(state_ref->cur_frame, 63, 63) == 1) {
                    return FetchResult::EndOfStream;
                }

                if (state_ref->cur_index_ + 1 >= data_size_) {
                    return FetchResult::EndOfData;
                }
                
                // Fetch new word
                state_ref->cur_index_ += 1;
                state_ref->cur_bits_ = 64 - reserved_bits_;
                assert(state_ref->cur_index_ < data_size_);
                state_ref->cur_frame = data_[state_ref->cur_index_];

                if (format_.chip_type == ChipType::RD53B
                    && bit_extract(state_ref->cur_frame, 63, 63) == 1) {
                    return FetchResult::EndOfStream;
                }
            }

            int bits_to_read = std::min(*N_bits_ref, state_ref->cur_bits_);
            int top_bit = state_ref->cur_bits_ - 1; // e.g cur_bits_ = 4, N=4 -> 3 downto 0
            int bot_bit = state_ref->cur_bits_ - bits_to_read;
            uint64_t data_from_cur_frame = bit_extract(state_ref->cur_frame, top_bit, bot_bit);
            *out = (*out << bits_to_read) | data_from_cur_frame;
            *N_bits_ref -= bits_to_read;
            state_ref->cur_bits_ -= bits_to_read;
        } while (*N_bits_ref > 0);

        return FetchResult::Okay;
    }

    MemStreamState state_;

    // Number of bits of the header, from MSB
    // In most cases either 1 or 3.
    const int reserved_bits_; 
    const uint64_t* data_;
    const std::intptr_t data_size_; // signed, otherwise comparing to cur_index_ is messy

    // Format determines behaviour
    const DataFormat format_;
};

}
