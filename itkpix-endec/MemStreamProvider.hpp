
#pragma once

#include <cstdint>
#include <cassert>
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/DecStreamDefs.hpp"
#include "itkpix-endec/DataFormat.hpp"

namespace itksw::itkpix::endec {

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
        auto fetch_next_word = [&] () {
            // Fetch new word
            cur_index_ += 1;
            assert(64-(int)reserved_bits_ >= 0); // check underflow
            cur_bits_ = 64-reserved_bits_;
            cur_word_ = data_[cur_index_] & mask(64-reserved_bits_);
        };
        
        if (cur_index_ >= data_size_) {
            return FetchResult::EndOfData;
        }

        if (N_bits > cur_bits_) { // need to wrap to next frame
            // Before we do anything, we should check if we even
            // have enough data left in next frame
            // Edge case: we exactly ask for the remaining number of bits
            // in which case we can return the data.
            if (cur_index_+1 >= data_size_) {
                return FetchResult::EndOfData;
            }
            // Then, we should check whether we cross an EOS marker
            if (format_.chip_type == ChipType::RD53B) { // NS
                if (cur_index_ + 1 < data_size_
                    && bit_extract(data_[cur_index_ + 1], 63, 63) == 1) {
                    return FetchResult::EndOfStream;
                }
            }
            else { // ES
                if (bit_extract(data_[cur_index_], 63, 63) == 1) {
                    return FetchResult::EndOfStream;
                }
            }
            
            // Prepare first part of current word
            size_t shift1 = N_bits - cur_bits_;
            *out = (cur_word_ & mask(cur_bits_)) << shift1;

            // Fetch new word
            fetch_next_word();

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
            if (cur_bits_ == 0) {
                fetch_next_word();
            }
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
                return pad;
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

    std::optional<itk::itkpix::endec::EventError> reached_eos();

    bool get_leftover(uint64_t* bits_out, size_t* N_bits_out) const;
private:
    uint64_t cur_word_; // Without header
    size_t cur_bits_; // Number of valid bits within cur_word_, from LSB

    // cur_index_ can be -1, signalling we are still reading leftover
    // from a previous decoding run.
    int cur_index_;
    size_t reserved_bits_; // Number of bits of the header, from MSB
    const uint64_t* data_;
    int data_size_; // also int, otherwise comparing to cur_index_ is messy
    DataFormat format_;
};

}
