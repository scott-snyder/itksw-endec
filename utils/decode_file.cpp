#include <fstream>
#include <iostream>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec;  // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: decode_file <input_file>" << std::endl;
    return 1;
  }

  std::ifstream input_file(argv[1]);
  if (!input_file) {
    std::cerr << "Error: Could not open file " << argv[1] << std::endl;
    return 2;
  }
  JSONReader reader(input_file);

  DataFormat format;
  JSONFileType type;
  reader >> type >> format;
  if (!reader) {
    reader.print_errors(std::cerr, "decode file, reading header");
    return 3;
  }

  // Options opt;
  // PrintEventCallback cb;
  // DecCore core(opt, cb);


  return 0;
}
