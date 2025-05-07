#include <fstream>
#include <iostream>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec;  // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: decode_file <input_file> [Options]" << std::endl;
    return 1;
  }

  Options opt;
  PrintEventCallback cb;
  DecCore core(opt, cb);

  std::ifstream input_file(argv[1]);
  if (!input_file) {
    std::cerr << "Error: Could not open file " << argv[1] << std::endl;
    return 1;
  }

  return 0;
}
