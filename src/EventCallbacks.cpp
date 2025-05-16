#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/print_utils.hpp"

namespace itksw::itkpix::endec {

// MultiEventCallback

MultiEventCallback::MultiEventCallback(
    std::vector<std::shared_ptr<itk::itkpix::endec::intf::EventCallback>> callbacks
) : callbacks_(std::move(callbacks)) {}

void MultiEventCallback::add_callback
    (const std::shared_ptr<itk::itkpix::endec::intf::EventCallback>& callback) {
    callbacks_.emplace_back(callback);
}

void MultiEventCallback::evt_init(uint8_t tag) {
    for (auto& callback : callbacks_) {
        callback->evt_init(tag);
    }
}

void MultiEventCallback::evt_next(uint8_t tag) {
    for (auto& callback : callbacks_) {
        callback->evt_next(tag);
    }
}

void MultiEventCallback::evt_done() {
    for (auto& callback : callbacks_) {
        callback->evt_done();
    }
}

void MultiEventCallback::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
    for (auto& callback : callbacks_) {
        callback->add_hit(col, row, tot);
    }
}

void MultiEventCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    for (auto& callback : callbacks_) {
        callback->add_hmap(qcol, qrow, hmap, tots);
    }
}

void MultiEventCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    for (auto& callback : callbacks_) {
        callback->add_qcore(qcol, qrow, qtot);
    }
}

uint8_t MultiEventCallback::on_error(itk::itkpix::endec::EventError error) {
    uint8_t result = 0;
    for (auto& callback : callbacks_) {
        result |= callback->on_error(error);
    }
    return result;
}

// HitMapCallback

HitMapCallback::HitMapCallback(HitMap& map) : map_(map) {}

void HitMapCallback::evt_init(uint8_t tag) {}
void HitMapCallback::evt_next(uint8_t tag) {}
void HitMapCallback::evt_done() {}

void HitMapCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
  assert(false);  // Unimplemented
}
void HitMapCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
  assert(false);  // Unimplemented
}
uint8_t HitMapCallback::on_error(itk::itkpix::endec::EventError error) {
  std::cout << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
  assert(false); // Unimplemented
  return 0;
}

// JSONEventCallback

JSONEventCallback::JSONEventCallback
    (JSONEventCallbackMode mode, std::ostream& out, std::ostream& err_stream)
    : mode_(mode), out_(JSONWriter(out)), err_stream_(err_stream) {
    if (mode == JSONEventCallbackMode::Hitmaps) {
        out_ << FILETYPE_HITMAPS;
    }
    else if (mode == JSONEventCallbackMode::Events) {
        out_ << FILETYPE_EVENTS;
    }
    else if (mode == JSONEventCallbackMode::ChipEvents) {
        out_ << FILETYPE_CHIP_EVENTS;
    }
}

void JSONEventCallback::evt_init(uint8_t tag) {
    cur_info_.tag = tag;
    cur_hitmap_ = HitMap();
}

void JSONEventCallback::evt_next(uint8_t tag) {
    cur_info_.tag = tag;
    cur_hitmap_ = HitMap();
}

void JSONEventCallback::evt_done() {
    if (mode_ == JSONEventCallbackMode::Hitmaps) {
        out_ << cur_hitmap_;
    }
    else if (mode_ == JSONEventCallbackMode::Events) {
        out_ << Event{cur_info_, HitVec(cur_hitmap_)};
    }
    else if (mode_ == JSONEventCallbackMode::ChipEvents) {
        out_ << ChipEvent::event(Event{cur_info_, HitVec(cur_hitmap_)});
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

uint8_t JSONEventCallback::on_error(itk::itkpix::endec::EventError error) {
    err_stream_ << "JSONEventCallback: " << evt_error_to_string(error) << std::endl;
    return 0;
}

void JSONEventCallback::write_service_frame(const ServiceFrame& service) {
    // Doesn't fit the other modes
    assert(mode_ == JSONEventCallbackMode::ChipEvents);
    out_ << ChipEvent::service(service);
}

// PrintCallback

void PrintEventCallback::evt_init(uint8_t tag) {
    std::cout << "evt_init(" << tag << ")" << std::endl;
}

void PrintEventCallback::evt_next(uint8_t tag) {
    std::cout << "evt_next(" << tag << ")" << std::endl;
}

void PrintEventCallback::evt_done() {
    std::cout << "evt_done()" << std::endl;
}

void PrintEventCallback::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
    std::cout << "add_hit(" << col << "," << row << "," << tot << ")" << std::endl;
}

void PrintEventCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    std::cout << "add_hmap(qcol=" << qcol << ",qrow=" << qrow
        << ",hmap=" << HexFmt(hmap, 16) << ",tots=" << HexFmt(tots) << ")" << std::endl;
}

void PrintEventCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    std::cout << "add_qcore(qcol=" << qcol << ",qrow=" << qrow
        << ",qtot=" << HexFmt(qtot) << ")" << std::endl;
}

uint8_t PrintEventCallback::on_error(itk::itkpix::endec::EventError error) {
    std::cout << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
    return 0;
}

}
