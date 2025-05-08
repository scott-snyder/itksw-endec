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
  JSONWriter writer(std::cout);
  writer.write_filetype(FILETYPE_FORMAT);
  writer.write_format(fmt);

  return 0;
}
