#include <CLI/CLI.hpp>

#include <fstream>
#include <iostream>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/PrintTokenOutput.hpp"
#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/ServiceFrame.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec;  // interface

int main(int argc, char** argv) {
  // READ ARGUMENTS
  
  CLI::App app{"ITkPix file decoder"};
  std::string input_file;
  bool pretty_print = false;
  // Optional positional argument
  app.add_option("input_file", input_file, "Path to input file");
  // Optional flag
  app.add_flag("--pretty-print", pretty_print, "Enable pretty-printing of output");
  CLI11_PARSE(app, argc, argv);

  std::unique_ptr<JSONReader> reader;
  std::unique_ptr<std::ifstream> stream;
  if (input_file.empty()) {
    reader = std::make_unique<JSONReader>(std::cin);
  }
  else {
    stream = std::make_unique<std::ifstream>(input_file);
    if (!stream) {
      std::cerr << "Error: Could not open file " << argv[1] << std::endl;
      return 2;
    }
    reader = std::make_unique<JSONReader>(*stream);
  }

  DataFormat format;
  JSONFileType type;
  *reader >> type >> format;
  if (!*reader) {
    reader->print_errors(std::cerr, "decode file, reading header");
    return 3;
  }

  if (type != FILETYPE_DATA_FRAMES && type != FILETYPE_CHIP_FRAMES) {
    std::cerr << "decode_file only supports dataframes or chipframes" << std::endl;
    return 4;
  }

  // PREPARE CALLBACK

  // Attach callbacks
  MultiEventCallback cb({});
  PrintTokenOutput token_printer;
  TokenOutput* token_out = nullptr;
  std::shared_ptr<JSONEventCallback> json_cb;
  JSONEventCallbackMode cb_mode =
      type == FILETYPE_DATA_FRAMES ? JSONEventCallbackMode::Hitmaps
      : JSONEventCallbackMode::ChipEvents;
  json_cb = std::make_shared<JSONEventCallback>(cb_mode, std::cout, std::cerr);
  cb.add_callback(json_cb);
  if (pretty_print) {
    token_out = &token_printer;
  }
  // cb.add_callback(std::make_shared<PrintEventCallback>());

  Options opt = format.options;
  DecCore core(opt, cb, token_out);

  // DECODE
  
  core.initialize();

  if (type == FILETYPE_DATA_FRAMES) {
    uint64_t data;
    while (reader->read_data_frame(data)) {
      core.decode(data);
    }
  }
  else if (type == FILETYPE_CHIP_FRAMES) {
    ChipFrame cframe;
    while(reader->read_chip_frame(cframe)) {
      if (cframe.is_service) {
        ServiceFrame service = decode_service_frame(cframe.frame);
        json_cb->write_service_frame(service);
      }
      else { // data
        core.decode(cframe.frame);
      }
    }
  }

  core.finalize();
  if (reader->has_errors()) {
    reader->print_errors(std::cerr, "reading data");
  }

  if (pretty_print) {
    std::cout << std::endl;
  }

  return 0;
}
