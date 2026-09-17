// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file options.hpp
 * @brief ITkPix common Encoder/Decoder options.
 */
#pragma once

#include <string>

namespace itksw::pix::endec::intf {

/// @brief Common encoder/decoder options.
struct Options {
    bool en_chip_id = true;   /// En. Chip ID
    bool en_l1id = false;     /// En. Trig ID
    bool en_bcid = false;     /// En. BCID
    bool en_crc = false;      /// En. CRC
    bool en_eos = true;       /// EoS marker
    bool drop_tot = false;    /// Drop ToT
    bool raw_hitmap = false;  /// Raw Map

    bool operator==(const Options& other) const = default;

    std::string to_string() const {
        auto bool_to_string = [](bool b) { return b ? "true" : "false"; };
        std::string result = "Options{";
        result += "en_chip_id=" + std::string(bool_to_string(en_chip_id)) + ",";
        result += "en_l1id=" + std::string(bool_to_string(en_l1id)) + ",";
        result += "en_bcid=" + std::string(bool_to_string(en_bcid)) + ",";
        result += "en_crc=" + std::string(bool_to_string(en_crc)) + ",";
        result += "en_eos=" + std::string(bool_to_string(en_eos)) + ",";
        result += "drop_tot=" + std::string(bool_to_string(drop_tot)) + ",";
        result += "raw_hitmap=" + std::string(bool_to_string(raw_hitmap)) + "}";
        return result;
    }
};

inline int reserved_bits(Options const& options) {
    int reserved = 1;  // ES/NS
    if (options.en_chip_id) {
        reserved += 2;
    }
    return reserved;
}

}  // namespace itksw::pix::endec::intf
