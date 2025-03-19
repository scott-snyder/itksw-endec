#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "itkpix-endec/Event.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/utils.hpp"
#include <iostream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

TEST_CASE("HitMap/Event basic operations", "[HitMap, Event]") {
  HitMap hitmap;
  ItkChip::iterate_by_q_core([hitmap](uint16_t col, uint16_t row) {
    REQUIRE(hitmap(col, row) == ZERO_TOT);
  });
  hitmap.add_hit({4,339, 13});
  hitmap.add_hit({14,128, 12});
  REQUIRE(hitmap(4,339) == 13);
  REQUIRE(hitmap(14,128) == 12);
  Event event(13);
  event.add_hit({128 , 45, 11});
  event.add_hit({200 , 99, 10});
  HitMap hitmap2 = from_event(event);
  REQUIRE(hitmap2(128, 45) == 11);
  REQUIRE(hitmap2(200, 99) == 10);
  Event event2 = from_hitmap(hitmap2);
  REQUIRE(event2.hits.size() == 2);
  REQUIRE(event2.hits[0] == Hit{128, 45, 11});
  REQUIRE(event2.hits[1] == Hit{200, 99, 10});
}
