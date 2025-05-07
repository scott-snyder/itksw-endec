#define CATCH_CONFIG_MAIN

#include "catch2/catch_test_macros.hpp"
#include "itkpix-endec/json_serdes.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

TEST_CASE("HitVec", "[JSON]") {
  std::vector<HitVec> vecs = {
    HitVec({{1,2,3}, {2,3,4}}),
    HitVec({{5,6,7}, {7,8,9}})
  };
  std::stringstream ss;
  write_hitvecs(ss, vecs);
  std::cout << ss.str();

  std::vector<HitVec> vecs2 = {};
  auto res = read_hitvecs(ss, vecs2);
  REQUIRE(res);
  REQUIRE(vecs2 == vecs);
  // write_hitvecs(std::cout, vec2);
}

TEST_CASE("HitMap", "[JSON]") {
  std::vector<HitMap> hmaps = {
    HitMap(HitVec({{1,2,3}, {2,3,4}})),
    HitMap(HitVec({{5,6,7}, {7,8,9}}))
  };
  std::stringstream ss;
  write_hitmaps(ss, hmaps);
  // std::cout << ss.str();

  std::vector<HitMap> hmaps2;
  auto res = read_hitmaps(ss, hmaps2);
  REQUIRE(res);
  REQUIRE(hmaps == hmaps2);
  // write_hitmaps(std::cout, hmaps2);
}

TEST_CASE("DataFrames", "[JSON]") {
  std::vector<uint64_t> data = {
    1,2,3
  };
  std::stringstream ss;
  write_data_frames(ss, DataFormat{}, data);
  // std::cout << ss.str() << std::endl;

  DataFormat format;
  std::vector<uint64_t> data2;
  auto res = read_data_frames(ss, format, data2);
  REQUIRE(res);
  REQUIRE(data2 == data);
  // write_data_frames(std::cout, format3, data3);
}

TEST_CASE("ChipFrames", "[JSON]") {
  std::vector<ChipFrame> data = {
    ChipFrame::data(1), ChipFrame::service(2), ChipFrame::data(3)
  };
  std::stringstream ss;
  write_chip_frames(ss, DataFormat{}, data);
  // std::cout << ss4.str() << std::endl;

  DataFormat format;
  std::vector<ChipFrame> data2;
  auto res = read_chip_frames(ss, format, data2);
  REQUIRE(res);
  REQUIRE(data2 == data);
  // write_chip_frames(std::cout, format4, data4);
}
