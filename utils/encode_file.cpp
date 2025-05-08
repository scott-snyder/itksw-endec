#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/OutputCallbacks.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/cli.hpp"
#include "itkpix-endec/print_utils.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  if (argc < 3) {
    std::cerr << "Usage: encode_file <format file> <events/hitmaps file> [--id <chip id>]" << std::endl;
    return 1;
  }

  // Read format
  std::ifstream format_file(argv[1]);
  if (!format_file) {
    std::cerr << "Error: could not open format file " << argv[1] << std::endl;
    return 2;
  }
  JSONFileType format_type;
  DataFormat format;
  JSONReader format_reader(format_file);
  format_reader >> format_type >> format;
  if (!format_reader) {
    format_reader.print_errors(std::cerr, "encode file");
    return 3;
  }

  // Read chip id if required
  int chip_id = 0;
  char* id_cstr = get_cmd_option(argv, argv+argc, "--id");
  if (format.options.en_chip_id && !id_cstr) {
    std::cerr << "Error: enable chip id is set to true, require chip id" << std::endl;
    return 4;
  }
  if (id_cstr) {
    std::string id_str(id_cstr);
    chip_id = std::stoi(id_str);
    assert(chip_id <= 15);
  }

  // Prepare options
  Options opt = format.options;
  EncoderOptions enc_opt {
    .enable_tag = format.includes_tag,
    .chip_type = format.chip_type,
    .chip_id = static_cast<uint8_t>(chip_id)
  };

  // Read input file
  std::ifstream input_file(argv[2]);
  if (!input_file) {
    std::cerr << "Error: could not open file " << argv[2] << std::endl;
    return 5;
  }
  JSONReader in(input_file);

  JSONFileType type;
  if (!in.read_filetype(type)) {
    std::cerr << "Error: could not read header" << std::endl;
    return 6;
  }
  if (type != FILETYPE_HITMAPS) {
    std::cerr << "Error: invalid input type '" << type << "'" << std::endl;
    return 7;
  }

  if (type == FILETYPE_HITMAPS) {
    enc_opt.enable_tag = false;
    format.includes_tag = false;
  }

  std::vector<HitVec> vecs;
  if (!in.read_hitvecs(vecs)) {
    in.print_errors(std::cerr, "reading hitmaps");
    return 8;
  }
  
  JSONWriter writer(std::cout);
  JSONOutputCallback cb(writer, std::cerr, format);
  EncCore core(opt, cb, enc_opt);

  for (auto& vec : vecs) {
    core.initialize();
    core.evt_init(0);
    for (auto& hit : vec.hits) {
      core.add_hit(hit.col, hit.row, hit.tot);
    }
    core.evt_done();
    core.finalize();
  }

  return 0;
}
