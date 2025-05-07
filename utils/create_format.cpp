#include "itkpix-endec/data_utils.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  if (argc < 1) {
    std::cerr << "Usage: create_format [Options]" << std::endl;
    std::cerr << "Options:" << std::endl;
    print_parse_options_help(std::cerr);
    return 1;
  }

  Options opt = parse_options(argv, argc);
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

  // std::cout << "-----" << std::endl;

  // std::vector<HitMap> hmaps = {
  //   HitMap(HitVec({{1,2,3}, {2,3,4}})),
  //   HitMap(HitVec({{5,6,7}, {7,8,9}}))
  // };
  // write_hitmaps(std::cout, hmaps);

  return 0;
}
