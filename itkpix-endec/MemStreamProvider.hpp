
#pragma once

#include <cstdint>
#include <tuple>

#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/DecStream.hpp"

namespace itksw::itkpix::endec {

class MemStreamProvider {
public:
    MemStreamProvider
        (uint64_t leftover, size_t leftover_bits
         , size_t reserved_bits, const uint64_t* data, size_t data_size);

    inline FetchResult fetch(size_t N_bits, uint64_t* out) {
        if (N_bits >= cur_bits_) {
            // Prepare first part of current word
            size_t shift1 = N_bits - cur_bits_;
            *out = (cur_word_ & mask(cur_bits_)) << shift1;

            // Fetch new word
            cur_index_ += 1;
            if (cur_index_ >= data_size_) {
                cur_index_ -= 1; // revert cur_index_ increment above
                return FetchResult::EndOfData;
            }
            cur_word_ = data_[cur_index_] & mask(64-reserved_bits_);
            assert(64-(int)reserved_bits_ >= 0); // check underflow
            cur_bits_ = 64-reserved_bits_;

            // Second part (shift1 bits) of the output from new word
            assert(64-(int)reserved_bits_-(int)shift1 >= 0);
            size_t diff2 = 64-reserved_bits_-shift1;
            uint64_t part2 = (cur_word_ >> diff2) & mask(shift1);
            assert(cur_bits_ >= shift1); // check underflow
            cur_bits_ -= shift1;
            *out = *out | part2;
            return FetchResult::Okay;
        }
        else { // N_bits <= cur_bits_;
            size_t diff = cur_bits_ - N_bits;
            *out = (cur_word_ >> diff) & mask(N_bits);
            cur_bits_ -= N_bits;
            return FetchResult::Okay;
        }
    }

    inline bool peek(size_t N_bits, uint64_t* out, bool pad=false) {
        if (N_bits > cur_bits_) {
            // Prepare first part of current word
            size_t shift1 = N_bits - cur_bits_;
            *out = cur_word_ << shift1;

            // Peek new word
            size_t temp_index = cur_index_ + 1;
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
            assert(64-(int)reserved_bits_-(int)shift1 >= 0);
            size_t diff2 = 64-reserved_bits_-shift1;
            uint64_t part2 = (temp_word >> diff2) & mask(shift1);
            *out = *out | part2;
            return true;
        }
        else { // N_bits <= cur_bits_;
            size_t diff = cur_bits_ - N_bits;
            *out = (cur_word_ >> diff) & mask(N_bits);
            return true;
        }    
    }

    bool get_leftover(uint64_t* bits_out, size_t* N_bits_out);
private:
    uint64_t cur_word_; // Without header
    size_t cur_bits_; // Number of valid bits within cur_word_, from LSB
    size_t cur_index_;
    size_t reserved_bits_; // Number of bits of the header, from MSB
    const uint64_t* data_;
    size_t data_size_;
};

}
