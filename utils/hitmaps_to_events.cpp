#include <CLI/CLI.hpp>

#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/Event.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  // Read arguments

  CLI::App app{"Turn hitmaps into events (adding tags)."};
  std::string input_file_path;
  app.add_option("input_file", input_file_path, "Path to input file (events/hitmaps)")
    ->required()
    ->check(CLI::ExistingFile);
  CLI11_PARSE(app, argc, argv);
  
  // Read input file
  std::ifstream input_file(input_file_path);
  if (!input_file) {
    std::cerr << "Error: could not open file " << input_file_path << std::endl;
    return 1;
  }
  JSONReader in(input_file);

  JSONFileType type;
  in >> type;
  if (!in) {
    std::cerr << "Error: could not read header" << std::endl;
    return 2;
  }
  if (type != FILETYPE_HITMAPS) {
    std::cerr << "Error: invalid input type '" << type << "'" << std::endl;
    return 3;
  }

  std::vector<HitVec> vecs;
  if (!in.read_hitvecs(vecs)) {
    in.print_errors(std::cerr, "reading hitmaps");
    return 4;
  }

  JSONWriter out(std::cout);

  out << FILETYPE_EVENTS;
  for (auto& vec : vecs) {
    Event evt {
      .info=EventInfo{0}, // tag 0
      .hits=vec
    };
    out << evt;
  }

  return 0;
}
