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
    // std::intptr_t should hold any valid data_size value by definition
    , data_size_(static_cast<std::intptr_t>(data_size))
    , reserved_bits_(reserved_bits(format.options))
    , format_(format)
    {
     // can't guarantee correct functioning for more,
     // since we read at most 2 additional frames
    assert(reserved_bits_ <= 32);

    // Initialize state
    if (leftover_bits == 0) {
        int cur_bits;
        uint64_t cur_word;
        if (data_size_ > 0) {
            cur_word = data_[0] & mask(64-reserved_bits_);
            cur_bits = 64-reserved_bits_;
        }
        else {
            cur_bits = 0;
        }
        state_ = MemStreamState {
            .cur_frame = cur_word,
            .cur_bits_ = cur_bits,
            .cur_index_ = 0
        };
    }
    else {
        assert(leftover_bits <= 64);
        state_ = MemStreamState {
            .cur_frame = leftover,
            .cur_bits_ = static_cast<int>(leftover_bits),
            .cur_index_ = -1
        };
    }
}

bool MemStreamProvider::get_leftover(uint64_t* bits_out, size_t* N_bits_out) {
    *N_bits_out = bits_left(state_);
    if (*N_bits_out > 64) {
        return false;
    }
    else {
        FetchResult res = fetch(*N_bits_out, bits_out);
        return true;
    }
}

std::optional<itk::itkpix::endec::EventError> MemStreamProvider::reached_eos() {
    constexpr itk::itkpix::endec::EventError DATA_AFTER_EOS_ERR = {
        .code=itk::itkpix::endec::EventError::DATA_AFTER_EOS,
        .qcol=0,
        .qrow=0
    };
    constexpr itk::itkpix::endec::EventError NO_ZERO_COL_ERR = {
        .code=itk::itkpix::endec::EventError::NO_ZERO_CCOL,
        .qcol=0,
        .qrow=0
    };
    constexpr itk::itkpix::endec::EventError WRONG_STATE_ERR = {
        .code=itk::itkpix::endec::EventError::WRONG_STATE_ERROR,
        .qcol=0,
        .qrow=0
    };

    size_t N = state_.cur_bits_;
    bool expect_filler = is_filler_frame_en(format_.options) && N < 6;
    uint64_t out = 0;
    FetchResult res = fetch(N, &out);

    // Check first frame
    if (expect_filler) {
        // If we expect a filler frame later this frame should fetch okay
        // without EOS/EOD signal
        // If this is not the case, we are missing the ZERO_COL marker
        if (res != FetchResult::Okay) {
            return NO_ZERO_COL_ERR;
        }
    }
    else {
        // If we do not expect a filler frame we require
        // either the data or at least the stream to end now.
        if (res == FetchResult::Okay) {
            return DATA_AFTER_EOS_ERR;
        }
    }

    // Check that the remainder is actually empty
    if (out != 0) {
        // If we are in EOS state but still receive 0's that
        // should mean that us being in EOS state was wrong
        return WRONG_STATE_ERR;
    }

    // Check optional second frame
    if (expect_filler) {
        // consume another frame which should be all 0's,
        // which was padded because less than 6 bits were 0
        // in the last frame with data
        FetchResult res2 = fetch(state_.cur_bits_, &out);
        if (res2 == FetchResult::Okay) { // same as above
            return DATA_AFTER_EOS_ERR;
        }
        if (out != 0) { // same as above
            return WRONG_STATE_ERR;
        }
    }
    return {};
}


}
