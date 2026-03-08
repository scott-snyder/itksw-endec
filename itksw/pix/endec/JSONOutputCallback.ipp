namespace itksw::pix::endec {

// JSONOutputCallback

JSONOutputCallback::JSONOutputCallback(std::ostream& out, std::ostream& err_stream, const DataFormat& format)
    : out_(JSONWriter(out)), err_stream_(err_stream) {
  out_ << FILETYPE_DATA_FRAMES << format;
}

void JSONOutputCallback::out_init() {}

void JSONOutputCallback::out_done() {}

void JSONOutputCallback::out_data(uint64_t data) {
  out_ << data;
  if (out_.has_errors()) {
    out_.print_errors(err_stream_, "JSONOutputCallback");
  }
}

uint8_t JSONOutputCallback::on_error(intf::OutputError error) {
  err_stream_ << "JSONOutputCallback: " << out_error_to_string(error) << std::endl;
  return 0;
}

}