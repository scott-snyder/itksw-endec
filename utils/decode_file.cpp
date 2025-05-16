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


  // pointer to the Reader input. Needed because of polymorphism (can be ifstream or stdin/istream)
  std::istream* stream;
  std::ifstream file_stream; // declare outside if so that it doesn't go out of scope
  if (input_file.empty()) {
    stream = &std::cin;
  }
  else {
    file_stream.open(input_file);
    if (!file_stream) {
      std::cerr << "Error: Could not open file " << input_file << std::endl;
      return 2;
    }
    stream = &file_stream;
  }
  JSONReader reader(*stream);

  DataFormat format;
  JSONFileType type;
  reader >> type >> format;
  if (reader.has_errors()) {
    reader.print_errors(std::cerr, "decode file, reading header");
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

  DecCore core(format, cb, token_out);

  // DECODE
  
  core.initialize();

  if (type == FILETYPE_DATA_FRAMES) {
    uint64_t data;
    while (reader.read_data_frame(data)) {
      core.decode(data);
    }
  }
  else if (type == FILETYPE_CHIP_FRAMES) {
    ChipFrame cframe;
    while(reader.read_chip_frame(cframe)) {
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
  if (reader.has_errors()) {
    reader.print_errors(std::cerr, "reading data");
  }

  if (pretty_print) {
    std::cout << std::endl;
  }

  return 0;
}
