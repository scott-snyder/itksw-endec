#include <iostream>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/callbacks/MultiEventCallback.hpp"

using namespace itksw::pix::endec;
using namespace itksw::pix::ds;
using namespace itksw::pix::defs;

void test_case(std::vector<uint64_t>& data, HitMap hmap, ChipType ct, bool split, int reps) {
    auto hmap_cb = std::make_shared<HitMapRecordCallback>();
    MultiEventCallback cb({// std::make_shared<PrintEventCallback>(),
                           hmap_cb});

    DecCore dec_core(intf::Options{}, cb, nullptr, ct);
    dec_core.initialize();
    if (split) {
        for (int i = 0; i < reps; i++) {
            for (auto& d : data) {
                // std::cout << "Inputting " << defs::HexFmt(d) << std::endl;
                dec_core.decode(d);
            }
        }
    } else {
        std::vector<uint64_t> new_data;
        for (int i = 0; i < reps; i++) {
            new_data.insert(new_data.end(), data.begin(), data.end());
        }
        dec_core.decode(new_data);
    }
    dec_core.finalize();

    REQUIRE(hmap_cb->get_records().size() == reps);
    REQUIRE(hmap_cb->get_orphan_errors().empty());
    for (int i = 0; i < reps; i++) {
        REQUIRE(hmap_cb->get_records().at(i).errors.empty());
        REQUIRE(hmap_cb->get_records().at(i).hits == hmap);
    }
}

TEST_CASE("Split Multiframe", "[Split]") {
    std::vector<uint64_t> data_v1 = {0x8000c6e811e23940, 0x0ba7948523986373, 0x1295d0c3a4bb6b82, 0x105e47a8b5521319,
                                     0x0c29200000000000};
    std::vector<uint64_t> data_v2 = {0x0000c6e811e23940, 0x0ba7948523986373, 0x1295d0c3a4bb6b82, 0x105e47a8b5521319,
                                     0x8c29200000000000};
    HitMap map(HitVec{Hit{3, 111, 1}, Hit{52, 70, 0}, Hit{81, 317, 8}, Hit{159, 114, 12}, Hit{212, 228, 14},
                      Hit{261, 59, 11}, Hit{356, 369, 0}, Hit{369, 287, 5}, Hit{371, 341, 4}, Hit{385, 177, 9}});
    // std::cout << "T1" << std::endl;
    test_case(data_v1, map, ChipType::RD53B, false, 2);
    // std::cout << "T2" << std::endl;
    test_case(data_v1, map, ChipType::RD53B, true, 2);
    // std::cout << "T3" << std::endl;
    test_case(data_v2, map, ChipType::RD53C, false, 2);
    // std::cout << "T4" << std::endl;
    test_case(data_v2, map, ChipType::RD53C, true, 2);
}

TEST_CASE("Split Singleframe", "[Split]") {
    std::vector<uint64_t> data = {0x8017d54840000000};
    HitMap map(HitVec{Hit{371, 341, 4}});
    test_case(data, map, ChipType::RD53B, false, 2);
    test_case(data, map, ChipType::RD53B, true, 2);
    test_case(data, map, ChipType::RD53C, false, 2);
    test_case(data, map, ChipType::RD53C, true, 2);
}
