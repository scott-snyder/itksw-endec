// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace {

using itksw::pix::defs::ChipType;
using itksw::pix::defs::ItkChip;
using itksw::pix::ds::Hit;
using itksw::pix::ds::HitMap;
using itksw::pix::ds::HitVec;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HitMapRecordCallback;
using itksw::pix::endec::intf::Options;

bool test_encode_decode(const std::vector<Hit>& event) {
    HitMap hitmap(HitVec{event});
    // print_hmap(hitmap);
    // std::cout << "Prev hits " << hitmap.hits() << std::endl;
    Encoder encoder(Options{}, EncoderOptions{});
    encoder.initialize();
    encoder.encode(0, event);
    encoder.finalize();

    // defs::print_buffer(encoder.get_data());

    HitMapRecordCallback cb;
    DecCore dec_core(Options{}, cb);
    dec_core.initialize();
    dec_core.decode(encoder.get_data());
    dec_core.finalize();

    REQUIRE(cb.get_records().size() == 1);
    HitMap result_hitmap = cb.get_records().at(0).hits;

    // print_hmap(result_hitmap);
    // std::cout << "After hits " << result_hitmap.hits() << std::endl;
    return (result_hitmap == hitmap);
}

}  // namespace

TEST_CASE("Encoding / Decoding Roundtrip", "[Codec]") {
    std::vector<Hit> hits = {{346, 104, 1}, {347, 104, 2}, {395, 92, 3}, {395, 91, 4}, {396, 91, 5}, {396, 92, 6}};
    auto result = test_encode_decode(hits);
    REQUIRE(result == true);

    ItkChip::iterate_by_q_core([](uint16_t col, uint16_t row) {
        if ((col + row) % 2 == 0) return;  // save some time
        // std::cout << "col=" << col << " row=" << row << std::endl;
        std::vector<Hit> hits{{col, row, 7}};
        REQUIRE(test_encode_decode(hits) == true);
    });
}

TEST_CASE("HitMap, vector<Hit> and encode_ordered produce identical frames", "[Codec]") {
    // Deliberately unordered hits spanning several quarter cores.
    std::vector<Hit> hits = {{346, 104, 1}, {347, 104, 2},  {395, 92, 3},  {395, 91, 4}, {396, 91, 5},
                             {396, 92, 6},  {12, 3, 7},     {12, 2, 8},    {13, 2, 9},   {200, 200, 10},
                             {0, 0, 11},    {399, 383, 12}, {150, 75, 13}, {151, 74, 14}};

    // Reference: dense HitMap path.
    HitMap hitmap(HitVec{hits});
    Encoder enc_map(Options{}, EncoderOptions{});
    enc_map.initialize();
    enc_map.encode(0, hitmap);
    enc_map.finalize();
    const std::vector<uint64_t> frames_map = enc_map.get_data();

    // vector<Hit> path (sorts internally).
    Encoder enc_vec(Options{}, EncoderOptions{});
    enc_vec.initialize();
    enc_vec.encode(0, hits);
    enc_vec.finalize();
    const std::vector<uint64_t> frames_vec = enc_vec.get_data();

    // encode_ordered path: caller sorts by quarter-core index up front.
    std::vector<Hit> ordered = hits;
    std::sort(ordered.begin(), ordered.end(),
              [](const Hit& a, const Hit& b) { return a.get_qcore_index() < b.get_qcore_index(); });
    Encoder enc_ord(Options{}, EncoderOptions{});
    enc_ord.initialize();
    enc_ord.encode_ordered(0, ordered);
    enc_ord.finalize();
    const std::vector<uint64_t> frames_ord = enc_ord.get_data();

    // All three encoders must emit byte-identical frames.
    REQUIRE(frames_vec == frames_map);
    REQUIRE(frames_ord == frames_map);

    // And the frames must decode back to the original hitmap.
    HitMapRecordCallback cb;
    DecCore dec_core(Options{}, cb);
    dec_core.initialize();
    dec_core.decode(frames_ord);
    dec_core.finalize();
    REQUIRE(cb.get_records().size() == 1);
    REQUIRE(cb.get_records().at(0).hits == hitmap);
}

TEST_CASE("Reused Encoder matches freshly constructed encoders", "[Codec]") {
    std::vector<std::vector<Hit>> events = {
        {{346, 104, 1}, {347, 104, 2}},
        {{395, 92, 3}, {395, 91, 4}, {396, 91, 5}},
        {{0, 0, 11}, {399, 383, 12}},
    };

    // Encode each event with a fresh Encoder.
    std::vector<std::vector<uint64_t>> fresh;
    for (const auto& ev : events) {
        Encoder enc(Options{}, EncoderOptions{});
        enc.initialize();
        enc.encode(0, ev);
        enc.finalize();
        fresh.push_back(enc.get_data());
    }

    // Encode all events reusing a single Encoder.
    Encoder reused(Options{}, EncoderOptions{});
    for (size_t i = 0; i < events.size(); ++i) {
        reused.clear();
        reused.initialize();
        reused.encode(0, events[i]);
        reused.finalize();
        REQUIRE(reused.get_data() == fresh[i]);
    }
}

TEST_CASE("Encoder puts ES on RD53C filler frame", "[Codec]") {
    // Two hits in one quarter core: the payload fills the first frame with <6 bits left, so
    // finalize() must emit a trailing pure-filler frame carrying the end-of-stream bit.
    std::vector<Hit> hits = {{0, 0, 0}, {0, 13, 13}};
    Encoder encoder(Options{.en_eos = true}, EncoderOptions{.chip_type = ChipType::RD53C});
    encoder.initialize();
    encoder.encode(0, hits);
    encoder.finalize();

    const auto& frames = encoder.get_data();
    REQUIRE(frames.size() >= 2);
    REQUIRE((frames.at(frames.size() - 2) >> 63) == 0);
    REQUIRE(frames.back() == (1ULL << 63));
}
