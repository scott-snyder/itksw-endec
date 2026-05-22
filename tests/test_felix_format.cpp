#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/callbacks/HitMapCallback.hpp"
#include <vector>

TEST_CASE("FelixData", "[Codec]") {
  using itksw::pix::ds::Hit;
  using itksw::pix::ds::HitMap;
  using itksw::pix::ds::HitVec;
  using itksw::pix::endec::DecCore;
  using itksw::pix::endec::HitMapCallback;
  using itksw::pix::endec::intf::Options;

    std::vector<uint8_t> felix_bytes =
        {0xe8, 0xc6, 0x80, 0x0, 0x40, 0x39, 0xe2, 0x11, 
        0x85, 0x94, 0xa7, 0xb, 0x73, 0x63, 0x98, 0x23, 
        0xc3, 0xd0, 0x95, 0x12, 0x82, 0x6b, 0xbb, 0xa4,
        0xa8, 0x47, 0x5e, 0x10, 0x19, 0x13, 0x52, 0xb5, 
        0x0, 0x20, 0x29, 0x8c, 0x0, 0x0, 0x0, 0x0};
  // Should be
  // 0x0080c6e811e23940
  // 0x0ba7948523986373
  // 0x1295d0c3a4bb6b82
  // 0x105e47a8b5521319
  // 0x8c29200000000000
  std::vector<Hit> exp_hits = {
    {3,111,1},
    {52,70,0},
    {81,317,8},
    {159,114,12},
    {212,228,14},
    {261,59,11},
    {356,369,0},
    {369,287,5},
    {371,341,4},
    {385,177,9}
  };
  HitVec hit_vec(exp_hits);
  HitMap exp_hitmap(hit_vec);
  
  std::vector<HitMap> result_hitmaps;
  HitMapCallback cb(result_hitmaps);
  DecCore dec_core(Options{.en_chip_id=true}, cb);
  dec_core.initialize();
  dec_core.decode(felix_bytes);
  dec_core.finalize();

  REQUIRE(result_hitmaps.size() == 1);
  HitMap result_hitmap = result_hitmaps.at(0);
  // std::cout << hitmap_to_string(result_hitmap) << std::endl;
  // std::cout << hitmap_to_string(exp_hitmap) << std::endl;
  REQUIRE(result_hitmap == exp_hitmap);
}
