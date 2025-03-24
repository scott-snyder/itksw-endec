#include "itkpix-endec/data_utils.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/OutputCallbacks.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <iostream>
#include <fstream>
#include <optional>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: encode_file <input_file> [Options]" << std::endl;
    std::cerr << "Options:" << std::endl;
    print_parse_options_help(std::cerr);
    print_parse_enc_options_help(std::cerr);
    std::cerr << "\t--data_only (default off)\n" << std::endl;
    // std::cerr << "\t--roundtrip (default off)\n" << std::endl;
    return 1;
  }

  bool data_only = cmd_option_exists(argv, argv+argc, "--data_only");
  // bool roundtrip = cmd_option_exists(argv, argv+argc, "--roundtrip");
  bool roundtrip = true;

  Options opt = parse_options(argv, argc);
  EncoderOptions enc_opt = parse_enc_options(argv, argc);
  PrintOutputCallback cb(data_only, roundtrip);
  EncCore core(opt, cb, enc_opt);

  std::ifstream input_file(argv[1]);
  if (!input_file) {
    std::cerr << "Error: Could not open file " << argv[1] << std::endl;
    return 1;
  }

  std::string line;
  while (std::getline(input_file, line)) {
    call_enccore(core, line);
  }

  return 0;
}