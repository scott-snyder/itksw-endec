#include <vector>
#include "itkpix-endec/Decoder.hpp"
#include "itkpix-endec/Encoder.hpp"
#include "itkpix-endec/MemoryWrapper.hpp"
#include "itkpix-endec/Event.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/utils.hpp"
#include "catch2/catch_test_macros.hpp"

#include <iostream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

struct EventOutput {
  void start_event(uint16_t tag) { event.tag = tag; };
  void end_event();
  void add_hit(Hit hit) { event.add_hit({hit.col, hit.row, hit.tot}); }
  void add_hits(Hit *data, size_t n) { event.add_hits(data ,n); }
  Event event;
};

// HitMap fixup_tots(HitMap& hmap) {
//   HitMap new_hmap;
//   for (int col = 0; col < ItkChip::nCol; col ++) {
//     for (int row = 0; row < ItkChip::nRow; row ++) {
//       if (hmap(col, row) != 0xf) {
//         new_hmap(col, row) = hmap(col, row) - 1;
//       }
//     }
//   }
//   return new_hmap;
// }

void print_hmap(HitMap& hmap) {
  std::cout << "HitMap[";
  for (int col = 0; col < ItkChip::nCol; col ++) {
    for (int row = 0; row < ItkChip::nRow; row ++) {
        if (hmap(col, row) != ZERO_TOT) {
          std::cout << "(" << col << ", " << row << ", " << hmap(col, row) << ") ";
        }
    }
  }
  std::cout << "]" << std::endl;
}

bool test_encode_decode(const std::vector<Hit> &event) {
  Event evt(5, event);
  HitMap hitmap = from_event(evt);
  // print_hmap(hitmap);
  // std::cout << "Prev hits " << hitmap.hits() << std::endl;
  std::vector<uint64_t> stream;
  Encoder encoder(Options{}, EncoderOptions{});
  encoder.set_stream(&stream);
  encoder.initialize();
  encoder.encode(0, event);
  encoder.finalize();
  // stream.push_back(0); // TODO: Shouldn't be necessary
  EventOutput output;
  MemWrapper<uint64_t> mem(stream.data(), stream.size());
  StreamDecoder<MemWrapper<uint64_t>, EventOutput, false> decoder(mem, output);
  decoder.decode();
  auto result_hitmap = from_event(output.event);
  // result_hitmap = fixup_tots(result_hitmap);
  // std::cout << std::endl;
  // print_hmap(result_hitmap);
  // std::cout << "After hits " << result_hitmap.hits() << std::endl;
  return (result_hitmap == hitmap);
}

TEST_CASE("Encoding / Decoding Roundtrip", "[Codec]") {
  std::vector<Hit> hits = {{346, 104, 1}, {347, 104, 2}, {395, 92, 3},
                           {395, 91, 4},  {396, 91, 5},  {396, 92, 6}};
  Event event(5, hits);
  auto result = test_encode_decode(hits);
  REQUIRE(result == true);

  ItkChip::iterate_by_q_core([](uint16_t col, uint16_t row) {
    if ((col + row)%2 == 0) return; // save some time
    // std::cout << "col=" << col << " row=" << row << std::endl;
    std::vector<Hit> hits{{col, row, 7}};
    Event event(0, hits);
    REQUIRE(test_encode_decode(hits) == true);
  });
}