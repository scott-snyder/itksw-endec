#include <iostream>

#include "itksw/pix/endec/json_serdes.hpp"

using namespace itksw::pix::endec;

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  DataFormat fmt{};
  JSONWriter writer(std::cout);
  writer.write_filetype(FILETYPE_FORMAT);
  writer.write_format(fmt);

  return 0;
}
