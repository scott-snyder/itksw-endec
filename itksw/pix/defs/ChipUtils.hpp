// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <tuple>
#include <utility>

#include "itksw/pix/defs/BitUtils.hpp"
#include "itksw/pix/defs/ItkChip.hpp"

namespace itksw::pix::defs {

constexpr uint8_t ZERO_TOT = 0xf;
constexpr uint64_t QCORE_ZERO_TOT = ~0;  // 0xffff....

// Chip format related functions

// Helper to read chip id position in frame
inline uint8_t read_chip_id(uint64_t frame) {
    return static_cast<uint8_t>(bit_extract<uint64_t>(frame, 62, 61));
}

// Check if frame has chip ID according to allowed mask (Nth bit = chip ID N allowed)
inline bool check_chip_id(uint64_t frame, uint8_t allowed_mask) {
    return ((allowed_mask >> read_chip_id(frame)) & 1) == 1;
}

// Read NS/ES bit
inline uint8_t read_header(uint64_t frame) {
    return static_cast<uint8_t>(bit_extract<uint64_t>(frame, 63, 63));
}

inline void reorder_felix_frame_bytes(std::span<uint8_t> data) {
    assert(data.size() % sizeof(uint64_t) == 0);

    for (size_t frame_idx = 0; frame_idx < data.size(); frame_idx += sizeof(uint64_t)) {
        for (size_t byte_idx = 0; byte_idx < sizeof(uint32_t); ++byte_idx) {
            std::swap(data[frame_idx + byte_idx], data[frame_idx + sizeof(uint32_t) + byte_idx]);
        }
    }
}

inline std::span<uint8_t> frame_as_bytes(uint64_t& frame) {
    return {reinterpret_cast<uint8_t*>(&frame), sizeof(uint64_t)};
}

inline std::span<uint8_t> frames_as_bytes(std::span<uint64_t> frames) {
    return {reinterpret_cast<uint8_t*>(frames.data()), frames.size_bytes()};
}

// returns the index of the next stream end after start_index.
// Or empty, if no end is found
inline std::optional<size_t> find_eos_rd53b(const uint64_t* buffer, size_t buffer_size, size_t start_index,
                                            uint8_t chip_id_mask = 0b1111) {
    assert(buffer);
    assert(start_index < buffer_size);

    size_t cur_index = start_index;
    while (cur_index + 1 < buffer_size) {
        uint64_t next_word = buffer[cur_index + 1];
        if (read_header(next_word) == 1 && check_chip_id(next_word, chip_id_mask)) {
            // Next word has new stream -> current stream ends
            return cur_index;
        }
        cur_index += 1;
    }

    return {};
}

// returns the index of the next stream end after start_index.
// Or empty, if no end is found
inline std::optional<size_t> find_eos_rd53c(const uint64_t* buffer, size_t buffer_size, size_t start_index,
                                            uint8_t chip_id_mask = 0b1111) {
    assert(buffer);
    assert(start_index < buffer_size);

    size_t cur_index = start_index;
    while (cur_index < buffer_size) {
        uint64_t cur_word = buffer[cur_index];
        if (read_header(cur_word) == 1 && check_chip_id(cur_word, chip_id_mask)) {
            // potential filler frame
            if (cur_index + 1 < buffer_size && buffer[cur_index + 1] == 0) {
                return cur_index + 1;
            }
            // Current frame has end of stream
            return cur_index;
        }
        cur_index += 1;
    }
    return {};
}

// Chip coordinate transformations

// Global coordinates to qcol, qrow, qcol_off, qrow_off
inline std::tuple<int, int, int, int> global_to_qcore(int col, int row) {
    int qcol = col / ItkChip::N_COL_IN_C_COL;
    int qrow = row / ItkChip::N_ROW_IN_Q_ROW;
    int qcol_off = col % ItkChip::N_COL_IN_C_COL;
    int qrow_off = row % ItkChip::N_ROW_IN_Q_ROW;
    return {qcol, qrow, qcol_off, qrow_off};
}

// qcol, qrow, qcol_off, qrow_off to col, row
inline std::tuple<int, int> qcore_to_global(int qcol, int qrow, int qcol_off, int qrow_off) {
    int col = (qcol * ItkChip::N_COL_IN_C_COL) + qcol_off;
    int row = (qrow * ItkChip::N_ROW_IN_Q_ROW) + qrow_off;
    return {col, row};
}

inline int qcore_offset_to_index(int qcol_off, int qrow_off) {
    return qcol_off + (qrow_off * ItkChip::N_COL_IN_C_COL);
}

// Returns qcol_off, qrow_off
inline std::tuple<int, int> qcore_index_to_offset(int index) {
    int row_off = index / ItkChip::N_COL_IN_C_COL;
    int col_off = index % ItkChip::N_COL_IN_C_COL;
    return {col_off, row_off};
}

inline uint64_t qtot_set_hit(uint64_t qtot, int col_off, int row_off, uint8_t tot) {
    int index_shift = qcore_offset_to_index(col_off, row_off) * 4;
    qtot = qtot & ~(0xfUL << index_shift);  // clear space
    return qtot | (tot & 0xfUL) << index_shift;
}

inline uint8_t qtot_get_hit(uint64_t qtot, int col_off, int row_off) {
    return (qtot >> (qcore_offset_to_index(col_off, row_off) * 4)) & 0xf;
}

inline uint16_t hitmap_from_qtot(uint64_t qtot) {
    uint16_t result = 0;
    int col_off;
    int row_off;
    for (int i = 0; i < 16; i++) {
        std::tie(col_off, row_off) = qcore_index_to_offset(i);
        uint8_t tot = qtot_get_hit(qtot, col_off, row_off);
        if (tot != ZERO_TOT) {
            result = result | (1 << i);
        }
    }
    return result;
}

inline void iterate_hitmap(uint16_t hitmap, std::function<void(int, int)> fn) {
    int col_off;
    int row_off;
    for (int i = 0; i < 16; i++) {
        if (((hitmap >> i) & 1) == 1) {
            std::tie(col_off, row_off) = qcore_index_to_offset(i);
            fn(col_off, row_off);
        }
    }
}

// Iterate over the tots. Also iterates empty hits
inline void iterate_qtot(uint64_t qtot, std::function<void(int, int, uint8_t)> fn  // int = offsets
) {
    int col_off;
    int row_off;
    for (int i = 0; i < 16; i++) {
        std::tie(col_off, row_off) = qcore_index_to_offset(i);
        uint8_t tot = qtot_get_hit(qtot, col_off, row_off);
        fn(col_off, row_off, tot);
    }
}

inline int hitmap_count_hits(uint16_t hitmap) {
    int cnt = 0;
    for (int i = 0; i < 16; i++) {
        if (((hitmap >> i) & 1) == 1) {
            cnt++;
        }
    }
    return cnt;
}

}  // namespace itksw::pix::defs
