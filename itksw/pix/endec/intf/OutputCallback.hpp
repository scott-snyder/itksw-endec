// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 *  @file outcallback.hpp
 *  @brief Interfaces for ITkPix encoder output callback.
 */
#pragma once

#include <cstdint>

#include "itksw/pix/endec/concepts/OutputCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec::intf {

/**
 * @class OutputCallback
 * @brief Callback interface for output.
 */
class OutputCallback {
   public:
    /// @brief Destructor.
    virtual ~OutputCallback() = default;

    /// @brief Mark start of stream
    virtual void out_init() = 0;

    /// @brief Finalize the stream
    virtual void out_done() = 0;

    /// @brief Output 64-bit data word for current event.
    /// @param data - 64 bit data frame
    virtual void out_data(uint64_t data) = 0;

    /// @brief Callback on encoding error.
    /// @param error - event error
    /// @return - feedback on error
    virtual ErrorRecoveryStrategy on_error(OutputError error) = 0;
};

class StreamCallback {
   public:
    virtual ~StreamCallback() = default;
    virtual void stream_init() = 0;
    virtual void stream_done() = 0;
    virtual void stream_bits(uint64_t bits, uint8_t num) = 0;
    virtual ErrorRecoveryStrategy on_error(OutputError error) = 0;
};

}  // namespace itksw::pix::endec::intf

static_assert(itksw::pix::endec::concepts::OutputCallback<itksw::pix::endec::intf::OutputCallback>);
static_assert(itksw::pix::endec::concepts::StreamCallback<itksw::pix::endec::intf::StreamCallback>);
