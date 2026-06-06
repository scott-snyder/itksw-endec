#include <iostream>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/ds/Event.hpp"
#include "itksw/pix/endec/callbacks/HitMapCallback.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"

using namespace itksw::pix::endec;
using namespace itksw::pix::ds;
using namespace itksw::pix::defs;

void print_hmap(HitMap& hmap) {
  std::cout << "HitMap[";
  for (int col = 0; col < ItkChip::nCol; col++) {
    for (int row = 0; row < ItkChip::nRow; row++) {
      if (hmap(col, row) != ZERO_TOT) {
        std::cout << "(" << col << ", " << row << ", " << hmap(col, row) << ") ";
      }
    }
  }
  std::cout << "]" << std::endl;
}

bool test_encode_decode(const std::vector<Hit>& event) {
  HitMap hitmap(HitVec{event});
  // print_hmap(hitmap);
  // std::cout << "Prev hits " << hitmap.hits() << std::endl;
  Encoder encoder(intf::Options{}, EncoderOptions{});
  encoder.initialize();
  encoder.encode(0, event);
  encoder.finalize();

  // print_buffer(encoder.get_data());

  std::vector<HitMap> result_hitmaps;
  HitMapCallback cb(result_hitmaps);
  DecCore dec_core(intf::Options{}, cb);
  dec_core.initialize();
  dec_core.decode(encoder.get_data());
  dec_core.finalize();

  REQUIRE(result_hitmaps.size() == 1);
  HitMap result_hitmap = result_hitmaps.at(0);

  // print_hmap(result_hitmap);
  // std::cout << "After hits " << result_hitmap.hits() << std::endl;
  return (result_hitmap == hitmap);
}

TEST_CASE("Encoding / Decoding Roundtrip", "[Codec]") {
  std::vector<Hit> hits = {{346, 104, 1}, {347, 104, 2}, {395, 92, 3},
                           {395, 91, 4},  {396, 91, 5},  {396, 92, 6}};
  auto result = test_encode_decode(hits);
  REQUIRE(result == true);

  ItkChip::iterate_by_q_core([](uint16_t col, uint16_t row) {
    if ((col + row) % 2 == 0) return;  // save some time
    // std::cout << "col=" << col << " row=" << row << std::endl;
    std::vector<Hit> hits{{col, row, 7}};
    REQUIRE(test_encode_decode(hits) == true);
  });
}
