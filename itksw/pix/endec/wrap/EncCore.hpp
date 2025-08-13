/*!
 * @file enccore.hpp
 * @brief Templates for ITkPix Encoder Corei wrapper.
 */

#pragma once

#include "itksw/pix/endec/intf/EncCore.hpp"

namespace itksw::pix::endec {
namespace wrap {

template <typename T>
class EncCore : public intf::EncCore {
 public:
  using OutputCallback = T::OutputCallback;

  EncCore(intf::Options opt, OutputCallback& cb_out) : impl(opt, cb_out) {}

  void initialize() override { impl.initialize(); }
  void finalize() override { impl.finalize(); }
  void evt_init(uint8_t tag) override { impl.evt_init(tag); }
  void evt_next(uint8_t tag) override { impl.evt_next(tag); }
  void evt_done() override { impl.evt_done(); }
  void add_hit(uint16_t col, uint16_t row, uint16_t tot) override { impl.add_hit(col, row, tot); }
  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    impl.add_hmap(qcol, qrow, hmap, tots);
  }
  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override { impl.add_qcore(qcol, qrow, qtot); }

  T impl;
};

}  // namespace wrap
}  // namespace itksw::pix::endec
