#include <CLI/CLI.hpp>

#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/OutputCallbacks.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  // Read arguments
  CLI::App app{"ITkPix file encoder"};
  std::string format_file_path;
  std::string input_file_path;
  int chip_id = -1;
  app.add_option("format_file", format_file_path, "Path to format file")
    ->required()
    ->check(CLI::ExistingFile);
  app.add_option("input_file", input_file_path, "Path to input file (events/hitmaps)")
    ->check(CLI::ExistingFile);
  app.add_option("--id", chip_id, "Sets the chip ID for operations requiring it");
  CLI11_PARSE(app, argc, argv);
  
  // Read format
  std::optional<DataFormat> maybe_fmt = read_format_file(format_file_path);
  if (!maybe_fmt.has_value()) {
    return 1;
  }
  DataFormat format = maybe_fmt.value();

  // Read chip id if required
  if (format.options.en_chip_id && chip_id < 0) {
    std::cerr << "Error: enable chip id is set to true, require chip id" << std::endl;
    return 2;
  }
  else {
    chip_id = 0; // should not be used
  }

  // Prepare options
  Options opt = format.options;
  EncoderOptions enc_opt {
    .enable_tag = format.includes_tag,
    .chip_type = format.chip_type,
    .chip_id = static_cast<uint8_t>(chip_id)
  };

  // Read input file
  std::optional<JSONFileHandle> maybe_handle = open_file_or_stdin
    ( input_file_path
    , {FILETYPE_HITMAPS, FILETYPE_EVENTS}
    );
  if (!maybe_handle.has_value()) {
    return 3;
  }
  JSONFileHandle handle = std::move(maybe_handle.value());
  std::unique_ptr<JSONReader> reader = std::move(handle.reader);

  if (handle.type == FILETYPE_HITMAPS) {
    enc_opt.enable_tag = false;
    format.includes_tag = false;
  }

  JSONOutputCallback cb(std::cout, std::cerr, format);
  EncCore core(opt, cb, enc_opt);

  if (handle.type == FILETYPE_HITMAPS) {
    HitVec vec;
    while (reader->read_hitvec(vec)) {
      core.initialize();
      core.evt_init(0);
      vec.reorder_by_qcore(); // add_hit can't reverse in QROW
      for (auto& hit : vec.hits) {
        core.add_hit(hit.col, hit.row, hit.tot);
      }
      core.evt_done();
      core.finalize();
    }
  }
  else if (handle.type == FILETYPE_EVENTS) {
    Event evt;
    while (reader->read_event(evt)) {
      core.initialize();
      core.evt_init(evt.tag);
      evt.hits.reorder_by_qcore(); // add_hit can't reverse in QROW
      for (const auto& hit : evt.hits.hits) {
        core.add_hit(hit.col, hit.row, hit.tot);
      }
      core.evt_done();
      core.finalize();
    }
  }

  if (reader->has_errors()) {
    reader->print_errors(std::cerr, "reading input");
    return 4;
  }

  return 0;
}
