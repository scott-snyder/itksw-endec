// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 *  @file evtcallback.hpp
 *  @brief Interfaces for ITkPix decoder event callback.
 */
#pragma once

#include <cstdint>
#include <optional>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/concepts/EventCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec::intf {

/**
 * @class EventCallback
 * @brief Callback interface for event.
 */
class EventCallback {
   public:
    /// @brief Destructor.
    virtual ~EventCallback() = default;

    /// @brief Initialize a new stream and create a new event.
    /// @param tag - trigger tag of a new event
    virtual void evt_init(uint8_t tag) = 0;

    /// @brief Complete the event and start the next one.
    /// @param tag - trigger tag of a new event
    virtual void evt_next(uint8_t tag) = 0;

    /// @brief Complete the event and finalize the stream.
    virtual void evt_done() = 0;

    /// @brief Add hit.
    /// @param col - column
    /// @param row - row
    /// @param tot - tot
    virtual void add_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;

    /// @brief Add quarter core: rawmap is decoded, tots are not decoded.
    /// @param qcol - quarter core column
    /// @param qrow - quarter core row
    /// @param hmap - decoded 16 bit hitmap
    /// @param tots - undecoded ToT bits
    virtual void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) = 0;

    /// @brief Add quarter core: tots are decoded to 64 bit qtot, no-hit marked as 0xF.
    /// @param qcol - quarter core column
    /// @param qrow - quarter core row
    /// @param qtot - decoded 16x4 bits of ToT according to hitmap, no-hit marked as 0xF
    virtual void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) = 0;

    /// @brief Callback on decoding error.
    /// @param error - event error
    /// @param context - optional error context containing data chunk, stream position, and data format
    /// @return - feedback on error
    virtual ErrorRecoveryStrategy on_error(EventError error, std::optional<ErrorContext> context) = 0;
};
}  // namespace itksw::pix::endec::intf
