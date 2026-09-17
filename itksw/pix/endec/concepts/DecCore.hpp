// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
/*!
 * @file deccore.hpp
 * @brief Templates for ITkPix Decoder Core concept.
 */

#pragma once

#include <concepts>

#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec::concepts {

template <typename T>
concept DecCore = std::constructible_from<T, intf::Options, typename T::EventCallback&> &&  // (opt, cb_evt)
                  std::destructible<T> && requires(T self) {
                      { self.initialize() } -> std::same_as<void>;
                      { self.finalize() } -> std::same_as<void>;
                  } && requires(T self, uint64_t data) {
                      { self.decode(data) } -> std::same_as<void>;
                  } && requires(T self, const uint8_t* buff, size_t size) {
                      { self.decode(buff, size) } -> std::same_as<void>;
                  } && requires(T self, const uint64_t* buff, size_t size) {
                      { self.decode(buff, size) } -> std::same_as<void>;
                  } && requires(T self, const std::span<const uint8_t> buff) {
                      { self.decode(buff) } -> std::same_as<void>;
                  } && requires(T self, const std::span<const uint64_t> buff) {
                      { self.decode(buff) } -> std::same_as<void>;
                  };

}  // namespace itksw::pix::endec::concepts
