#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "interfaces/Event.hpp"
#include "interfaces/HitMap.hpp"
#include "interfaces/utils.hpp"
#include <iostream>
TEST_CASE("HitMap/Event basic operations", "[HitMap, Event]") {
  using ItkChip = itkpix::frontend::ItkChip;
  itk::data::HitMap hitmap;
  ItkChip::iterate_by_q_core([hitmap](uint16_t col, uint16_t row) {
    REQUIRE(hitmap(col, row) == 0);
  });
  hitmap.add_hit({4,339, 13});
  hitmap.add_hit({14,128, 12});
  REQUIRE(hitmap(4,339) == 13);
  REQUIRE(hitmap(14,128) == 12);
  itk::data::Event event(13);
  event.add_hit({128 , 45, 11});
  event.add_hit({200 , 99, 10});
  itk::data::HitMap hitmap2 = itk::data::utils::from_event(event);
  REQUIRE(hitmap2(128, 45) == 11);
  REQUIRE(hitmap2(200, 99) == 10);
  itk::data::Event event2 = itk::data::utils::from_hitmap(hitmap2);
  REQUIRE(event2.hits.size() == 2);
  REQUIRE(event2.hits[0] == itk::data::Hit{128, 45, 11});
  REQUIRE(event2.hits[1] == itk::data::Hit{200, 99, 10});
}
