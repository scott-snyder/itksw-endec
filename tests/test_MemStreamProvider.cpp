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

  auto prov = MemStreamProvider(0, 0, 1, data.data(), data.size());
  while (true) {
    uint64_t out = 0;
    auto result = prov.fetch(4, &out);
    // printf("0x%016lx\n", out)
    if (result != FetchResult::Okay) {
      break;
    }
  }
}

TEST_CASE("MemStreamProvider_2", "[MemStreamProvider]") {
  std::vector<uint64_t> data = {
    0b1010101010101010101010101010101010101010101010101010101010101010,
    0b1010101010101010101010101010101010101010101010101010101010101010 >> 1
  };

  auto prov = MemStreamProvider(0, 0, 1, data.data(), data.size());
  while (true) {
    uint64_t out = 0;
    auto result = prov.fetch(4, &out);
    // printf("0x%016lx\n", out);
    if (result != FetchResult::Okay) {
      break;
    }
  }
}
