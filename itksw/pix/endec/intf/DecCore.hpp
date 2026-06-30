// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file deccore.hpp
 * @brief Templates for ITkPix Decoder Core.
 */
#pragma once

#include <functional>
#include <span>

#include "EventCallback.hpp"
#include "itksw/pix/endec/concepts/DecCore.hpp"
#include "options.hpp"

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

    /// @brief Decode data packet as received from FELIX.
    /// When reinterpreting as 64-bit words requires swapping of 32-bit words.
    /// @param buff - 8-bit data buffer (match FELIX data packet)
    virtual void decode(std::span<const uint8_t> buff) = 0;

    /// @brief Decode data packet.
    /// @param buff - 64-bit data buffer (32-bit words are already swapped)
    virtual void decode(std::span<const uint64_t> buff64) = 0;

    /// @brief Decode data packet as received from FELIX.
    /// When reinterpreting as 64-bit words requires swapping of 32-bit words.
    /// @param buff - 8-bit data buffer (match FELIX data packet)
    /// @param size - size of buffer in bytes
    void decode(const uint8_t* buff, size_t size) {
        decode({buff, size});
    }

    /// @brief Decode data packet.
    /// @param buff - 64-bit data buffer (32-bit words are already swapped)
    /// @param size - size of buffer in 64-bit data frames
    void decode(const uint64_t* buff64, size_t size64) {
        decode({buff64, size64});
    }

    void decode(uint64_t data) {
        decode(std::span<uint64_t>(&data, 1));
    }

    /// @brief Filter data by chip ID bitmask. Bit N enables chip ID N.
    virtual void set_chip_id_filter(uint8_t filter) = 0;
};

}  // namespace intf

}  // namespace itksw::pix::endec
