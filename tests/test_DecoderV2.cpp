// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <cstdint>
#include <span>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace {

using itksw::pix::ds::HitMap;
using itksw::pix::ds::HitVec;
using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HitMapRecordCallback;
using itksw::pix::endec::intf::EventErrorCode;
using itksw::pix::endec::intf::Options;

std::vector<uint64_t> encode_hits(Options opt, uint8_t chip_id, const HitVec& hits) {
    Encoder encoder(opt, EncoderOptions{.chip_id = chip_id});
    encoder.initialize();
    encoder.encode(0x42, hits);
    encoder.finalize();

    REQUIRE(encoder.get_errors().empty());
    return encoder.get_data();
}

void require_decoder_v2_roundtrip(ChipIDBehaviour behaviour, bool reorder) {
    Options opt{.en_chip_id = true, .en_eos = false};
    uint8_t encoded_chip_id = 2;
    uint8_t decoder_chip_id = behaviour == ChipIDBehaviour::IGNORE ? 1 : encoded_chip_id;
    HitVec hits = {
        {13, 9, 1}, {36, 71, 4}, {144, 128, 7}, {257, 319, 3}, {385, 381, 12},
    };
    HitMap expected(hits);
    std::vector<uint64_t> frames = encode_hits(opt, encoded_chip_id, hits);
    auto bytes = itksw::pix::defs::frames_as_bytes(frames);
    if (reorder) {
        itksw::pix::defs::reorder_felix_frame_bytes(bytes);
    }

    HitMapRecordCallback cb;
    DecoderV2 decoder(opt, cb, behaviour, decoder_chip_id);
    decoder.initialize();
    if (reorder) {
        decoder.decode_reorder(bytes);
    } else {
        decoder.decode(bytes);
    }
    decoder.finalize();

    REQUIRE(cb.get_orphan_errors().empty());
    REQUIRE(cb.get_records().size() == 1);
    REQUIRE(cb.get_records().at(0).errors.empty());
    REQUIRE(cb.get_records().at(0).tag == 0x42);
    REQUIRE(cb.get_records().at(0).hits == expected);
}

}  // namespace

TEST_CASE("DecoderV2 roundtrip supports chip ID modes and FELIX reordering", "[DecoderV2]") {
    for (ChipIDBehaviour behaviour : {
             ChipIDBehaviour::IGNORE,
             ChipIDBehaviour::CHECK,
             ChipIDBehaviour::FILTER,
         }) {
        require_decoder_v2_roundtrip(behaviour, false);
        require_decoder_v2_roundtrip(behaviour, true);
    }
}

TEST_CASE("DecoderV2 rejects EOS option", "[DecoderV2]") {
    Options opt{.en_eos = true};
    HitMapRecordCallback cb;

    DecoderV2 decoder(opt, cb, ChipIDBehaviour::IGNORE, 0);

    REQUIRE(cb.get_orphan_errors().size() == 1);
    REQUIRE(cb.get_orphan_errors().at(0).code == EventErrorCode::INVALID_SETTINGS);
}
