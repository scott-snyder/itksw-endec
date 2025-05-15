#define CATCH_CONFIG_MAIN

#include "itkpix-endec/MemStreamProvider.hpp"
#include "itkpix-endec/DataFormat.hpp"

#include "catch2/catch_test_macros.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

DataFormat get_test_format() {
  DataFormat fmt{};
  fmt.options.en_chip_id = false;
  return fmt;
}

TEST_CASE("MemStreamProvider_1", "[MemStreamProvider]") {
  std::vector<uint64_t> data = {
    0b1010101010101010101010101010101010101010101010101010101010101010
  };

  uint64_t out;
  // Header of 1 bit -> 63 bits of data
  auto prov = MemStreamProvider(0, 0, data.data(), data.size(), get_test_format());
  for (int i = 0; i < 60/4; i++) {
    REQUIRE(prov.fetch(4, &out) == FetchResult::Okay);
    REQUIRE(out == 5);
  }
  REQUIRE(prov.fetch(4, &out) == FetchResult::EndOfData);
  REQUIRE(out == 4);
}

TEST_CASE("MemStreamProvider_2", "[MemStreamProvider]") {
  std::vector<uint64_t> data = {
    0b0010101010101010101010101010101010101010101010101010101010101010,
    0b1010101010101010101010101010101010101010101010101010101010101010 >> 1
  };

  uint64_t out;
  // Header of 1 bit -> 63*2=126 bits of data
  auto prov = MemStreamProvider(0, 0, data.data(), data.size(), get_test_format());
  for (int i = 0; i < 124/4; i++) {
    REQUIRE(prov.fetch(4, &out) == FetchResult::Okay);
    REQUIRE(out == 5);
  }
  REQUIRE(prov.fetch(4, &out) == FetchResult::EndOfData);
  REQUIRE(out == 4);
}
