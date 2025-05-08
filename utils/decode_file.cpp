#include <fstream>
#include <iostream>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/PrintTokenOutput.hpp"
#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/cli.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec;  // interface

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: decode_file <input_file> [--pretty-print]" << std::endl;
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

  if (type != FILETYPE_DATAFRAMES) {
    std::cerr << "decode_file only supports dataframes" << std::endl;
    return 4;
  }

  // Attach callbacks
  MultiEventCallback cb({});
  PrintTokenOutput token_printer;
  TokenOutput* token_out = nullptr;
  bool pretty_print = cmd_option_exists(argv, argv+argc, "--pretty-print");
  if (pretty_print) {
    token_out = &token_printer;
  }
  else {
    auto json_cb_ptr = std::make_shared<JSONEventCallback>(std::cout, std::cerr);
    cb.add_callback(json_cb_ptr);
  }

  Options opt = format.options;
  DecCore core(opt, cb, token_out);

  core.initialize();
  uint64_t data;
  while (reader.read_data_frame(data)) {
    core.decode(data);
  }
  core.finalize();
  if (reader.has_errors()) {
    reader.print_errors(std::cerr, "reading data");
  }

  if (pretty_print) {
    std::cout << std::endl;
  }

  return 0;
}
