/*!
 * @file enccore.hpp
 * @brief Templates for ITkPix Encoder Corei factory.
 */

#pragma once

#include "itksw/pix/endec/intf/EncCore.hpp"

namespace itksw::pix::endec {
namespace factory {

  /// @struct EncCore
  /// @brief Constructor for EncCore.
  struct EncCore {
  
    /// @brief Constructor.
    /// @param opt - options for encoder
    /// @param cb_out - reference to output callback
    /// @result - pointer to EncCore
    inline auto operator()(intf::Options opt, intf::OutputCallback& cb_out) { return func(opt, cb_out); }
  
    /// @brief Create EncCore maker.
    /// @tparam Implementation of EncCore ubterface.
    template<typename T>
    static inline EncCore make() {
      EncCore maker;
      maker.func = [](intf::Options opt, intf::OutputCallback& cb_out) -> auto { return new T(opt, cb_out); };
      return maker;
    }
  
    std::function<intf::EncCore* (intf::Options opt, intf::OutputCallback& cb_out)> func;
  };
  
} // factory
}
