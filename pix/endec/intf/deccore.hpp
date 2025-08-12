// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file deccore.hpp
 * @brief Templates for ITkPix Decoder Core.
 */
#pragma once

#include <span>
#include <functional>
#include <concepts>

#include "options.hpp"
#include "evtcallback.hpp"


namespace itksw::pix::endec {

namespace intf {
/**
 * @class DecCore
 * @brief Core decoding interface.
 */
class DecCore {
public:

  /// @brief Destructor.
  virtual ~DecCore() = default;

  /// @brief Initialise decoder core.
  virtual void initialize() = 0;

  /// @brief Finalise decoder core.
  virtual void finalize() = 0;

  /// @brief Decode single 64-bit data frame.
  /// @param data - single 64-bit data frame
  virtual void decode(uint64_t data) = 0;

  /// @brief Decode data packet as received from FELIX.
  /// When reinterpreting as 64-bit words requires swapping of 32-bit words.
  /// @param buff - 8-bit data buffer (match FELIX data packet)
  virtual void decode(const std::span<const uint8_t> buff) = 0;

  /// @brief Decode data packet.
  /// @param buff - 64-bit data buffer (32-bit words are already swapped)
  virtual void decode(const std::span<const uint64_t> buff64) = 0;

  /// @brief Decode data packet as received from FELIX.
  /// When reinterpreting as 64-bit words requires swapping of 32-bit words.
  /// @param buff - 8-bit data buffer (match FELIX data packet)
  /// @param size - size of buffer in bytes
  inline void decode(const uint8_t *buff, size_t size) { decode({ buff, size }); }

  /// @brief Decode data packet.
  /// @param buff - 64-bit data buffer (32-bit words are already swapped)
  /// @param size - size of buffer in 64-bit data frames
  inline void decode(const uint64_t *buff64, size_t size64) { decode({ buff64, size64 }); }

};

} // intf

namespace concepts {

template<typename T>
concept DecCore =
  std::constructible_from<T, intf::Options, typename T::EventCallback&> and // (opt, cb_evt)
  std::destructible<T> and
  requires(T self) {
    { self.initialize() } -> std::same_as<void>;
    { self.finalize() } -> std::same_as<void>;
  } and
  requires(T self, uint64_t data) {
    { self.decode(data) } -> std::same_as<void>;
  } and
  requires(T self, const uint8_t *buff, size_t size) {
    { self.decode(buff, size) } -> std::same_as<void>;
  } and
  requires(T self, const uint64_t *buff, size_t size) {
    { self.decode(buff, size) } -> std::same_as<void>;
  } and
  requires(T self, const std::span<const uint8_t> buff) {
    { self.decode(buff) } -> std::same_as<void>;
  } and
  requires(T self, const std::span<const uint64_t> buff) {
    { self.decode(buff) } -> std::same_as<void>;
  };

} // concepts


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
  template<template <int> class T>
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

  std::function<intf::DecCore* (intf::Options opt, intf::EventCallback& cb_evt, int cb_type)> func;
};

} // factory

namespace wrap {

template<typename T>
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

} // libso

} // itksw::pix::endec

