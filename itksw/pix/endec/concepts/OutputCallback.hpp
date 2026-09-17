// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

/*!
 *  @file OutputCallback.hpp
 *  @brief Interfaces for ITkPix encoder output callback concepts.
 */

#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec::concepts {

template <typename T>
concept OutputCallback = std::destructible<T> && requires(T self) {
    { self.out_init() } -> std::same_as<void>;
    { self.out_done() } -> std::same_as<void>;
} && requires(T self, uint64_t data) {
    { self.out_data(data) } -> std::same_as<void>;
} && requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<intf::ErrorRecoveryStrategy>;
};

template <typename T>
concept StreamCallback = std::destructible<T> && requires(T self) {
    { self.stream_init() } -> std::same_as<void>;
    { self.stream_done() } -> std::same_as<void>;
} && requires(T self, uint64_t data, uint8_t num) {
    { self.stream_bits(data, num) } -> std::same_as<void>;
} && requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<intf::ErrorRecoveryStrategy>;
};

}  // namespace itksw::pix::endec::concepts
