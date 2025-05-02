#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "itkpix-endec/Event.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/utils.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

TEST_CASE("Hit operations", "[DataFmt]") {
  Hit hit{1,2,3};
  Hit hit2{1,2,3};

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
  REQUIRE(hit == Hit(5,6,7));

  hit.clear();
  REQUIRE(hit == Hit(5,6,ZERO_TOT));
}

TEST_CASE("HitVec basic operations", "[DataFmt]") {
  
}

TEST_CASE("HitMap basic operations", "[DataFmt]") {
  HitMap hitmap;
  for (int col = 0; col < ItkChip::nCol; col ++) {
    for (int row = 0; row < ItkChip::nRow; row ++) {
      REQUIRE(hitmap(col, row) == ZERO_TOT);
    }
  }

  hitmap.set_hit(4,339, 13);
  hitmap.set_hit(Hit(14,128, 12));
  REQUIRE(hitmap(4,339) == 13);
  REQUIRE(hitmap(14,128) == 12);
  REQUIRE(hitmap.get_hit(4,339) == 13);
  REQUIRE(hitmap.get_hit(14,128) == 12);

  hitmap.clear();
  hitmap.iterate_hits([] (Hit hit) {
      REQUIRE(false);
  });

  hitmap.set_hit(10,20,30);
  hitmap.iterate_hits([] (Hit hit) {
      REQUIRE(hit == Hit(10,20,30));
  });


  HitMap hitmap_copied(hitmap);
  hitmap_copied.iterate_hits([] (Hit hit) {
      REQUIRE(hit == Hit(10,20,30));
  });
  REQUIRE(hitmap == hitmap_copied);
  REQUIRE(hitmap != HitMap());

  REQUIRE(sizeof(HitMap) < ItkChip::nPixels);
}
