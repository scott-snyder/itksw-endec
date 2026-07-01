#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/DecodeBuffer.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::defs;   // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)

namespace {
struct TestErrorCallback {
    std::vector<intf::EventError> errors;

    uint8_t on_error(intf::EventError error) {
        errors.push_back(error);
        return 0;
    }
};
}  // namespace

TEST_CASE("ChipID", "[Codec]") {
    // From FELIG-Pixel...
    std::vector<uint64_t> frames_rd53c = {
        0x608b559103536cad,  //[h=0,id=3]
        0x008e0e28aa894682,  //[h=0,id=0]
        0x20864222542bf544,  //[h=0,id=1]
        0x4088c7f544b04620,  //[h=0,id=2]
        0xee41a55551b80800,  //[h=1,id=3]  << (sz=40)
        0x8f9516b9cd4c0000,  //[h=1,id=0]  << (sz=8)
        0xb5afe2abe0090400,  //[h=1,id=1]  << (sz=8)
        0xd2ec4d7cd2570000,  //[h=1,id=2]  << (sz=8)
    };
    std::vector<uint64_t> frames_rd53b;
    for (auto frame : frames_rd53c) {
        frames_rd53b.push_back(bit_flip(frame, 63));
    }

    HitVec hits0 = {{217, 325, 6}, {219, 227, 10}, {249, 248, 5}, {337, 231, 12}};
    HitVec hits1 = {{94, 35, 5}, {120, 383, 2}, {166, 382, 10}, {373, 0, 1}};
    HitVec hits2 = {{128, 126, 2}, {174, 71, 0}, {174, 186, 6}, {372, 211, 14}};
    HitVec hits3 = {{174, 344, 0}, {204, 218, 13}, {220, 27, 10}, {335, 111, 1}};
    HitMap hm0(hits0);
    HitMap hm1(hits1);
    HitMap hm2(hits2);
    HitMap hm3(hits3);

    HitMapRecordCallback cb_rd53b;
    DecCore dec_core_rd53b(intf::Options{.en_chip_id = true}, cb_rd53b, nullptr, ChipType::RD53B);

    HitMapRecordCallback cb_rd53c;
    DecCore dec_core_rd53c(intf::Options{.en_chip_id = true}, cb_rd53c, nullptr, ChipType::RD53C);

    std::vector<uint8_t> masks = {0b0001, 0b0010, 0b0100, 0b1000};
    for (auto mask : masks) {
        dec_core_rd53b.set_chip_id_filter(mask);
        dec_core_rd53b.initialize();
        dec_core_rd53b.decode(frames_rd53b);
        dec_core_rd53b.finalize();

        dec_core_rd53c.set_chip_id_filter(mask);
        dec_core_rd53c.initialize();
        dec_core_rd53c.decode(frames_rd53c);
        dec_core_rd53c.finalize();
    }

    // for (auto& hmap : result_hitmaps_rd53b) {
    //   std::cout << hmap.to_string() << std::endl;
    // }

    REQUIRE_FALSE(cb_rd53b.has_decode_errors());
    REQUIRE((cb_rd53b.get_records().size() == 4U));
    REQUIRE(cb_rd53b.get_records()[0].hits == hm0);
    REQUIRE(cb_rd53b.get_records()[1].hits == hm1);
    REQUIRE(cb_rd53b.get_records()[2].hits == hm2);
    REQUIRE(cb_rd53b.get_records()[3].hits == hm3);

    REQUIRE(cb_rd53c.has_decode_errors() == false);
    REQUIRE(cb_rd53c.get_records().size() == 4);
    REQUIRE(cb_rd53c.get_records()[0].hits == hm0);
    REQUIRE(cb_rd53c.get_records()[1].hits == hm1);
    REQUIRE(cb_rd53c.get_records()[2].hits == hm2);
    REQUIRE(cb_rd53c.get_records()[3].hits == hm3);
}

TEST_CASE("Filtered chip ID completion ignores interleaved chip frames", "[Codec]") {
    DecodeBuffer buff;
    TestErrorCallback cb;

    std::vector<uint64_t> first = {
        0x0000000000000001,  // chip ID 0, no ES
        0xa000000000000002,  // chip ID 1, ES
    };
    auto first_bytes = std::span<uint8_t>(reinterpret_cast<uint8_t*>(first.data()), first.size() * sizeof(uint64_t));

    copy_single_fe_v2_filter_id(buff, first_bytes, cb, 0);

    REQUIRE(cb.errors.empty());
    REQUIRE((buff.buffered_events.size() == 1));
    REQUIRE((buff.buffered_events.back().size() == 1));
    REQUIRE((buff.complete == false));

    std::vector<uint64_t> second = {
        0x2000000000000003,  // chip ID 1, no ES
        0x8000000000000004,  // chip ID 0, ES
        0xa000000000000005,  // chip ID 1, ES
    };
    auto second_bytes = std::span<uint8_t>(reinterpret_cast<uint8_t*>(second.data()), second.size() * sizeof(uint64_t));

    copy_single_fe_v2_filter_id(buff, second_bytes, cb, 0);

    REQUIRE(cb.errors.empty());
    REQUIRE(buff.buffered_events.size() == 1);
    REQUIRE(buff.buffered_events.back().size() == 2);
    REQUIRE(buff.buffered_events.back()[0] == first[0]);
    REQUIRE(buff.buffered_events.back()[1] == second[1]);
    REQUIRE(buff.complete == true);
}
