#include <vector>
#include "Decoder.hpp"
#include "Encoder.hpp"
#include "MemoryWrapper.hpp"
#include "interfaces/Event.hpp"
#include "interfaces/HitMap.hpp"
#include "interfaces/utils.hpp"
#include "catch2/catch_test_macros.hpp"

using Hit = itk::data::Hit;
using Event = itk::data::Event;
using HitMap = itk::data::HitMap;

struct EventOutput {
  void start_event(uint16_t tag) { event.tag = tag; };
  void end_event();
  void add_hit(Hit hit) { event.add_hit({hit.col, hit.row, hit.tot}); }
  void add_hits(Hit *data, size_t n) { event.add_hits(data ,n); }
  itk::data::Event event;
};

bool test_encode_decode(const Event &event) {
  HitMap hitmap = itk::data::utils::from_event(event);
  std::vector<uint64_t> stream;
  itkpix::codec::Encoder encoder(&stream);
  encoder.add_event(0, hitmap, true);
  EventOutput output;
  MemWrapper<uint64_t> mem(stream.data(), stream.size());
  itkpix::codec::StreamDecoder<MemWrapper<uint64_t>, EventOutput> decoder(mem, output);
  decoder.decode();
  auto result_hitmap = itk::data::utils::from_event(output.event);
  return (result_hitmap == hitmap);
}

TEST_CASE("Encoding / Decoding Roundtrip", "[Codec]") {
  using Hit = itk::data::Hit;
  using Event = itk::data::Event;
  using HitMap = itk::data::HitMap;

  std::vector<Hit> hits = {{346, 104, 1}, {347, 104, 2}, {395, 92, 3},
                           {395, 91, 4},  {396, 91, 5},  {396, 92, 6}};
  Event event(5, hits);
  auto result = test_encode_decode(event);
  REQUIRE(result == true);

  itkpix::frontend::ItkChip::iterate_by_q_core([](uint16_t col, uint16_t row) {
    std::vector<Hit> hits{{col, row, 7}};
    Event event(0, hits);
    REQUIRE(test_encode_decode(event) == true);
  });
}