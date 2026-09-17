// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#define CATCH_CONFIG_MAIN

#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/MemStreamProvider.hpp"

using itksw::pix::endec::MemStreamProvider;

TEST_CASE("MemStreamProvider_1", "[MemStreamProvider]") {  // NOLINT(readability-function-cognitive-complexity)
    std::vector<uint64_t> data = {0b1010101010101010101010101010101010101010101010101010101010101010};

    uint64_t out;
    // Header of 1 bit -> 63 bits of data
    auto prov = MemStreamProvider(data.data(), data.size(), 63);
    for (int i = 0; i < 60 / 4; i++) {
        REQUIRE(prov.fetch(4, &out));
        REQUIRE(out == 5);
    }
    REQUIRE(prov.fetch(4, &out) == false);  // should not advance ptr
    REQUIRE(prov.fetch(3, &out));
    REQUIRE(out == 0b010);
    REQUIRE(prov.fetch(1, &out) == false);
}

TEST_CASE("MemStreamProvider_2", "[MemStreamProvider]") {  // NOLINT(readability-function-cognitive-complexity)
    std::vector<uint64_t> data = {0b0010101010101010101010101010101010101010101010101010101010101010,
                                  0b1010101010101010101010101010101010101010101010101010101010101010 >> 1};

    uint64_t out;
    // Header of 1 bit -> 63*2=126 bits of data
    auto prov = MemStreamProvider(data.data(), data.size(), 63);
    for (int i = 0; i < 124 / 4; i++) {
        REQUIRE(prov.fetch(4, &out));
        REQUIRE(out == 5);
    }
    REQUIRE(prov.fetch(4, &out) == false);  // should not advance ptr
    REQUIRE(prov.fetch(2, &out));
    REQUIRE(out == 0b01);
    REQUIRE(prov.fetch(1, &out) == false);
}

TEST_CASE("RealExample", "[MemStreamProvider]") {
    std::vector<uint64_t> data = {//     8        6      10         7       4    6      10         7       4    6
                                  // 0b0 00001111 010001 1000011110 1001010 1110 010101 1001100000 1010010 1101 0
                                  0x07a30f4ae5660a5a,
                                  //           8        8
                                  // 0b0 10111 10100101 10010101 001110111101010010100000011001000001001001
                                  0x5e9654ef52819049};

    auto prov = MemStreamProvider(data.data(), data.size(), 63);
    uint64_t out;

    REQUIRE(prov.fetch(8, &out));
    REQUIRE(out == 0xf);
    REQUIRE(prov.fetch(6, &out));
    REQUIRE(out == 0b010001);
    REQUIRE(prov.fetch(10, &out));
    REQUIRE(out == 0b1000011110);
    REQUIRE(prov.fetch(7, &out));
    REQUIRE(out == 0b1001010);
    REQUIRE(prov.fetch(4, &out));
    REQUIRE(out == 0b1110);
    REQUIRE(prov.fetch(6, &out));
    REQUIRE(out == 0b010101);
    REQUIRE(prov.fetch(10, &out));
    REQUIRE(out == 0b1001100000);
    REQUIRE(prov.fetch(7, &out));
    REQUIRE(out == 0b1010010);
    REQUIRE(prov.fetch(4, &out));
    REQUIRE(out == 0b1101);
    REQUIRE(prov.fetch(6, &out));
    REQUIRE(out == 0b010111);
    REQUIRE(prov.fetch(8, &out));
    REQUIRE(out == 0b10100101);
    REQUIRE(prov.fetch(8, &out));
    REQUIRE(out == 0b10010101);
}
