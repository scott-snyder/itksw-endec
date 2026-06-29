/*!
 * @file enccore.hpp
 * @brief Templates for ITkPix Encoder Core concept.
 */

#pragma once

#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/outcallback.hpp"

namespace itksw::pix::endec {

namespace concepts {

template <typename T>
concept EncCore = std::constructible_from<T, intf::Options, typename T::OutputCallback&> and  // (opt, cb_out)
                  std::destructible<T> and requires(T self) {
                      { self.initialize() } -> std::same_as<void>;
                      { self.finalize() } -> std::same_as<void>;
                  } and requires(T self, uint8_t tag) {
                      { self.evt_init(tag) } -> std::same_as<void>;
                  } and requires(T self) {
                      { self.evt_done() } -> std::same_as<void>;
                  } and requires(T self, uint16_t col, uint16_t row, uint16_t tot) {
                      { self.add_hit(col, row, tot) } -> std::same_as<void>;
                  } and requires(T self, uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
                      { self.add_hmap(qcol, qrow, hmap, tots) } -> std::same_as<void>;
                  } and requires(T self, uint8_t qcol, uint8_t qrow, uint64_t qtot) {
                      { self.add_qcore(qcol, qrow, qtot) } -> std::same_as<void>;
                  };

}  // namespace concepts
}  // namespace itksw::pix::endec
