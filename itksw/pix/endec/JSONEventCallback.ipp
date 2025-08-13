#pragma once
namespace itksw::pix::endec {
JSONEventCallback::JSONEventCallback(JSONEventCallbackMode mode, std::ostream& out, std::ostream& err_stream)
    : mode_(mode), out_(JSONWriter(out)), err_stream_(err_stream) {
  if (mode == JSONEventCallbackMode::Hitmaps) {
    out_ << FILETYPE_HITMAPS;
  } else if (mode == JSONEventCallbackMode::Events) {
    out_ << FILETYPE_EVENTS;
  } else if (mode == JSONEventCallbackMode::ChipEvents) {
    out_ << FILETYPE_CHIP_EVENTS;
  }
}

void JSONEventCallback::evt_init(uint8_t tag) {
  cur_tag_ = tag;
  cur_hitmap_ = HitMap();
}

void JSONEventCallback::evt_next(uint8_t tag) {
  cur_tag_ = tag;
  cur_hitmap_ = HitMap();
}

void JSONEventCallback::evt_done() {
  if (mode_ == JSONEventCallbackMode::Hitmaps) {
    out_ << cur_hitmap_;
  } else if (mode_ == JSONEventCallbackMode::Events) {
    out_ << Event{cur_tag_, HitVec(cur_hitmap_)};
  } else if (mode_ == JSONEventCallbackMode::ChipEvents) {
    out_ << ChipEvent::event(Event{cur_tag_, HitVec(cur_hitmap_)});
  }

  if (out_.has_errors()) {
    out_.print_errors(err_stream_, "JSONEventCallback");
    out_.clear_errors();
  }
}

void JSONEventCallback::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
  cur_hitmap_.set_hit(col, row, tot);
}

void JSONEventCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
  (void)qcol;
  (void)qrow;
  (void)hmap;
  (void)tots;
  assert(false);
}

void JSONEventCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
  cur_hitmap_.set_qcore(qcol, qrow, qtot);
}

uint8_t JSONEventCallback::on_error(intf::EventError error) {
  err_stream_ << "JSONEventCallback: " << evt_error_to_string(error) << std::endl;
  return 0;
}
void JSONEventCallback::write_service_frame(const ServiceFrame& service) {
  // Doesn't fit the other modes
  assert(mode_ == JSONEventCallbackMode::ChipEvents);
  out_ << ChipEvent::service(service);
}

}  // namespace itksw::pix::endec
