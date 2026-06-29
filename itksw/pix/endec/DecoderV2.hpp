#pragma once

#include <span>
#include <cstdint>

#include "itksw/pix/endec/Decode.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

enum class ChipIDBehaviour {
    Ignore, // Do not check chip ID at all
    Check, // Throw error on mismatching chip IDs
    Filter // Do not consider frames with mismatching chip IDs
};

template <concepts::EventCallback TCallback>
class DecoderV2 {
public:
    explicit DecoderV2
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
                    copy_single_fe_v2_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Check:
                    copy_single_fe_v2_check_id(buffer_, data, chip_id_, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Filter:
                    copy_single_fe_v2_filter_id(buffer_, data, chip_id_, cb_);
                    break;
            }
        }
        else {
            copy_single_fe_v2_ignore_id(buffer_, data, cb_);
        }
        decode_buffer();
    }

    void decode_reorder(std::span<uint8_t> data) {
        if (opt_.en_chip_id) {
            switch (cid_behav_) {
                case itksw::pix::endec::ChipIDBehaviour::Ignore:
                    copy_single_fe_v2_reorder_ignore_id(buffer_, data, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Check:
                    copy_single_fe_v2_reorder_check_id(buffer_, data, chip_id_, cb_);
                    break;
                case itksw::pix::endec::ChipIDBehaviour::Filter:
                    copy_single_fe_v2_reorder_filter_id(buffer_, data, chip_id_, cb_);
                    break;
            }
        }
        else {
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

    }

    DecodeBuffer buffer_;
    intf::Options& opt_;
    TCallback& cb_;
    ChipIDBehaviour cid_behav_;
    uint8_t chip_id_;
};

}