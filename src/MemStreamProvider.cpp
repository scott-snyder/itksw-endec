#include "itkpix-endec/MemStreamProvider.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {

MemStreamProvider::MemStreamProvider 
    (uint64_t leftover, size_t leftover_bits
     , size_t reserved_bits
     , const uint64_t* data
     , size_t data_size)
    : data_(data), data_size_(data_size), reserved_bits_(reserved_bits) {
    if (leftover_bits == 0) {
        if (data_size_ > 0) {
            cur_word_ = data_[0] & mask(64-reserved_bits);
            cur_bits_ = 64-reserved_bits;
        }
        else {
            cur_bits_ = 0;
        }
        cur_index_ = 0;
    }
    else {
        cur_word_ = leftover;
        cur_bits_ = leftover_bits;
        cur_index_ = -1;
    }
}

bool MemStreamProvider::get_leftover(uint64_t* bits_out, size_t* N_bits_out) {
    if (cur_index_ == data_size_ - 1) {
        *N_bits_out = cur_bits_;
        *bits_out = cur_word_ & mask(cur_bits_);
        return true;
    }
    else {
        return false;
    }
}

}
