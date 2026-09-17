// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/Hit.hpp"
#define CATCH_CONFIG_MAIN

#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"

using itksw::pix::defs::ItkChip;
using itksw::pix::defs::ZERO_TOT;
using itksw::pix::ds::Hit;
using itksw::pix::ds::HitMap;
using itksw::pix::ds::HitVec;

TEST_CASE("Hit operations", "[DataFmt]") {
    Hit hit{1, 2, 3};
    Hit hit2{1, 2, 3};

    REQUIRE(hit.get_col() == 1);
    REQUIRE(hit.get_row() == 2);
    REQUIRE(hit.get_tot() == 3);
    REQUIRE(hit.get_col() == hit.col);
    REQUIRE(hit.get_row() == hit.row);
    REQUIRE(hit.get_tot() == hit.tot);
    REQUIRE(hit == hit2);
    hit.set_col(5);
    hit.set_row(6);
    hit.set_tot(7);
    REQUIRE(hit != hit2);
    REQUIRE(hit == Hit(5, 6, 7));

    hit.clear();
    REQUIRE(hit == Hit(5, 6, ZERO_TOT));
}

TEST_CASE("HitVec basic operations", "[DataFmt]") {
}

TEST_CASE("Hit containers can be constructed from hits",
          "[DataFmt]") {  // NOLINT(readability-function-cognitive-complexity)
    HitMap single_map({{0, 0, 0}});
    REQUIRE(single_map.get_hit(0, 0) == 0);

    HitMap map({{1, 2, 3}, {4, 5, 6}});
    REQUIRE(map.get_hit(1, 2) == 3);
    REQUIRE(map.get_hit(4, 5) == 6);
    REQUIRE(map.count_hits() == 2);

    std::vector<Hit> hits{{7, 8, 9}, {10, 11, 12}};
    HitMap vector_map(hits);
    REQUIRE(vector_map.get_hit(7, 8) == 9);
    REQUIRE(vector_map.get_hit(10, 11) == 12);

    HitVec single_vec({{0, 0, 0}});
    REQUIRE(single_vec.get_hit(0, 0) == 0);

    HitVec vec({{1, 2, 3}, {4, 5, 6}});
    REQUIRE(vec.get_hit(1, 2) == 3);
    REQUIRE(vec.get_hit(4, 5) == 6);
    REQUIRE(vec.count_hits() == 2);

    HitVec vector_vec(hits);
    REQUIRE(vector_vec.get_hit(7, 8) == 9);
    REQUIRE(vector_vec.get_hit(10, 11) == 12);
}

TEST_CASE("HitMap basic operations", "[DataFmt]") {  // NOLINT(readability-function-cognitive-complexity)
    HitMap hitmap;
    for (int col = 0; col < ItkChip::N_COL; col++) {
        for (int row = 0; row < ItkChip::N_ROW; row++) {
            REQUIRE(hitmap(col, row) == ZERO_TOT);
        }
    }

    hitmap.set_hit(4, 339, 13);
    hitmap.set_hit(Hit(14, 128, 12));
    REQUIRE(hitmap(4, 339) == 13);
    REQUIRE(hitmap(14, 128) == 12);
    REQUIRE(hitmap.get_hit(4, 339) == 13);
    REQUIRE(hitmap.get_hit(14, 128) == 12);

    hitmap.clear();
    hitmap.iterate_hits([](Hit hit) {
        (void)hit;
        REQUIRE(false);
    });

    hitmap.set_hit(10, 20, 30);
    hitmap.iterate_hits([](Hit hit) { REQUIRE(hit == Hit(10, 20, 30)); });

    HitMap hitmap_copied(hitmap);
    hitmap_copied.iterate_hits([](Hit hit) { REQUIRE(hit == Hit(10, 20, 30)); });
    REQUIRE(hitmap == hitmap_copied);
    REQUIRE(hitmap != HitMap());

    REQUIRE(sizeof(HitMap) < ItkChip::N_PIXELS);
}
