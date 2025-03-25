#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/data_utils.hpp"

namespace itksw::itkpix::endec {

// MultiEventCallback

MultiEventCallback::MultiEventCallback(
    std::vector<std::shared_ptr<itk::itkpix::endec::intf::EventCallback>> callbacks
) : callbacks_(std::move(callbacks)) {}

void MultiEventCallback::add_callback
    (std::shared_ptr<itk::itkpix::endec::intf::EventCallback> callback) {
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
void HitMapCallback::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
  map_(col, row) = tot;
}

void HitMapCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
  assert(false);  // Unimplemented
}
void HitMapCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
  assert(false);  // Unimplemented
}
uint8_t HitMapCallback::on_error(itk::itkpix::endec::EventError error) {
  printf("on_error(code=%d, qcol=%d, qrow=%d)", error.code, error.qcol, error.qrow);
  assert(false);
}

// PrintCallback

void PrintEventCallback::evt_init(uint8_t tag) {
    printf("evt_init(%d)\n", tag);
}

void PrintEventCallback::evt_next(uint8_t tag) {
    printf("evt_next(%d)\n", tag);
}

void PrintEventCallback::evt_done() {
    printf("evt_done()\n");
}

void PrintEventCallback::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
  printf("add_hit(%d,%d,%d)\n", col, row, tot);
}

void PrintEventCallback::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
  printf("add_hmap(qcol=%d,qrow=%d,hmap=%x,tots=%lx)\n", qcol, qrow, hmap, tots);
}

void PrintEventCallback::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
  printf("add_qcore(qcol=%d, qrow=%d, qtot=%lx)\n", qcol, qrow, qtot);
}

uint8_t PrintEventCallback::on_error(itk::itkpix::endec::EventError error) {
  printf("on_error(%s)\n", evt_error_to_string(error).c_str());
  return 0;
}

}