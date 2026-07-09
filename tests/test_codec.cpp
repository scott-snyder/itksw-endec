#include <iostream>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Event.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)
using namespace itksw::pix::defs;   // NOLINT(google-build-using-namespace)

namespace {
bool test_encode_decode(const std::vector<Hit>& event) {
    HitMap hitmap(HitVec{event});
    // print_hmap(hitmap);
    // std::cout << "Prev hits " << hitmap.hits() << std::endl;
    Encoder encoder(intf::Options{}, EncoderOptions{});
    encoder.initialize();
    encoder.encode(0, event);
    encoder.finalize();

    // defs::print_buffer(encoder.get_data());

    HitMapRecordCallback cb;
    DecCore dec_core(intf::Options{}, cb);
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

TEST_CASE("Encoder puts ES on RD53C filler frame", "[Codec]") {
    std::vector<Hit> hits = {
        {373, 276, 14}, {120, 49, 0},   {94, 56, 14},  {74, 152, 1}, {267, 132, 5},
        {215, 359, 5},  {125, 160, 12}, {81, 201, 10}, {91, 337, 6},
    };
    Encoder encoder(intf::Options{.en_eos = true}, EncoderOptions{.chip_type = ChipType::RD53C});
    encoder.initialize();
    encoder.encode(0, hits);
    encoder.finalize();

    const auto& frames = encoder.get_data();
    REQUIRE(frames.size() >= 2);
    REQUIRE((frames.at(frames.size() - 2) >> 63) == 0);
    REQUIRE(frames.back() == (1ULL << 63));
}
