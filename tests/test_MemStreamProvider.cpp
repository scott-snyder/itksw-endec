#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "itkpix-endec/DecCore.hpp"
#include <iostream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

TEST_CASE("MemStreamProvider_1", "[MemStreamProvider]") {
  std::vector<uint64_t> data = {
    0b1010101010101010101010101010101010101010101010101010101010101010
  };

  uint64_t out;
  // Header of 1 bit -> 63 bits of data
  auto prov = MemStreamProvider(0, 0, 1, data.data(), data.size());
  for (int i = 0; i < 60/4; i++) {
    REQUIRE(prov.fetch(4, &out) == FetchResult::Okay);
    REQUIRE(out == 5);
  }
  REQUIRE(prov.fetch(4, &out) == FetchResult::EndOfData);
  REQUIRE(out == 4);
}

TEST_CASE("MemStreamProvider_2", "[MemStreamProvider]") {
  std::vector<uint64_t> data = {
    0b1010101010101010101010101010101010101010101010101010101010101010,
    0b1010101010101010101010101010101010101010101010101010101010101010 >> 1
  };

  uint64_t out;
  // Header of 1 bit -> 63*2=126 bits of data
  auto prov = MemStreamProvider(0, 0, 1, data.data(), data.size());
  for (int i = 0; i < 124/4; i++) {
    REQUIRE(prov.fetch(4, &out) == FetchResult::Okay);
    REQUIRE(out == 5);
  }
  REQUIRE(prov.fetch(4, &out) == FetchResult::EndOfData);
  REQUIRE(out == 4);
}
