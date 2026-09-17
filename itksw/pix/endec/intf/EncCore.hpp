// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file enccore.hpp
 * @brief Templates for ITkPix Encoder Core.
 */
#pragma once

#include <functional>

#include "itksw/pix/endec/concepts/EncCore.hpp"
#include "itksw/pix/endec/intf/Options.hpp"
#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec::intf {

class EncCore {
   public:
    /// @brief Destructor.
    virtual ~EncCore() = default;

    /// @brief Initialise encoder core.
    virtual void initialize() = 0;

    /// @brief Finalise encoder core.
    virtual void finalize() = 0;

    /// @brief Init a new event.
    /// @param tag - trigger tag
    virtual void evt_init(uint8_t tag) = 0;

    /// @brief Complete the event and start the next one.
    /// @param tag - trigger tag
    virtual void evt_next(uint8_t tag) = 0;

    /// @brief Done event.
    virtual void evt_done() = 0;

    /// @brief Add hit.
    /// @param col - column
    /// @param row - row
    /// @param tot - tot
    virtual void add_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;

    /// @brief Add hitmap: hitmap is decoded, tots are not decoded.
    /// @param qcol - hitmap column
    /// @param qrow - hitmap row
    /// @param hmap - decoded 16 bit hitmap
    /// @param tots - undecoded ToT bits
    virtual void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) = 0;

    /// @brief Add qcore: tots are decoded to 64 bit qtot, no-hit marked as 0xF.
    /// @param qcol - hitmap column
    /// @param qrow - hitmap row
    /// @param qtot - decoded 16x4 bits of ToT according to hitmap, no-hit marked as 0xF
    virtual void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) = 0;
};

}  // namespace itksw::pix::endec::intf
