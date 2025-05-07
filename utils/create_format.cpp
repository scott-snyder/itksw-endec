#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <iostream>
#include <fstream>
#include <sstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  if (argc < 1) {
    std::cerr << "Usage: create_format [Options]" << std::endl;
    return 1;
  }

  Options opt;
  DataFormat fmt{.chiptype = ChipType::RD53C, .options = opt};
  write_format(std::cout, fmt);

  std::cout << "-----" << std::endl;

  std::vector<HitVec> vecs = {
    HitVec({{1,2,3}, {2,3,4}}),
    HitVec({{5,6,7}, {7,8,9}})
  };
  std::stringstream ss;
  write_hitvecs(ss, vecs);
  std::cout << ss.str();

  std::vector<HitVec> vec2 = {};
  auto res = read_hitvecs(ss, vec2);
  if (!res) {
    std::cout << res.error_msg;
  }
  write_hitvecs(std::cout, vec2);

  std::cout << "-----" << std::endl;

  std::vector<HitMap> hmaps = {
    HitMap(HitVec({{1,2,3}, {2,3,4}})),
    HitMap(HitVec({{5,6,7}, {7,8,9}}))
  };
  std::stringstream ss2;
  write_hitmaps(ss2, hmaps);
  std::cout << ss2.str();

  std::vector<HitMap> hmaps2;
  auto res2 = read_hitmaps(ss2, hmaps2);
  if (!res2) {
    std::cout << res.error_msg;
  }
  write_hitmaps(std::cout, hmaps2);

  std::cout << "-----" << std::endl;
  
  std::vector<uint64_t> data = {
    1,2,3
  };
  std::stringstream ss3;
  write_data_frames(ss3, fmt, data);
  std::cout << ss3.str() << std::endl;

  DataFormat format3;
  std::vector<uint64_t> data3;
  auto res3 = read_data_frames(ss3, format3, data3);
  if (!res3) {
    std::cout << res3.error_msg << std::endl;
  }
  write_data_frames(std::cout, format3, data3);

  std::cout << "-----" << std::endl;
  
  std::vector<ChipFrame> frames = {
    ChipFrame::data(1), ChipFrame::service(2), ChipFrame::data(3)
  };
  std::stringstream ss4;
  write_chip_frames(ss4, fmt, frames);
  std::cout << ss4.str() << std::endl;

  DataFormat format4;
  std::vector<ChipFrame> data4;
  auto res4 = read_chip_frames(ss4, format4, data4);
  if (!res4) {
    std::cout << res4.error_msg << std::endl;
  }
  write_chip_frames(std::cout, format4, data4);

  return 0;
}
