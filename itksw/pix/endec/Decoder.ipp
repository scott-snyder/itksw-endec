namespace itksw::pix::endec {

Decoder::Decoder(intf::Options opt, ChipType type, uint8_t chip_id_filter)
  : core_(opt, cb_, nullptr, type) {
  core_.set_chip_id_filter(chip_id_filter);
}

void Decoder::initialize() {
  core_.initialize();
}

void Decoder::finalize() {
  core_.finalize();
}

void Decoder::decode(uint64_t data) {
  // core_.decode(data);
}

void Decoder::decode(std::span<const uint64_t> buff64) {
  core_.decode(buff64);
}

void Decoder::decode(std::span<const uint8_t> buff8) {
  core_.decode(buff8);
}

const std::vector<HitVec>& Decoder::get_hitvecs() {
  return cb_.get_hitvecs();
}

const std::vector<intf::EventError>& Decoder::get_errors() {
  return cb_.get_errors();
}

void Decoder::clear() {
  cb_.clear();
}
  
}
