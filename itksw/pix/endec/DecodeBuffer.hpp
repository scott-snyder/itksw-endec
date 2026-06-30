#pragma once

#include <sys/types.h>
#include <span>
#include <vector>
#include <cstdint>
#include <functional>

#include "itksw/pix/defs/BitUtils.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/concepts/EventCallback.hpp"
#include "itksw/pix/endec/DecStream2.hpp"
#include "itksw/pix/endec/MemStreamProvider.hpp"
#include "itksw/pix/endec/MemStreamProvider2.hpp"
#include "itksw/pix/endec/intf/errors.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

// === BUFFERS

// md TODO: make this a better optimized data structure
// For example a ring buffer of events, which have a flag whether they are processed.
// Might want to think about making events have a maximum size, to simplify mem. alloc.
struct DecodeBuffer {
    void clear() {
        buffered_events.clear();
        complete = true;
    }

    void reserve_events(size_t events) {
        buffered_events.reserve(events);
    }

    std::vector<std::vector<uint64_t>> buffered_events;
    /// @brief: Is the last event data complete?
    bool complete = true;
};

enum class ChipIDBehaviour {
    Ignore, // Do not check chip ID at all
    Check, // Throw error on mismatching chip IDs
    Filter // Do not consider frames with mismatching chip IDs
};

// === DECODE

template <concepts::EventCallback TCallback>
inline void decode_full_event
    ( const std::span<const uint64_t> evt_data
    , intf::Options& opt
    , TCallback& cb
    ) {
    
    MemStreamProvider2 prov
        ( evt_data.data()
        , evt_data.size()
        , static_cast<size_t>(64 - reserved_bits(opt))
        );
    DecStreamState dec_stream_state;
    dec_stream_state.reset();
    DebugEventVoid debug_cb;
    itksw::pix::endec::decode_stream(opt, cb, prov, debug_cb, dec_stream_state);
    itksw::pix::endec::decode_stream_end(opt, cb, prov, debug_cb, dec_stream_state);
}

// === SEARCH/FRAME ACCESS

inline bool check_chip_id(uint64_t frame, uint8_t chip_id) {
    return defs::bit_extract(frame, 62, 61) == chip_id;
}

inline bool check_es(uint64_t frame) {
    return defs::bit_check(frame, 63);
}

inline bool check_ns(uint64_t frame) {
    return defs::bit_check(frame, 63);
}

inline size_t find_es(std::span<uint64_t> data) {
    ssize_t i = 0;
    for (; i < data.size(); i++) {
        if (check_es(data[i])) {
            return i+1;
        }
    }
    return i;
}

inline bool check_chip_id_reorder(uint64_t frame, uint8_t chip_id) {
    return defs::bit_extract(frame, 30, 29) == chip_id;
}

inline bool check_es_reorder(uint64_t frame) {
    return defs::bit_check(frame, 31);
}

inline bool check_ns_reorder(uint64_t frame) {
    return defs::bit_check(frame, 31);
}

inline size_t find_es_reorder(std::span<uint64_t> data) {
    ssize_t i = 0;
    for (; i < data.size(); i++) {
        if (check_es_reorder(data[i])) {
            return i+1;
        }
    }
    return i;
}

template <concepts::EventErrorCallback TErrCallback>
inline size_t find_es_check_id
    ( std::span<uint64_t> data
    , uint8_t chip_id
    , TErrCallback& err_cb
    ) {
    ssize_t i = 0;
    bool had_id_error = false;
    for (; i < data.size(); i++) {
        uint64_t header = data[i] >> 61;
        if (!had_id_error && (header & 0b11) != chip_id) {
            err_cb.on_error(intf::EventError {
                .code=intf::EventErrorCode::INVALID_CHIP_ID,
                .qcol=0,
                .qrow=0
            });
            // only raise the error once, otherwise we spam the callback
            had_id_error = true;
        }
        if (header > 0b11) { // ES active
            return i+1;
        }
    }
    return i;
}

template <concepts::EventErrorCallback TErrCallback>
inline size_t find_es_check_id_reorder
    ( std::span<uint64_t> data
    , uint8_t chip_id
    , TErrCallback& err_cb
    ) {
    ssize_t i = 0;
    bool had_id_error = false;
    for (; i < data.size(); i++) {
        uint64_t header = (data[i] >> (61-32)) & 0b111;
        if (!had_id_error && (header & 0b11) != chip_id) {
            err_cb.on_error(intf::EventError {
                .code=intf::EventErrorCode::INVALID_CHIP_ID,
                .qcol=0,
                .qrow=0
            });
            // only raise the error once, otherwise we spam the callback
            had_id_error = true;
        }
        if (header > 0b11) { // ES active
            return i+1;
        }
    }
    return i;
}

inline size_t find_es_filter_id
    ( std::span<uint64_t> data
    , uint8_t chip_id
    ) {
    uint64_t exp_header = 0b100UL | chip_id;

    ssize_t i = 0;
    for (; i < data.size(); i++) {
        uint64_t header = data[i] >> 61;
        if (header == exp_header) {
            return i+1;
        }
    }
    return i;
}

