#include "itkpix-endec/DecCore.hpp"

#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/DataFormat.hpp"

#include <algorithm>

namespace itksw::itkpix::endec {

template <itk::itkpix::endec::concepts::EventCallback TCallback>
DecCore<TCallback>::DecCore(DataFormat fmt, TCallback& cb, TokenOutput* token_out)
    : fmt_(fmt), cb_(cb), dec_stream_(fmt.options, cb, nullptr, DecCBType::HIT, token_out) {
    // Check for unimplemented options
    // assert(fmt.includes_tag == true);
    assert(fmt.options.en_l1id == false);
    assert(fmt.options.en_bcid == false);
    assert(fmt.options.en_crc == false);
    assert(fmt.options.drop_tot == false);
    assert(fmt.options.raw_hitmap == false);
}

// "Legacy" constructor needed to fulfill interface implementation
template <itk::itkpix::endec::concepts::EventCallback TCallback>
DecCore<TCallback>::DecCore
    (Options opt
    , TCallback& cb
    , TokenOutput* token_out
    , ChipType chip_type
    )
    : fmt_(DataFormat{.chip_type=chip_type, .options=opt, .includes_tag=true})
    , cb_(cb)
    , dec_stream_(opt, cb, nullptr, DecCBType::HIT, token_out) {
    assert(opt.en_l1id == false);
    assert(opt.en_bcid == false);
    assert(opt.en_crc == false);
    assert(opt.drop_tot == false);
    assert(opt.raw_hitmap == false);
}

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void DecCore<TCallback>::initialize() {
    leftover_ = 0;
    leftover_bits_ = 0;
    dec_stream_.initialize();
}

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void DecCore<TCallback>::finalize() {
    dec_stream_.finalize();
}

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void DecCore<TCallback>::decode(uint64_t data) {
    std::vector<uint64_t> vec{data};
    std::span<uint64_t> vec_span(vec.data(), vec.size());
    decode(vec_span);
}

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void DecCore<TCallback>::decode(const std::span<const uint8_t> buff) {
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
    for (size_t i = 0; i < buff.size()/8; i++) {
        // BIG TODO: check mapping, I'm going from memory
        // 4.5 6.7 0.1 2.3
        current = 0;
        uint32_t lower = 0;
        uint32_t upper = 0;
        for (size_t j = 0; j < 8; j ++) {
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

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void DecCore<TCallback>::decode(const std::span<const uint64_t> buff64) {
    MemStreamProvider prov
        ( buff64.data()
        , buff64.size()
        , static_cast<size_t>(64 - reserved_bits(fmt_.options))
        );
    dec_stream_.set_source(&prov);
    // dec_stream_.decode_full_stream();
    dec_stream_.decode_all();

    // assert(prov.get_leftover(&leftover_, &leftover_bits_));
    // I think for lifetime reasons I should remove ref. to prov/mapper
    dec_stream_.set_source(nullptr);
}

static_assert(itk::itkpix::endec::concepts::DecCore
    <DecCore<itk::itkpix::endec::intf::EventCallback>>);

}
