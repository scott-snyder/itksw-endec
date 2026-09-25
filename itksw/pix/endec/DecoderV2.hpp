// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <utility>

#include "itksw/pix/endec/DecodeBuffer.hpp"

namespace itksw::pix::endec {

template <concepts::EventCallback TCallback, concepts::DebugEventCallback TDebugEventCallback = DebugEventVoid>
class DecoderV2 {
   public:
    using DebugCallback = TDebugEventCallback;

    explicit DecoderV2(intf::Options& opt, TCallback& cb, ChipIDBehaviour cid_behav, uint8_t chip_id)
        requires std::same_as<DebugCallback, DebugEventVoid>
        : DecoderV2(opt, cb, cid_behav, chip_id, DebugEventVoid{}) {
    }

    explicit DecoderV2(intf::Options& opt, TCallback& cb, ChipIDBehaviour cid_behav, uint8_t chip_id,
                       DebugCallback debug_cb)
        : opt_{opt}, cb_{cb}, cid_behav_{cid_behav}, chip_id_{chip_id}, debug_cb_{std::move(debug_cb)} {
        if (opt_.en_eos) {
            cb_.on_error(intf::EventError{.code = intf::EventErrorCode::INVALID_SETTINGS, .qcol = 0, .qrow = 0},
                         std::nullopt);
            opt_.en_eos = false;
        }
        buffer_.reserve_events(16);
    }

    void initialize() {
        buffer_.clear();
    }

    void decode(std::span<const uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::IGNORE:
                    copy_single_fe_v2_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::CHECK:
                    copy_single_fe_v2_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::FILTER:
                    copy_single_fe_v2_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        } else {
            copy_single_fe_v2_ignore_id(buffer_, data, cb_);
        }
        decode_buffer();
    }

    void decode_reorder(std::span<const uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::IGNORE:
                    copy_single_fe_v2_reorder_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::CHECK:
                    copy_single_fe_v2_reorder_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::FILTER:
                    copy_single_fe_v2_reorder_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        } else {
            copy_single_fe_v2_reorder_ignore_id(buffer_, data, cb_);
        }
        decode_buffer();
    }

    void finalize() {
        decode_buffer();
        // md TODO: check incomplete
    }

   private:
    void decode_buffer() {
        size_t num_complete_events = buffer_.buffered_events.size();
        if (!buffer_.complete && num_complete_events > 0) {
            num_complete_events -= 1;
        }

        for (size_t idx = 0; idx < num_complete_events; ++idx) {
            decode_full_event(buffer_.buffered_events[idx],
                              DataFormat{.chip_type = defs::ChipType::RD53C, .options = opt_}, cb_, debug_cb_);
        }

        if (num_complete_events == buffer_.buffered_events.size()) {
            buffer_.buffered_events.clear();
            buffer_.complete = true;
        } else if (num_complete_events > 0) {
            auto incomplete_event = std::move(buffer_.buffered_events.back());
            buffer_.buffered_events.clear();
            buffer_.buffered_events.emplace_back(std::move(incomplete_event));
        }
    }

    DecodeBuffer buffer_;
    intf::Options& opt_;
    TCallback& cb_;
    ChipIDBehaviour cid_behav_;
    uint8_t chip_id_;
    DebugCallback debug_cb_;
};

}  // namespace itksw::pix::endec
