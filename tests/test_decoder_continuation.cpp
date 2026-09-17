// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/DecodeBuffer.hpp"
#include "itksw/pix/endec/DecoderV1.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace {

using itksw::pix::defs::frame_as_bytes;
using itksw::pix::defs::frames_as_bytes;
using itksw::pix::ds::FixedProbHitGen;
using itksw::pix::ds::HitMap;
using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecoderV1;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HitMapRecordCallback;
using itksw::pix::endec::MemStreamContext;
using itksw::pix::endec::MemStreamState;
using itksw::pix::endec::TokenType;
using itksw::pix::endec::intf::Options;

struct DebugCaptureData {
    std::vector<size_t> context_sizes;
    std::vector<size_t> frame_sizes;
    std::vector<MemStreamState> token_positions;
};

struct DebugCapture {
    std::shared_ptr<DebugCaptureData> data = std::make_shared<DebugCaptureData>();

    void on_decode_begin(MemStreamContext context) {
        data->context_sizes.push_back(context.data.size());
        data->frame_sizes.push_back(context.frame_size);
    }

    void on_decode_end() {
    }

    void on_token(uint64_t, size_t, TokenType, MemStreamState position) {
        data->token_positions.push_back(position);
    }
};

std::vector<uint64_t> encode_hitmap(Options opt, itksw::pix::defs::ChipType chip_type, uint8_t chip_id,
                                    const HitMap& hit_map) {
    Encoder encoder(opt, EncoderOptions{.chip_type = chip_type, .chip_id = chip_id});
    encoder.initialize();
    encoder.encode(0xff, hit_map);
    encoder.finalize();

    REQUIRE(encoder.get_errors().empty());
    return encoder.get_data();
}

template <typename TDecoder>
void require_frame_by_frame_continuation(Options opt, itksw::pix::defs::ChipType chip_type) {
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

template <typename TDecoder>
void require_debug_context(Options opt, itksw::pix::defs::ChipType chip_type) {
    constexpr uint8_t CHIP_ID = 0;

    HitMap hit_map;
    FixedProbHitGen gen(42, 0.02);
    gen.apply(hit_map);
    std::vector<uint64_t> stream = encode_hitmap(opt, chip_type, CHIP_ID, hit_map);

    HitMapRecordCallback cb;
    DebugCapture debug_cb;
    TDecoder decoder(opt, cb, ChipIDBehaviour::FILTER, CHIP_ID, debug_cb);
    decoder.initialize();
    decoder.decode(frames_as_bytes(stream));
    decoder.finalize();

    auto frame_size = static_cast<size_t>(64 - reserved_bits(opt));
    REQUIRE(!debug_cb.data->context_sizes.empty());
    REQUIRE(debug_cb.data->context_sizes.front() == stream.size());
    REQUIRE(debug_cb.data->frame_sizes.front() == frame_size);
    REQUIRE(!debug_cb.data->token_positions.empty());
    REQUIRE(debug_cb.data->token_positions.front().index < stream.size());
    REQUIRE(debug_cb.data->token_positions.front().bit <= frame_size);
}

}  // namespace

TEST_CASE("Decoders resume frame-by-frame input", "[DecoderContinuation]") {
    require_frame_by_frame_continuation<DecoderV1<HitMapRecordCallback>>(Options{.en_chip_id = true, .en_eos = true},
                                                                         itksw::pix::defs::ChipType::RD53B);

    require_frame_by_frame_continuation<DecoderV2<HitMapRecordCallback>>(Options{.en_chip_id = true, .en_eos = false},
                                                                         itksw::pix::defs::ChipType::RD53C);
}

TEST_CASE("Decoders pass debug context and token positions", "[DecoderContinuation]") {
    require_debug_context<DecoderV1<HitMapRecordCallback, DebugCapture>>(Options{.en_chip_id = true, .en_eos = true},
                                                                         itksw::pix::defs::ChipType::RD53B);

    require_debug_context<DecoderV2<HitMapRecordCallback, DebugCapture>>(Options{.en_chip_id = true, .en_eos = false},
                                                                         itksw::pix::defs::ChipType::RD53C);
}
