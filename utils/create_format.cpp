#include "pix/endec/intf/endec.hpp"
#include "pix/endec/json_serdes.hpp"

#include <iostream>

using namespace itksw::pix::endec;
using namespace itksw::pix::endec; // interface

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  DataFormat fmt{};
  JSONWriter writer(std::cout);
  writer.write_filetype(FILETYPE_FORMAT);
  writer.write_format(fmt);

  return 0;
}
