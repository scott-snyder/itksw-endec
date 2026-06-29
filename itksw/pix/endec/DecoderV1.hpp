#pragma once

#include <span>
#include <cstdint>
#include <utility>

#include "itksw/pix/endec/Decode.hpp"

namespace itksw::pix::endec {

template <concepts::EventCallback TCallback>
class DecoderV1 {
public:
    explicit DecoderV1
        ( intf::Options& opt
        , TCallback& cb
        , ChipIDBehaviour cid_behav
        , uint8_t chip_id
        )
        : opt_{opt}, cb_{cb}, cid_behav_{cid_behav}, chip_id_{chip_id} {
        buffer_.reserve_events(16);
    }

    void initialize() {
        buffer_.clear();
    }

    void decode(std::span<uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::Ignore:
                    copy_single_fe_v1_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Check:
                    copy_single_fe_v1_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Filter:
                    copy_single_fe_v1_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        }
        else {
            copy_single_fe_v1_ignore_id(buffer_, data, cb_);
        }
        decode_buffer(false);
    }

    void decode_reorder(std::span<uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::Ignore:
                    copy_single_fe_v1_reorder_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Check:
                    copy_single_fe_v1_reorder_check_id(buffer_, data, cb_, chip_id_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Filter:
                    copy_single_fe_v1_reorder_filter_id(buffer_, data, cb_, chip_id_);
                    break;
            }
        }
        else {
            copy_single_fe_v1_reorder_ignore_id(buffer_, data, cb_);
        }
        decode_buffer(false);
    }

    void finalize() {
        decode_buffer(true);
    }
private:
    void decode_buffer(bool force_last) {
        size_t num_complete_events = buffer_.buffered_events.size();
        if (!force_last && !buffer_.complete && num_complete_events > 0) {
            num_complete_events -= 1;
        }

        for (size_t idx = 0; idx < num_complete_events; ++idx) {
            decode_full_event(buffer_.buffered_events[idx], opt_, cb_);
        }

        if (num_complete_events == buffer_.buffered_events.size()) {
            buffer_.buffered_events.clear();
            buffer_.complete = true;
        }
        else if (num_complete_events > 0) {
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
};

}
