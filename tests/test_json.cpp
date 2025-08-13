#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/endec/json_serdes.hpp"

using namespace itksw::pix::endec;
using namespace itksw::pix::endec;  // interface

TEST_CASE("DataFormat", "[JSON]") {
  DataFormat fmt;
  std::stringstream ss;
  JSONWriter writer(ss);
  writer << fmt;
  REQUIRE(!writer.has_errors());  // check errors

  DataFormat fmt2;
  JSONReader reader(ss);
  reader >> fmt2;
  REQUIRE(!reader.has_errors());  // check errors
  REQUIRE(fmt == fmt2);
}

TEST_CASE("HitVec", "[JSON]") {
  std::vector<HitVec> vecs = {HitVec({{1, 2, 3}, {2, 3, 4}}), HitVec({{5, 6, 7}, {7, 8, 9}})};
  std::stringstream ss;
  JSONWriter writer(ss);
  writer << vecs;
  REQUIRE(!writer.has_errors());  // check errors
  // std::cout << ss.str() << std::endl;

  std::vector<HitVec> vecs2 = {};
  JSONReader reader(ss);
  reader >> vecs2;
  REQUIRE(!reader.has_errors());  // check errors
  REQUIRE(vecs2 == vecs);
}

TEST_CASE("HitMap", "[JSON]") {
  std::vector<HitMap> hmaps = {HitMap(HitVec({{1, 2, 3}, {2, 3, 4}})),
                               HitMap(HitVec({{5, 6, 7}, {7, 8, 9}}))};
  std::stringstream ss;
  JSONWriter writer(ss);
  writer << hmaps;
  REQUIRE(!writer.has_errors());

  std::vector<HitMap> hmaps2;
  JSONReader reader(ss);
  reader >> hmaps2;
  REQUIRE(!reader.has_errors());
  REQUIRE(hmaps == hmaps2);
}

TEST_CASE("DataFrames", "[JSON]") {
  std::vector<uint64_t> data = {1, 2, 3};
  std::stringstream ss;
  JSONWriter writer(ss);
  writer << data;

  std::vector<uint64_t> data2;
  JSONReader reader(ss);
  reader >> data2;
  REQUIRE(!reader.has_errors());
  REQUIRE(data2 == data);
  // write_data_frames(std::cout, format3, data3);
}

TEST_CASE("ChipFrames", "[JSON]") {
  std::vector<ChipFrame> data = {ChipFrame::data(1), ChipFrame::service(2), ChipFrame::data(3)};
  std::stringstream ss;
  JSONWriter writer(ss);
  writer << data;

  std::vector<ChipFrame> data2;
  JSONReader reader(ss);
  reader >> data2;
  REQUIRE(!reader.has_errors());
  REQUIRE(data2 == data);
}
