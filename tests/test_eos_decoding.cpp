// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.

#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace {

using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::HitVecRecord;
using itksw::pix::endec::HitVecRecordCallback;
using itksw::pix::endec::intf::EventErrorCode;
using itksw::pix::endec::intf::Options;

// 6 hits with no EOS marker
std::vector<uint64_t> encoded_stream{0x0008ca64a6a9b5a5, 0x8eeca91ca4959252};

}  // anonymous namespace

TEST_CASE("DecCore error on expected but absent EOS", "[DecCore][EOS]") {
    Options decoding_options{};
    HitVecRecordCallback cb;
    DecCore decoder(decoding_options, cb);
    decoder.initialize();
    decoder.decode(encoded_stream);
    decoder.finalize();

    REQUIRE(cb.get_records().size() == 1);
    REQUIRE(cb.get_records().at(0).errors.size() == 1);
    REQUIRE(cb.get_records().at(0).errors.at(0).code == EventErrorCode::TRUNCATED_STREAM);
    REQUIRE(cb.get_records().at(0).hits.hits.size() == 6);
}

TEST_CASE("DecoderV2 error on EOS configuration", "[DecoderV2][EOS]") {
    Options decoding_options{};
    HitVecRecordCallback cb;
    DecoderV2 decoder(decoding_options, cb, ChipIDBehaviour::IGNORE, 0);
    decoder.initialize();
    decoder.decode(itksw::pix::defs::frames_as_bytes(encoded_stream));
    decoder.finalize();

    REQUIRE(cb.get_orphan_errors().size() == 1);
    REQUIRE(cb.get_orphan_errors().at(0).code == EventErrorCode::INVALID_SETTINGS);
    REQUIRE(cb.get_records().size() == 1);
    REQUIRE(cb.get_records().at(0).errors.size() == 0);
    REQUIRE(cb.get_records().at(0).hits.hits.size() == 6);
}