inline size_t find_es_filter_id_reorder
    ( std::span<uint64_t> data
    , uint8_t chip_id
    ) {
    uint64_t exp_header = 0b100UL | chip_id;

    ssize_t i = 0;
    for (; i < data.size(); i++) {
        uint64_t header = (data[i] >> (61-32)) & 0b111;
        if (header == exp_header) {
            return i+1;
        }
    }
    return i;
}


// === COPY

/// @brief: Append event to buff, filtering by chip_id
inline void copy_filtered(std::vector<uint64_t>& buff, std::span<uint64_t> event, uint8_t chip_id) {
    for (uint64_t frame : event) {
        if (check_chip_id(frame, chip_id)) {
            buff.push_back(frame);
        }
    }
}

/// @brief: Append event to buff, undoing the FELIX reordering
inline void copy_reorder(std::vector<uint64_t>& buff, std::span<uint64_t> event) {
    for (uint64_t frame : event) {
        frame = (frame >> 32) | (frame << 32);
        buff.push_back(frame);
    }
}

/// @brief: Append event to buff, filtering by chip_id and reordering
inline void copy_filtered_reorder(std::vector<uint64_t>& buff, std::span<uint64_t> event, uint8_t chip_id) {
    for (uint64_t frame : event) {
        if (check_chip_id_reorder(frame, chip_id)) {
            frame = (frame >> 32) | (frame << 32);
            buff.push_back(frame);
        }
    }
}


// === V2

/// @brief: Generic ITkPixV2 data copy.
template
    < concepts::EventErrorCallback TErrCallback
    , typename TFindEs
    , typename TInsert
    , typename TIsComplete
    >
inline void copy_single_fe_v2_generic
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , TFindEs find_es_fn
    , TInsert insert_fn
    , TIsComplete is_complete_fn
    ) {
    size_t N_frames = data.size()/8;
    if (N_frames * 8 != data.size()) {
        err_cb.on_error(intf::EventError{
            .code=intf::EventErrorCode::NON_64_BIT_ROUND_PACKET,
            .qcol=0,
            .qrow=0
        });
    }
    if (N_frames == 0) {
        return;
    }
    auto* frames_ptr = reinterpret_cast<uint64_t*>(data.data());
    std::span<uint64_t> frames = {frames_ptr, N_frames};

    size_t cur_idx = 0;
    bool first_evt = true;
    while (cur_idx < N_frames) {
        // Find next event
        size_t next_idx = cur_idx + find_es_fn
            ( frames.subspan(cur_idx)
            , err_cb); // points to frame after last
        if (next_idx == cur_idx) {
            err_cb.on_error(intf::EventError{
                .code = intf::EventErrorCode::WRONG_STATE_ERROR,
                .qcol = 0,
                .qrow = 0
            });
            break;
        }
        auto event = frames.subspan(cur_idx, next_idx - cur_idx);
        bool event_complete = is_complete_fn(event.back());

        // Now we have an event, let's append it
        if (first_evt && !buff.complete) {
            if (buff.buffered_events.size() > 0) {
                std::vector<uint64_t>& last = buff.buffered_events.back();
                size_t old_size = last.size();
                insert_fn(last, event);
                if (last.size() != old_size) {
                    buff.complete = event_complete;
                }
            }
            else {
                err_cb.on_error(intf::EventError{
                    .code = intf::EventErrorCode::WRONG_STATE_ERROR,
                    .qcol = 0,
                    .qrow = 0
                });
            }
            first_evt = false;
        }
        else {
            std::vector<uint64_t> evt_vec;
            evt_vec.reserve(event.size());
            insert_fn(evt_vec, event);
            if (!evt_vec.empty()) {
                buff.complete = event_complete;
                buff.buffered_events.emplace_back(evt_vec);
            }
        }
        cur_idx = next_idx;
    }
}

/// @brief: ITkPixV2 data copy without considering ID.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_ignore_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es(frames);
        }
        , [](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            buff.insert(buff.end(), event.begin(), event.end());
        }
        , [](uint64_t frame) {
            return check_es(frame);
        }
        );
}

/// @brief: Generic ITkPixV2 data copy with ID check.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_check_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es_check_id(frames, chip_id, err_cb);
        }
        , [](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            buff.insert(buff.end(), event.begin(), event.end());
        }
        , [](uint64_t frame) {
            return check_es(frame);
        }
        );
}

/// @brief: Generic ITkPixV2 data copy with ID filter.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_filter_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es_filter_id(frames, chip_id);
        }
        , [&chip_id](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            copy_filtered(buff, event, chip_id);
        }
        , [&chip_id](uint64_t frame) {
            return check_es(frame) && check_chip_id(frame, chip_id);
        }
        );
}

/// @brief: ITkPixV2 data copy without considering ID.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_reorder_ignore_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es_reorder(frames);
        }
        , [](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            copy_reorder(buff, event);
        }
        , [](uint64_t frame) {
            return check_es_reorder(frame);
        }
        );
}

