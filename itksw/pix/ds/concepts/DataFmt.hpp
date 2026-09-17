// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

#pragma once

#include <concepts>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>

#include "itksw/pix/ds/Hit.hpp"

namespace itksw::pix::ds::concepts {

/**
 * @brief Common interface implemented by hit containers such as HitMap and HitVec.
 */
template <typename T>
concept HitContainer =
    std::default_initializable<T> && std::copy_constructible<T> && std::move_constructible<T> && std::destructible<T> &&
    requires(const T a, const T b) {
        { a == b } -> std::convertible_to<bool>;
        { a != b } -> std::convertible_to<bool>;
    } &&
    requires(T self, const T const_self, uint16_t col, uint16_t row, uint16_t tot, uint16_t qcol, uint16_t qrow,
             uint64_t qtot, itksw::pix::ds::Hit& hit, std::function<void(itksw::pix::ds::Hit)> fn) {
        { self.clear() } -> std::same_as<void>;

        { const_self.get_hit(col, row) } -> std::same_as<uint16_t>;
        { self.set_hit(col, row, tot) } -> std::same_as<void>;
        { self.set_hit(hit) } -> std::same_as<void>;
        { self.set_hit(std::move(hit)) } -> std::same_as<void>;
        { self.append_hit(col, row, tot) } -> std::same_as<void>;

        { const_self.get_qcore(qcol, qrow) } -> std::same_as<uint64_t>;
        { self.set_qcore(qcol, qrow, qtot) } -> std::same_as<void>;

        { const_self.iterate_hits(fn) } -> std::same_as<void>;

        { const_self.to_string() } -> std::same_as<std::string>;
        { const_self.count_hits() } -> std::same_as<int>;
        { const_self.occupancy() } -> std::same_as<double>;
    };

}  // namespace itksw::pix::ds::concepts
