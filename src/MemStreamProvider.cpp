#include "itkpix-endec/MemStreamProvider.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {

MemStreamProvider::MemStreamProvider 
    (uint64_t leftover
     , size_t leftover_bits
     , const uint64_t* data
     , size_t data_size
     , DataFormat format
     )
    : data_(data)
    , data_size_(data_size)
    , reserved_bits_(reserved_bits(format.options))
    , format_(format)
    {
    if (leftover_bits == 0) {
        if (data_size_ > 0) {
            cur_word_ = data_[0] & mask(64-reserved_bits_);
            cur_bits_ = 64-reserved_bits_;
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

bool MemStreamProvider::get_leftover(uint64_t* bits_out, size_t* N_bits_out) const {
    if (cur_index_ == data_size_ - 1) {
        *N_bits_out = cur_bits_;
        *bits_out = cur_word_ & mask(cur_bits_);
        return true;
    }
    else {
        return false;
    }
}

std::optional<itk::itkpix::endec::EventError> MemStreamProvider::reached_eos() {
    constexpr itk::itkpix::endec::EventError DATA_AFTER_EOS_ERR = {
        .code=itk::itkpix::endec::EventError::DATA_AFTER_EOS,
        .qcol=0,
        .qrow=0
    };

    size_t N = cur_bits_;
    uint64_t out = 0;
    FetchResult res = fetch(N, &out);
    if (out != 0) {
        return DATA_AFTER_EOS_ERR;
    }
    else {
        if (is_filler_frame_en(format_.options) && N < 6) {
            // consume another frame which should be all 0's,
            // which was padded because less than 6 bits were 0
            // in the last frame with data
            FetchResult res2 = fetch(cur_bits_, &out);
            if (out != 0) {
                return DATA_AFTER_EOS_ERR;return DATA_AFTER_EOS_ERR;
            }
        }
        return {};
    }
}


}
