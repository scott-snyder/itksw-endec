#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <iostream>
#include <fstream>
#include <sstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  DataFormat fmt{};
  write_format(std::cout, fmt);

  return 0;
}
