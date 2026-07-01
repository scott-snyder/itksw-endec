#include <cstdint>
#include <span>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/endec/DecoderV1.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)

namespace {
std::span<uint8_t> frame_as_bytes(uint64_t& frame) {
    return {
        reinterpret_cast<uint8_t*>(&frame),
        sizeof(uint64_t),
    };
}

std::vector<uint64_t> encode_hitmap(intf::Options opt, itksw::pix::defs::ChipType chip_type, uint8_t chip_id,
                                    const HitMap& hit_map) {
    Encoder encoder(opt, EncoderOptions{.chip_type = chip_type, .chip_id = chip_id});
    encoder.initialize();
    encoder.encode(0xff, hit_map);
    encoder.finalize();

    REQUIRE(encoder.get_errors().empty());
    return encoder.get_data();
}

template <typename TDecoder>
void require_frame_by_frame_continuation(intf::Options opt, itksw::pix::defs::ChipType chip_type) {
    constexpr size_t N_EVENTS = 16;
    constexpr uint8_t CHIP_ID = 0;

    std::vector<HitMap> hit_maps(N_EVENTS);
    std::vector<std::vector<uint64_t>> streams;
    streams.reserve(N_EVENTS);

    FixedProbHitGen gen(42, 0.02);
    for (auto& hit_map : hit_maps) {
        gen.apply(hit_map);
        streams.emplace_back(encode_hitmap(opt, chip_type, CHIP_ID, hit_map));
    }

    HitMapRecordCallback cb;
    cb.reserve(N_EVENTS);
    TDecoder decoder(opt, cb, ChipIDBehaviour::FILTER, CHIP_ID);
    decoder.initialize();

    for (auto& stream : streams) {
        for (uint64_t& frame : stream) {
            decoder.decode(frame_as_bytes(frame));
        }
    }

    REQUIRE(cb.get_orphan_errors().empty());
    REQUIRE(cb.get_records().size() == N_EVENTS);
    for (size_t idx = 0; idx < N_EVENTS; ++idx) {
        REQUIRE(cb.get_records().at(idx).errors.empty());
        REQUIRE(cb.get_records().at(idx).hits == hit_maps.at(idx));
    }
}

}  // namespace

TEST_CASE("Decoders resume frame-by-frame input", "[DecoderContinuation]") {
    require_frame_by_frame_continuation<DecoderV1<HitMapRecordCallback>>(
        intf::Options{.en_chip_id = true, .en_eos = true}, itksw::pix::defs::ChipType::RD53B);

    require_frame_by_frame_continuation<DecoderV2<HitMapRecordCallback>>(
        intf::Options{.en_chip_id = true, .en_eos = false}, itksw::pix::defs::ChipType::RD53C);
}