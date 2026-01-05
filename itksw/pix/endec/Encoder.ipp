namespace itksw::pix::endec {

Encoder::Encoder(intf::Options opt, EncoderOptions enc_opt) : core_(opt, *this, enc_opt) {}

void Encoder::initialize() { core_.initialize(); }

void Encoder::finalize() { core_.finalize(); }

void Encoder::encode(uint8_t tag, const HitMap &hmap) {
  core_.evt_init(tag);
  ItkChip::iterate_by_q_core([&](int col, int row) {
    if (hmap(col, row) != ZERO_TOT) {
      core_.add_hit(col, row, hmap(col, row));
    }
  });
  core_.evt_done();
}

void Encoder::encode(uint8_t tag, const HitVec& hvec) {
  encode(tag, hvec.hits);
}

void Encoder::encode(uint8_t tag, const std::vector<Hit> &hvec) {
  core_.evt_init(tag);
  std::vector<Hit> sorted_hvec = hvec;
  std::sort(sorted_hvec.begin(), sorted_hvec.end(), [](Hit &a, Hit &b) { return a.get_row() < b.get_row(); });
  for (auto hit : sorted_hvec) {
    core_.add_hit(hit.get_col(), hit.get_row(), hit.get_tot());
  }
  core_.evt_done();
}

// virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;


const std::vector<uint64_t>& Encoder::get_data() {
  return data_;
}

const std::vector<intf::OutputError>& Encoder::get_errors() {
  return errors_;
}

void Encoder::clear() {
  data_.clear();
  errors_.clear();
}

// Implement output callback interface

void Encoder::out_init() {}

void Encoder::out_done() {}

void Encoder::out_data(uint64_t data) {
  data_.push_back(data);
}

uint8_t Encoder::on_error(intf::OutputError error) {
  errors_.push_back(error);
  return 0;
}

}  // namespace itksw::pix::endec
