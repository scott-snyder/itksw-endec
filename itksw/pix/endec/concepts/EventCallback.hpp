#pragma once

#include <concepts>

#include "itksw/pix/endec/intf/errors.hpp"

namespace itksw::pix::endec {

namespace concepts {

template <typename T>
concept EventErrorCallback = requires(T self, intf::EventError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
};

template <typename T>
concept EventCallback = std::destructible<T> and EventErrorCallback<T> and requires(T self, uint8_t tag) {
    { self.evt_init(tag) } -> std::same_as<void>;
    { self.evt_next(tag) } -> std::same_as<void>;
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
