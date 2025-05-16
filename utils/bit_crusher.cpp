
#include <CLI/CLI.hpp>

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
  CLI::App app{"Reformat endec JSON"};
  std::string input_file;
  app.add_option("input_file", input_file, "Path to input file");
  CLI11_PARSE(app, argc, argv);

  std::optional<JSONFileHandle> maybe_handle = open_file_or_stdin
    (input_file
    , {FILETYPE_DATA_FRAMES, FILETYPE_CHIP_FRAMES}
    );
  if (!maybe_handle.has_value()) {
    return 1;
  }
  JSONFileHandle handle = std::move(maybe_handle.value());
  std::unique_ptr<JSONReader> reader = std::move(handle.reader);

  // DECODE
  
  if (handle.type == FILETYPE_DATA_FRAMES) {
    uint64_t data;
    while (reader->read_data_frame(data)) {
    }
  }
  else if (handle.type == FILETYPE_CHIP_FRAMES) {
    ChipFrame cframe;
    while(reader->read_chip_frame(cframe)) {
      if (cframe.is_service) {
      }
      else { // data
      }
    }
  }

  if (reader->has_errors()) {
    reader->print_errors(std::cerr, "reading data");
  }

  return 0;
}
