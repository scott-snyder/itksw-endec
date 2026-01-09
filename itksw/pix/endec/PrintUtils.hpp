#pragma once

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <format>

#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/outcallback.hpp"

namespace itksw::pix::endec {
/**
 * @brief A utility class for printing the different tokens of an ITkPix stream for debugging.
 *
 * @tparam enable Whether debugging output is enabled.
 */
template <bool enable>
struct print {
  void tag(uint64_t value) {
    if constexpr (!enable) return;
    std::cout << BLUE;
    bits(value, 8);
    std::cout << "(" << value << ")" << RESET;
  }
  void internal_tag(uint64_t value) {
    if constexpr (!enable) return;
    std::cout << BLUE;
    bits(value, 11);
    std::cout << "(" << value << ")" << RESET;
  }

  void ccol(uint64_t value) {
    if constexpr (!enable) return;
    std::cout << YELLOW;
    bits(value, 6);
    std::cout << "(" << value << ")" << RESET;
  }
  void qrow(uint64_t value) {
    if constexpr (!enable) return;
    std::cout << GREEN;
    bits(value, 8);
    std::cout << "(" << value << ")" << RESET;
  }
  void hitmap(uint64_t value, size_t length, uint64_t decoded) {
    if constexpr (!enable) return;
    std::cout << RED;
    bits(value, length);
    std::cout << "(";
    bits(decoded, 16);
    std::cout << ")";
    std::cout << RESET;
  }
  void tot(uint64_t value, size_t length) {
    if constexpr (!enable) return;
    std::cout << ORANGE;
    bits(value, length * 4);
    std::cout << "(";
    for (int i = 0; i < length; i++) {
      std::cout << (value >> (i * 4) & 0xf);
      if (i != length - 1) {
        std::cout << ",";
      }
    }
    std::cout << ")" << RESET;
  }
  void ctrl(uint64_t value) {
    if constexpr (!enable) return;
    std::cout << CYAN;
    bits(value >> 1, 1);
    std::cout << MAGENTA;
    bits(value & 1, 1);
    std::cout << RESET;
  }
  void bits(uint64_t value, size_t length) {
    if constexpr (!enable) return;
    for (int i = length - 1; i >= 0; --i) {
      std::cout << ((value >> i) & 1);
    }
  }

 private:
  static inline const std::string RED = "\033[31m";
  static inline const std::string GREEN = "\033[32m";
  static inline const std::string YELLOW = "\033[33m";
  static inline const std::string BLUE = "\033[34m";
  static inline const std::string MAGENTA = "\033[35m";
  static inline const std::string CYAN = "\033[36m";
  static inline const std::string RESET = "\033[0m";
  const std::string ORANGE = "\033[38;5;214m";
};

/**
 * @brief Helper class to write hex numbers C++ style (using <<)
 *
 * @tparam T The type of the value to be written
 */
template <typename T>
class HexFmt {
 public:
  // Constructor allows optional width and prefix toggle
  /**
   * @brief Construct a new HexFmt object which will write the hex rep. of the given value
   *
   * @param value The value to be written
   * @param width The width to be padded to
   * @param showPrefix Show the '0x' prefix
   */
  explicit HexFmt(T value, int width = sizeof(T) * 2, bool showPrefix = false)
      : value_(value), width_(width), show_prefix_(showPrefix) {}

  /**
   * @brief Writes the formatted value to a stream
   */
  friend std::ostream& operator<<(std::ostream& os, const HexFmt& hf) {
    std::ios old_state(nullptr);
    old_state.copyfmt(os);  // save current formatting

    // write value
    os << std::hex << std::setfill('0') << std::setw(hf.width_);
    if (hf.show_prefix_) os << std::showbase << std::internal;
    os << hf.value_;

    os.copyfmt(old_state);  // restore formatting
    return os;
  }

 private:
  T value_;
  int width_;
  bool show_prefix_;
};

inline std::string options_to_string(const intf::Options& opt);
inline std::string out_error_to_string(const intf::OutputError& err);
inline std::string evt_error_to_string(const intf::EventError& evt);
inline std::string dec_state_to_string(const DecState& state);
inline std::string hitmap_to_string(const HitMap& hmap);
inline std::string hitmap_to_string(const HitVec& hvec);

inline void print_buffer(const std::span<const uint64_t> buf);

}  // namespace itksw::pix::endec

#include "PrintUtils.ipp"
