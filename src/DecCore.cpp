#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/utils.hpp"

#include <algorithm>

namespace itksw::itkpix::endec {

DecCore::DecCore(Options opt, EventCallback& cb, bool print)
    : opt_(opt), cb_(cb), dec_stream_(opt, cb, nullptr, DecCBType::HIT, print) {
    // Check for unimplemented options
    assert(opt.en_l1id == false);
    assert(opt.en_bcid == false);
    assert(opt.en_crc == false);
    assert(opt.drop_tot == false);
    assert(opt.raw_hitmap == false);
}

void DecCore::initialize() {
    leftover_ = 0;
    leftover_bits_ = 0;
    dec_stream_.initialize();
}

void DecCore::finalize() {
    dec_stream_.finalize();
}

void DecCore::decode(uint64_t data) {
    std::vector<uint64_t> vec{data};
    std::span<uint64_t> vec_span(vec.data(), vec.size());
    decode(vec_span);
}

void DecCore::decode(const std::span<const uint8_t> buff) {
    // Just reshuffle for now, but it would be more efficient to
    // have a custom mapper for this case
    std::vector<uint64_t> frames;
    uint64_t current;
    // assert(buff.size()%8 == 0);
    if (buff.size()%8 != 0) {
        cb_.on_error(itk::itkpix::endec::EventError{
            .code = itk::itkpix::endec::EventError::TRUNCATED_STREAM,
            .qcol = 0,
            .qrow = 0
        });
    }
    for (int i = 0; i < buff.size()/8; i++) {
        // BIG TODO: check mapping, I'm going from memory
        // 4.5 6.7 0.1 2.3
        current = 0;
        uint32_t lower = 0;
        uint32_t upper = 0;
        for (int j = 0; j < 8; j ++) {
            if (j < 4) {
                upper = upper << 8;
                upper = upper | buff[i*8 + j];
            }
            else {
                lower = lower << 8;
                lower = lower | buff[i*8 + j];
            }
        }
        current = ((uint64_t) lower) << 32 | upper;
        frames.push_back(current);
    }
    decode(frames);
}

void DecCore::decode(const std::span<const uint64_t> buff64) {
    MemStreamProvider_ITkPixV2 prov(leftover_, leftover_bits_
        , reserved_bits(opt_), buff64.data(), buff64.size());
    dec_stream_.set_source(&prov);
    dec_stream_.decode_all();

    assert(prov.get_leftover(&leftover_, &leftover_bits_));
    // I think for lifetime reasons I should remove ref. to prov/mapper
    dec_stream_.set_source(nullptr);
}

static_assert(itk::itkpix::endec::concepts::DecCore<DecCore>);

// MemStreamProvider ITkPixV2

MemStreamProvider_ITkPixV2::MemStreamProvider_ITkPixV2 
    (uint64_t leftover, int leftover_bits
     , int reserved_bits
     , const uint64_t* data
     , int data_size)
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

FetchResult MemStreamProvider_ITkPixV2::fetch(int N_bits, uint64_t* out) {
    if (N_bits >= cur_bits_) {
        // Prepare first part of current word
        int shift1 = N_bits - cur_bits_;
        *out = (cur_word_ & mask(cur_bits_)) << shift1;

        // Fetch new word
        cur_index_ += 1;
        if (cur_index_ >= data_size_) {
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

bool MemStreamProvider_ITkPixV2::peek(int N_bits, uint64_t* out, bool pad) {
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

bool MemStreamProvider_ITkPixV2::get_leftover(uint64_t* bits_out, int* N_bits_out) {
    return true;
}

}
