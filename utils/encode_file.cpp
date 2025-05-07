#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/OutputCallbacks.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: encode_file <input_file>" << std::endl;
    return 1;
  }

  Options opt;
  EncoderOptions enc_opt;
  PrintOutputCallback cb(true, false);
  EncCore core(opt, cb, enc_opt);

  std::ifstream input_file(argv[1]);
  if (!input_file) {
    std::cerr << "Error: Could not open file " << argv[1] << std::endl;
    return 1;
  }

  return 0;
}
