// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <span>
#include <utility>

#include "itksw/pix/endec/DecodeBuffer.hpp"

namespace itksw::pix::endec {

template <concepts::EventCallback TCallback, concepts::DebugEventCallback TDebugEventCallback = DebugEventVoid>
class DecoderV1 {
   public:
    using DebugCallback = TDebugEventCallback;

    explicit DecoderV1(intf::Options& opt, TCallback& cb, ChipIDBehaviour cid_behav, uint8_t chip_id)
        requires std::same_as<DebugCallback, DebugEventVoid>
        : DecoderV1(opt, cb, cid_behav, chip_id, DebugEventVoid{}) {
    }

    explicit DecoderV1(intf::Options& opt, TCallback& cb, ChipIDBehaviour cid_behav, uint8_t chip_id,
                       DebugCallback debug_cb)
        : opt_{opt}, cb_{cb}, cid_behav_{cid_behav}, chip_id_{chip_id}, debug_cb_{std::move(debug_cb)} {
        buffer_.reserve_events(16);
    }

    void initialize() {
        buffer_.clear();
        stream_state_.reset();
        stream_position_ = MemStreamState{.index = 0, .bit = frame_size()};
        incomplete_decoded_ = false;
    }

    void decode(std::span<const uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::IGNORE:
                    copy_single_fe_v1_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::CHECK:
                    copy_single_fe_v1_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::FILTER:
                    copy_single_fe_v1_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        } else {
            copy_single_fe_v1_ignore_id(buffer_, data, cb_);
        }
        decode_buffer(false);
    }

    void decode_reorder(std::span<const uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::IGNORE:
                    copy_single_fe_v1_reorder_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::CHECK:
                    copy_single_fe_v1_reorder_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::FILTER:
                    copy_single_fe_v1_reorder_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        } else {
            copy_single_fe_v1_reorder_ignore_id(buffer_, data, cb_);
        }
        decode_buffer(false);
    }

    void finalize() {
        decode_buffer(true);
    }

   private:
    size_t frame_size() const {
        return static_cast<size_t>(64 - reserved_bits(opt_));
    }

    void decode_buffer(bool force_last) {
        while (!buffer_.buffered_events.empty()) {
            bool last_event_is_incomplete = !buffer_.complete && buffer_.buffered_events.size() == 1;
            if (last_event_is_incomplete) {
                break;
            }

            if (!incomplete_decoded_) {
                decode_full_event(buffer_.buffered_events.front(),
                                  DataFormat{.chip_type = defs::ChipType::RD53B, .options = opt_}, cb_, debug_cb_);
            }
            buffer_.buffered_events.erase(buffer_.buffered_events.begin());
            stream_state_.reset();
            stream_position_ = MemStreamState{.index = 0, .bit = frame_size()};
            incomplete_decoded_ = false;
        }

        if (buffer_.buffered_events.empty() || buffer_.complete || incomplete_decoded_) {
            return;
        }

        auto& incomplete_event = buffer_.buffered_events.back();
        MemStreamProvider2 prov(incomplete_event.data(), incomplete_event.size(), frame_size());
        prov.set_position(stream_position_);
        debug_cb_.on_decode_begin(prov.get_context());

        if (stream_position_.index >= incomplete_event.size()) {
            if (force_last && stream_state_.started_evt) {
                decode_stream_end(DataFormat{.chip_type = defs::ChipType::RD53B, .options = opt_}, cb_, prov, debug_cb_,
                                  stream_state_);
                incomplete_decoded_ = true;
            }
            debug_cb_.on_decode_end();
            return;
        }

        decode_stream(DataFormat{.chip_type = defs::ChipType::RD53B, .options = opt_}, cb_, prov, debug_cb_,
                      stream_state_);
        stream_position_ = prov.get_position();

        if (stream_state_.state == DecState::DONE) {
            incomplete_decoded_ = true;
            debug_cb_.on_decode_end();
            return;
        }

        if (force_last && stream_state_.started_evt) {
            decode_stream_end(DataFormat{.chip_type = defs::ChipType::RD53B, .options = opt_}, cb_, prov, debug_cb_,
                              stream_state_);
            incomplete_decoded_ = true;
        }
        debug_cb_.on_decode_end();
    }

    DecodeBuffer buffer_;
    DecStreamState stream_state_;
    MemStreamState stream_position_{.index = 0, .bit = 61};
    intf::Options& opt_;
    TCallback& cb_;
    ChipIDBehaviour cid_behav_;
    uint8_t chip_id_;
    DebugCallback debug_cb_;
    bool incomplete_decoded_ = false;
};

}  // namespace itksw::pix::endec
