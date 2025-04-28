
#pragma once

#include <cstdint>
#include <tuple>

#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/DecStream.hpp"

namespace itksw::itkpix::endec {

class MemStreamProvider {
public:
    MemStreamProvider
        (uint64_t leftover, int leftover_bits
         , int reserved_bits, const uint64_t* data, int data_size);

    inline FetchResult fetch(int N_bits, uint64_t* out) {
        if (N_bits >= cur_bits_) {
            // Prepare first part of current word
            int shift1 = N_bits - cur_bits_;
            *out = (cur_word_ & mask(cur_bits_)) << shift1;

            // Fetch new word
            cur_index_ += 1;
            if (cur_index_ >= data_size_) {
                cur_index_ -= 1;
                return FetchResult::EndOfData;
            }
            cur_word_ = data_[cur_index_] & mask(64-reserved_bits_);
            cur_bits_ = 64-reserved_bits_;

            // Second part (shift1 bits) of the output from new word
            int diff2 = 64-reserved_bits_-shift1;
            uint64_t part2 = (cur_word_ >> diff2) & mask(shift1);
            cur_bits_ -= shift1;
            *out = *out | part2;
            return FetchResult::Okay;
        }
        else { // N_bits <= cur_bits_;
            int diff = cur_bits_ - N_bits;
            *out = (cur_word_ >> diff) & mask(N_bits);
            cur_bits_ -= N_bits;
            return FetchResult::Okay;
        }
    }

    inline bool peek(int N_bits, uint64_t* out, bool pad=false) {
        if (N_bits > cur_bits_) {
            // Prepare first part of current word
            int shift1 = N_bits - cur_bits_;
            *out = cur_word_ << shift1;

            // Peek new word
            int temp_index = cur_index_ + 1;
            if (temp_index >= data_size_) {
                if (pad) {
                    return true;
                }
                else {
                    return false;
                }
            }
            uint64_t temp_word = data_[temp_index] & mask(64-reserved_bits_);

            // Second part (shift1 bits) of the output from new word
            int diff2 = 64-reserved_bits_-shift1;
            uint64_t part2 = (temp_word >> diff2) & mask(shift1);
            *out = *out | part2;
            return true;
        }
        else { // N_bits <= cur_bits_;
            int diff = cur_bits_ - N_bits;
            *out = (cur_word_ >> diff) & mask(N_bits);
            return true;
        }    
    }

    bool get_leftover(uint64_t* bits_out, int* N_bits_out);
private:
    uint64_t cur_word_; // Without header
    int cur_bits_;
    int cur_index_;
    int reserved_bits_;
    const uint64_t* data_;
    int data_size_;
};

}
