#include <CLI/CLI.hpp>

#include "itkpix-endec/json_serdes.hpp"
#include "itkpix-endec/Event.hpp"

#include <iostream>
#include <fstream>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main(int argc, char** argv) {
  // Read arguments
  CLI::App app{"Extract hitmaps from events (removing event information)."};
  std::string input_file_path;
  app.add_option("input_file", input_file_path, "Path to input file (events)")
    ->check(CLI::ExistingFile);
  CLI11_PARSE(app, argc, argv);
  
  // Open file or stdin
  std::optional<JSONFileHandle> maybe_handle = open_file_or_stdin
    (input_file_path
    , {FILETYPE_EVENTS}
    );
  if (!maybe_handle.has_value()) {
    return -1;
  }
  JSONFileHandle handle = std::move(maybe_handle.value());
  std::unique_ptr<JSONReader> reader = std::move(handle.reader);

  JSONWriter out(std::cout);
  out << FILETYPE_HITMAPS;

  Event evt;
  while (reader->read_event(evt)) {
    out.write_hitvec(evt.hits);
  }
  if (reader->has_errors()) {
    reader->print_errors(std::cerr, "reading events");
    return -1;  
  }

  return 0;
}
