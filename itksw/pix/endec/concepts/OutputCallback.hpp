#pragma once

/*!
 *  @file outcallback.hpp
 *  @brief Interfaces for ITkPix encoder output callback concepts.
 */

#include "itksw/pix/endec/intf/errors.hpp"

namespace itksw::pix::endec {

namespace concepts {

template <typename T>
concept OutputCallback = std::destructible<T> and requires(T self) {
    { self.out_init() } -> std::same_as<void>;
    { self.out_done() } -> std::same_as<void>;
} and requires(T self, uint64_t data) {
    { self.out_data(data) } -> std::same_as<void>;
} and requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
};

template <typename T>
concept StreamCallback = std::destructible<T> and requires(T self) {
    { self.stream_init() } -> std::same_as<void>;
    { self.stream_done() } -> std::same_as<void>;
} and requires(T self, uint64_t data, uint8_t num) {
    { self.stream_bits(data, num) } -> std::same_as<void>;
} and requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
};

}  // namespace concepts
}  // namespace itksw::pix::endec
