/*!
 * @file deccore.hpp
 * @brief Templates for ITkPix Decoder Core wrapper
 */

#pragma once

#include "itksw/pix/endec/intf/DecCore.hpp"

namespace itksw::pix::endec {

namespace wrap {

template <typename T>
class DecCore : public intf::DecCore {
 public:
  using EventCallback = T::EventCallback;

  DecCore(intf::Options opt, EventCallback& cb_evt) : impl(opt, cb_evt) {}

  void initialize() override { impl.initialize(); }
  void finalize() override { impl.finalize(); }
  void decode(uint64_t data) override { impl.decode(data); }
  // void decode(const uint8_t *buff, size_t size) override { impl.decode(buff, size); }
  // void decode(const uint64_t *buff64, size_t size64) override { impl.decode(buff64, size64); }
  void decode(const std::span<const uint8_t> buff) override { impl.decode(buff.data(), buff.size()); }
  void decode(const std::span<const uint64_t> buff64) override { impl.decode(buff64.data(), buff64.size()); }

  T impl;
};

}  // namespace wrap
}  // namespace itksw::pix::endec