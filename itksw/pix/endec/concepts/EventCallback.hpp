// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <concepts>
#include <optional>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec::concepts {

template <typename T>
concept EventErrorCallback = requires(T self, intf::EventError error, std::optional<ErrorContext> context) {
    { self.on_error(error, context) } -> std::same_as<intf::ErrorRecoveryStrategy>;
};

template <typename T>
concept EventCallback = std::destructible<T> && EventErrorCallback<T> && requires(T self, uint8_t tag) {
    { self.evt_init(tag) } -> std::same_as<void>;
    { self.evt_next(tag) } -> std::same_as<void>;
} && requires(T self) {
    { self.evt_done() } -> std::same_as<void>;
} && requires(T self, uint16_t col, uint16_t row, uint16_t tot) {
    { self.add_hit(col, row, tot) } -> std::same_as<void>;
} && requires(T self, uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    { self.add_hmap(qcol, qrow, hmap, tots) } -> std::same_as<void>;
} && requires(T self, uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    { self.add_qcore(qcol, qrow, qtot) } -> std::same_as<void>;
};

}  // namespace itksw::pix::endec::concepts
