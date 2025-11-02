#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Hit.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/EventCallbacks.hpp"
#include <vector>

using namespace itksw::pix::endec;

inline std::string hitmap_to_string(const HitMap& hmap) {
  std::string result = "HitMap[";
  for (int col = 0; col < ItkChip::nCol; ++col) {
    for (int row = 0; row < ItkChip::nRow; ++row) {
      auto val = hmap(col, row);
      if (val != ZERO_TOT) {
        result += "(" + std::to_string(col) + ", " + std::to_string(row) + ", " +
                  std::to_string(val) + ") ";
      }
    }
  }
  if (!result.empty() && result.back() == ' ') {
    result.pop_back(); // remove trailing space if any
  }
  result += "]";
  return result;
}

TEST_CASE("ChipID", "[Codec]") {
  // From FELIG-Pixel...
  std::vector<uint64_t> frames = {
      0x608b559103536cad, //[h=0,id=3]
      0x008e0e28aa894682, //[h=0,id=0]
      0x20864222542bf544, //[h=0,id=1]
      0x4088c7f544b04620, //[h=0,id=2]
      0xee41a55551b80800, //[h=1,id=3]  << (sz=40)
      0x8f9516b9cd4c0000, //[h=1,id=0]  << (sz=8)
      0xb5afe2abe0090400, //[h=1,id=1]  << (sz=8)
      0xd2ec4d7cd2570000, //[h=1,id=2]  << (sz=8)
  };
  HitVec hits0 = {
    {217,325,6},{219,227,10},{249,248,5},{337,231,12}
  };
  HitVec hits1 = {
    {94,35,5},{120,383,2},{166,382,10},{373,0,1}
  };
  HitVec hits2 = {
    {128,126,2},{174,71,0},{174,186,6},{372,211,14}
  };
  HitVec hits3 = {
    {174,344,0},{204,218,13},{220,27,10},{335,111,1}
  };
  HitMap hm0(hits0);
  HitMap hm1(hits1);
  HitMap hm2(hits2);
  HitMap hm3(hits3);
  
  std::vector<HitMap> result_hitmaps;
  HitMapCallback cb(result_hitmaps);
  DecCore dec_core(intf::Options{.en_chip_id=true}, cb);

  std::vector<uint8_t> masks = {
    0b0001, 0b0010, 0b0100, 0b1000
  };
  for (auto mask : masks) {
    dec_core.set_chip_id_filter(mask);
    dec_core.initialize();
    dec_core.decode(frames);
    dec_core.finalize();
  }

  for (auto& hmap : result_hitmaps) {
    std::cout << hitmap_to_string(hmap) << std::endl;
  }

  REQUIRE(result_hitmaps.size() == 4);
  REQUIRE(result_hitmaps[0] == hm0);
  REQUIRE(result_hitmaps[1] == hm1);
  REQUIRE(result_hitmaps[2] == hm2);
  REQUIRE(result_hitmaps[3] == hm3);
}