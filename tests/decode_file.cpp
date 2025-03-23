#include <fstream>
#include <iostream>
#include <optional>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/data_utils.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec;  // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: decode_file <input_file> [Options]" << std::endl;
    std::cerr << "Options:" << std::endl;
    print_parse_options_help(std::cerr);
    std::cerr << "\t--data_only (default off)\n" << std::endl;
    return 1;
  }

  bool data_only = cmd_option_exists(argv, argv + argc, "--data_only");

  Options opt = parse_options(argv, argc);
  PrintEventCallback cb;
  DecCore core(opt, cb);

  std::ifstream input_file(argv[1]);
  if (!input_file) {
    std::cerr << "Error: Could not open file " << argv[1] << std::endl;
    return 1;
  }

  std::cout << "initialize()" << std::endl;
  std::string line;
  if (data_only) {
    while (std::getline(input_file, line)) {
      uint64_t value = std::stoull(line, nullptr, 16);
      core.decode(value);
    }
  }
  else {
    while (std::getline(input_file, line)) {
      call_deccore(core, line);
    }
  }
  std::cout << "finalize()" << std::endl;

  return 0;
}