/// @brief: Generic ITkPixV2 data copy with ID check and reorder.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_reorder_check_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es_check_id_reorder(frames, chip_id, err_cb);
        }
        , [](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            copy_reorder(buff, event);
        }
        , [](uint64_t frame) {
            return check_es_reorder(frame);
        }
    );
}

/// @brief: Generic ITkPixV2 data copy with ID filter.
template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v2_reorder_filter_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v2_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](std::span<uint64_t> frames, TErrCallback& err_cb) {
            return find_es_filter_id_reorder(frames, chip_id);
        }
        , [&chip_id](std::vector<uint64_t>& buff, std::span<uint64_t> event) {
            copy_filtered_reorder(buff, event, chip_id);
        }
        , [&chip_id](uint64_t frame) {
            return check_es_reorder(frame) && check_chip_id_reorder(frame, chip_id);
        }
        );
}

// === V1

template
    < concepts::EventErrorCallback TErrCallback
    , typename TIsStart
    , typename TInsertFrame
    , typename TIsRelevant
    >
inline void copy_single_fe_v1_generic
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , TIsStart is_start_fn
    , TInsertFrame insert_frame_fn
    , TIsRelevant is_relevant_fn
    ) {
    size_t N_frames = data.size()/8;
    if (N_frames * 8 != data.size()) {
        err_cb.on_error(intf::EventError{
            .code=intf::EventErrorCode::NON_64_BIT_ROUND_PACKET,
            .qcol=0,
            .qrow=0
        });
    }
    if (N_frames == 0) {
        return;
    }

    auto* frames_ptr = reinterpret_cast<uint64_t*>(data.data());
    std::span<uint64_t> frames = {frames_ptr, N_frames};

    for (uint64_t frame : frames) {
        bool frame_relevant = is_relevant_fn(frame);
        bool frame_starts = is_start_fn(frame, err_cb);

        if (frame_starts && !buff.complete && !buff.buffered_events.empty()) {
            buff.complete = true;
        }

        if (!frame_relevant) {
            continue;
        }

        if (buff.complete || buff.buffered_events.empty()) {
            buff.buffered_events.emplace_back();
            buff.complete = false;
        }

        insert_frame_fn(buff.buffered_events.back(), frame);
    }
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_ignore_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    ) {
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [](uint64_t frame, TErrCallback&) {
            return check_ns(frame);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            buff.push_back(frame);
        }
        , [](uint64_t) {
            return true;
        }
        );
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_check_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    bool had_id_error = false;
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [&chip_id, &had_id_error](uint64_t frame, TErrCallback& err_cb) {
            if (!had_id_error && !check_chip_id(frame, chip_id)) {
                err_cb.on_error(intf::EventError {
                    .code=intf::EventErrorCode::INVALID_CHIP_ID,
                    .qcol=0,
                    .qrow=0
                });
                had_id_error = true;
            }
            return check_ns(frame);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            buff.push_back(frame);
        }
        , [](uint64_t) {
            return true;
        }
        );
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_filter_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](uint64_t frame, TErrCallback&) {
            return check_ns(frame) && check_chip_id(frame, chip_id);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            buff.push_back(frame);
        }
        , [&chip_id](uint64_t frame) {
            return check_chip_id(frame, chip_id);
        }
        );
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_reorder_ignore_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    ) {
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [](uint64_t frame, TErrCallback&) {
            return check_ns_reorder(frame);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            frame = (frame >> 32) | (frame << 32);
            buff.push_back(frame);
        }
        , [](uint64_t) {
            return true;
        }
        );
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_reorder_check_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    bool had_id_error = false;
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [&chip_id, &had_id_error](uint64_t frame, TErrCallback& err_cb) {
            if (!had_id_error && !check_chip_id_reorder(frame, chip_id)) {
                err_cb.on_error(intf::EventError {
                    .code=intf::EventErrorCode::INVALID_CHIP_ID,
                    .qcol=0,
                    .qrow=0
                });
                had_id_error = true;
            }
            return check_ns_reorder(frame);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            frame = (frame >> 32) | (frame << 32);
            buff.push_back(frame);
        }
        , [](uint64_t) {
            return true;
        }
        );
}

template <concepts::EventErrorCallback TErrCallback>
inline void copy_single_fe_v1_reorder_filter_id
    ( DecodeBuffer& buff
    , std::span<uint8_t> data
    , TErrCallback& err_cb
    , uint8_t chip_id
    ) {
    copy_single_fe_v1_generic
        ( buff
        , data
        , err_cb
        , [&chip_id](uint64_t frame, TErrCallback&) {
            return check_ns_reorder(frame) && check_chip_id_reorder(frame, chip_id);
        }
        , [](std::vector<uint64_t>& buff, uint64_t frame) {
            frame = (frame >> 32) | (frame << 32);
            buff.push_back(frame);
        }
        , [&chip_id](uint64_t frame) {
            return check_chip_id_reorder(frame, chip_id);
        }
        );
}



}
