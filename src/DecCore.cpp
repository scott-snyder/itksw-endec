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
    MemStreamProvider prov(leftover_, leftover_bits_
        , reserved_bits(opt_), buff64.data(), buff64.size());
    dec_stream_.set_source(&prov);
    dec_stream_.decode_all();

    assert(prov.get_leftover(&leftover_, &leftover_bits_));
    // I think for lifetime reasons I should remove ref. to prov/mapper
    dec_stream_.set_source(nullptr);
}

static_assert(itk::itkpix::endec::concepts::DecCore<DecCore>);

}
