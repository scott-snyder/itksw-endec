#include <span>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecoderV1.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)
using namespace itksw::pix::defs;   // NOLINT(google-build-using-namespace)

namespace {
std::span<uint8_t> as_bytes(std::vector<uint64_t>& data) {
    return {reinterpret_cast<uint8_t*>(data.data()), data.size() * sizeof(uint64_t)};
}

std::span<uint8_t> as_bytes(uint64_t& data) {
    return {reinterpret_cast<uint8_t*>(&data), sizeof(uint64_t)};
}

template <typename TDecoder>
void test_case(std::vector<uint64_t>& data, HitMap hmap, intf::Options opt, bool split, int reps) {
    HitMapRecordCallback cb;
    TDecoder dec_core(opt, cb, ChipIDBehaviour::IGNORE, 0);
    dec_core.initialize();
    if (split) {
        for (int i = 0; i < reps; i++) {
            for (auto& d : data) {
                // std::cout << "Inputting " << defs::HexFmt(d) << std::endl;
                dec_core.decode(as_bytes(d));
            }
        }
    } else {
        std::vector<uint64_t> new_data;
        for (int i = 0; i < reps; i++) {
            new_data.insert(new_data.end(), data.begin(), data.end());
        }
        dec_core.decode(as_bytes(new_data));
    }
    REQUIRE(cb.get_records().size() == reps);
    REQUIRE(cb.get_orphan_errors().empty());
    for (int i = 0; i < reps; i++) {
        REQUIRE(cb.get_records().at(i).errors.empty());
        REQUIRE(cb.get_records().at(i).hits == hmap);
    }
    // no finalize, to check that the decoder terminates events by content (for V1, for V2 it can check the ES bit)
}

}  // namespace

TEST_CASE("Split Multiframe", "[Split]") {
    std::vector<uint64_t> data_v1 = {0x8000c6e811e23940, 0x0ba7948523986373, 0x1295d0c3a4bb6b82, 0x105e47a8b5521319,
                                     0x0c29200000000000};
    std::vector<uint64_t> data_v2 = {0x0000c6e811e23940, 0x0ba7948523986373, 0x1295d0c3a4bb6b82, 0x105e47a8b5521319,
                                     0x8c29200000000000};
    HitMap map(HitVec{Hit{3, 111, 1}, Hit{52, 70, 0}, Hit{81, 317, 8}, Hit{159, 114, 12}, Hit{212, 228, 14},
                      Hit{261, 59, 11}, Hit{356, 369, 0}, Hit{369, 287, 5}, Hit{371, 341, 4}, Hit{385, 177, 9}});
    test_case<DecoderV1<HitMapRecordCallback>>(data_v1, map, intf::Options{}, false, 2);
    test_case<DecoderV1<HitMapRecordCallback>>(data_v1, map, intf::Options{}, true, 2);
    test_case<DecoderV2<HitMapRecordCallback>>(data_v2, map, intf::Options{.en_eos = false}, false, 2);
    test_case<DecoderV2<HitMapRecordCallback>>(data_v2, map, intf::Options{.en_eos = false}, true, 2);
}

TEST_CASE("Split Singleframe", "[Split]") {
    std::vector<uint64_t> data = {0x8017d54840000000};
    HitMap map(HitVec{Hit{371, 341, 4}});
    test_case<DecoderV1<HitMapRecordCallback>>(data, map, intf::Options{}, false, 2);
    test_case<DecoderV1<HitMapRecordCallback>>(data, map, intf::Options{}, true, 2);
    test_case<DecoderV2<HitMapRecordCallback>>(data, map, intf::Options{.en_eos = false}, false, 2);
    test_case<DecoderV2<HitMapRecordCallback>>(data, map, intf::Options{.en_eos = false}, true, 2);
}
