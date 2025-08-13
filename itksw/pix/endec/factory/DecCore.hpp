#pragma once

/*!
 * @file deccore.hpp
 * @brief Templates for ITkPix Decoder Core factory.
 */

#include "itksw/pix/endec/intf/DecCore.hpp"

namespace itksw::pix::endec {
namespace factory {

/// @struct DecCore
/// @brief Constructor for DecCore.
struct DecCore {
  /// @brief Constructor.
  /// @param opt - options for decoder
  /// @param cb_evt - reference to event callback
  /// @param cb_type - callback type: 0 - hit, 1 - hmap
  /// @result - pointer to DecCore
  inline auto operator()(intf::Options opt, intf::EventCallback& cb_evt, int cb_type = 0) {
    return func(opt, cb_evt, cb_type);
  }

  /// @brief Create DecCore maker.
  /// @tparam Implementation of DecCore.
  template <template <int> class T>
  static inline DecCore make() {
    DecCore maker;
    maker.func = [](intf::Options opt, intf::EventCallback& cb_evt, int cb_type) -> auto {
      if (cb_type == 0) return static_cast<intf::DecCore*>(new T<0>(opt, cb_evt));
      if (cb_type == 1) return static_cast<intf::DecCore*>(new T<1>(opt, cb_evt));
      if (cb_type == 2) return static_cast<intf::DecCore*>(new T<2>(opt, cb_evt));
      return static_cast<intf::DecCore*>(nullptr);
    };
    return maker;
  }

  std::function<intf::DecCore*(intf::Options opt, intf::EventCallback& cb_evt, int cb_type)> func;
};

}  // namespace factory
}  // namespace itksw::pix::endec