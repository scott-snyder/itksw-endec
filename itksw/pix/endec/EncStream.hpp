// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <array>
#include <bit>
#include <cassert>
#include <cstdint>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/QCoreHit.hpp"
#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/intf/EncCore.hpp"
#include "itksw/pix/endec/intf/Options.hpp"
#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief Class for encoding the ITkPix bit stream from the hits.
 *
 * The user needs to make sure to call the functions in a way where
 * for a given QCol, the QRow values only ever increase.
 * One shall also input the data only QCore by QCore
 * (so don't return to a QCore that was already processed).
 *
 * @tparam TStreamCallback The stream output callback
 */
template <concepts::StreamCallback TStreamCallback = intf::StreamCallback>  // make generic virtual interface default
class EncStream {
   public:
    using OutputCallback = TStreamCallback;

    /**
     * @brief Construct a new EncStream object
     */
    EncStream() = delete;
    /**
     * @brief Destroy the EncStream object
     */
    ~EncStream() = default;
    /**
     * @brief Construct a new EncStream object
     *
     * @param opt The encoding options used
     * @param cb The output callback
     * @param enable_tag True for adding tag in the output (which is the case for ITkPix)
     */
    EncStream(intf::Options opt, OutputCallback& cb) : opt_(opt), cb_(cb) {
    }

    /**
     * @brief Initialize the encoder
     */
    void initialize() {
        cb_.stream_init();
        reset_state();
    }

    /**
     * @brief Finalize the encoder
     */
    void finalize() {
        cb_.stream_done();
    }

    /**
     * @brief Start the first event of the stream.
     * @param tag The tag of the event.
     */
    void evt_init(uint8_t tag) {
        cb_.stream_bits(tag, 8);
    }

    /**
     * @brief Start the second event of the stream.
     * @param tag The tag of the event.
     */
    void evt_next(uint8_t tag) {
        cb_.stream_bits(0x700 | tag, 11);
    }

    /**
     * @brief End the current event.
     */
    void evt_done() {
        flush_current_qcore();
        flush_buffered_qcore(-1);
        reset_state();
    }

    /**
     * @brief Add a hit to the output.
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        add_hit_internal(col, row, tot);
    }

    /**
     * @brief Add a fully-built quarter core directly.
     *
     * Fast path for callers (e.g. dense HitMap encoding) that already gather a whole quarter core's
     * hitmap and packed ToTs. This bypasses the per-hit coordinate conversion (global_to_qcore) and
     * the current-qcore accumulation done by add_hit(); it feeds straight into the two-level
     * buffering that determines the is_last / is_neighbour bits.
     *
     * Quarter cores must be supplied in ascending quarter-core order (qcol major, qrow minor),
     * matching add_hit()'s contract. hitmap must be non-zero (empty qcores are skipped by the
     * caller). No bounds checking is performed; the caller guarantees a valid, non-empty qcore.
     *
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hitmap The 16-bit hitmap of the quarter core
     * @param qtot The packed 16x4-bit ToTs (empty pixels are 0xf)
     */
    void add_complete_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap, uint64_t qtot) {
        if (current_qcore_valid_) {
            flush_current_qcore();
        }
        current_qcore_.set_qcol(qcol);
        current_qcore_.set_qrow(qrow);
        current_qcore_.set_hitmap(hitmap);
        current_qcore_.set_qtot(qtot);
        current_qcore_valid_ = true;
    }

    /**
     * @brief Add hits of a QCore by hitmap
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap (1 bit for each pixel)
     * @param tots The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid exactly if the hitmap is 1 for
     * that pixel.
     */
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
        int tot_ptr = defs::hitmap_count_hits(hmap);  // index into 4-bit chunks in ToT
        for (int index = 15; index >= 0; index--) {
            int col_off;
            int row_off;
            std::tie(col_off, row_off) = defs::qcore_index_to_offset(index);
            if (((hmap >> index) & 1) == 1) {
                uint8_t tot = (tots >> (tot_ptr * 4)) & 0xf;
                tot_ptr -= 1;

                int col;
                int row;
                std::tie(col, row) = defs::qcore_to_global(qcol, qrow, col_off, row_off);
                add_hit_internal(col, row, tot);
            }
        }
    }

    /**
     * @brief Add hits of a QCore
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid if it is not 0xf.
     */
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
        for (int index = 15; index >= 0; index--) {
            int col_off;
            int row_off;
            std::tie(col_off, row_off) = defs::qcore_index_to_offset(index);
            int col;
            int row;
            std::tie(col, row) = defs::qcore_to_global(qcol, qrow, col_off, row_off);

            uint8_t tot = defs::qtot_get_hit(qtot, col_off, row_off);
            add_hit_internal(col, row, tot);
        }
    }

   private:
    void reset_state() {
        last_q_row_.fill(-1);
        last_sent_qcol_ = -1;
        buffered_valid_ = false;
        buffered_qcore_ = ds::QCoreHit();
        current_qcore_ = ds::QCoreHit();
        current_qcore_valid_ = false;
    }

    /**
     * @return ABORT
     */
    bool throw_error(uint8_t qcol, uint8_t qrow, intf::OutputErrorCode code) {
        intf::OutputError err{.code = code, .qcol = qcol, .qrow = qrow};
        auto ret = cb_.on_error(err);
        return ret == intf::ErrorRecoveryStrategy::DROP_EVENT;
    }

    // Funnel each add_hit/add_hmap/add_qcore call through this
    // for simplicity, even though calling add_hmap/add_qcore
    // already guarantees the qcore to be complete.
    // This is more or less a consequence of add_hit
    // being part of the interfaces
    void add_hit_internal(uint16_t col, uint16_t row, uint16_t tot) {
        // Resolve the global coordinate into the quarter-core location and in-qcore offsets exactly
        // once; the previous code re-derived these (integer div/mod) up to three times per hit via
        // QCoreHit's constructor/set_hit.
        int qcol;
        int qrow;
        int qcol_off;
        int qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = defs::global_to_qcore(col, row);

        // Bound checking
        if (qcol < 0 || qcol >= defs::ItkChip::N_C_COL) {
            if (throw_error(qcol, qrow, intf::OutputErrorCode::QCOL_RANGE_ERROR)) {
                return;
            }
        }
        if (qrow < 0 || qrow >= defs::ItkChip::N_Q_ROW) {
            if (throw_error(qcol, qrow, intf::OutputErrorCode::QROW_RANGE_ERROR)) {
                return;
            }
        }
        if (tot == defs::ZERO_TOT) {
            if (throw_error(qcol, qrow, intf::OutputErrorCode::TOT_NOHIT_ERROR)) {
                return;
            }
        }

        if (current_qcore_valid_ && current_qcore_.get_qcol() == qcol && current_qcore_.get_qrow() == qrow) {
            current_qcore_.set_offset_hit(qcol_off, qrow_off, static_cast<uint8_t>(tot));  // accumulate
        } else {
            if (current_qcore_valid_) {
                flush_current_qcore();
            }
            current_qcore_.reset_to(static_cast<uint16_t>(qcol), static_cast<uint16_t>(qrow), qcol_off, qrow_off,
                                    static_cast<uint8_t>(tot));
            current_qcore_valid_ = true;
        }
    }

    void flush_current_qcore() {
        if (!current_qcore_valid_) return;

        int qcol = current_qcore_.get_qcol();
        // false because current is in the same qcol
        if (!flush_buffered_qcore(qcol)) {
            return;
        }
        buffered_qcore_ = current_qcore_;
        buffered_valid_ = true;
        current_qcore_valid_ = false;
    }

    // return success
    bool flush_buffered_qcore(int new_qcol) {
        if (!buffered_valid_) return true;

        int buffered_qcol = buffered_qcore_.get_qcol();
        int buffered_qrow = buffered_qcore_.get_qrow();
        bool is_last = (new_qcol != buffered_qcol);
        bool is_neighbour = false;
        int last_qrow = last_q_row_[buffered_qcol];
        if (last_qrow >= 0 && last_qrow == buffered_qrow - 1) {
            is_neighbour = true;
        } else if (last_qrow > buffered_qrow) {
            if (throw_error(buffered_qcol, buffered_qrow, intf::OutputErrorCode::QROW_ORDER_ERROR)) {
                return false;
            }
        }

        if (last_sent_qcol_ != buffered_qcol) {
            cb_.stream_bits(buffered_qcol + 1, 6);
        }
        cb_.stream_bits(is_last ? 1 : 0, 1);
        cb_.stream_bits(is_neighbour ? 1 : 0, 1);
        if (!is_neighbour) {
            cb_.stream_bits(buffered_qcore_.get_qrow(), 8);
        }

        // The QCoreHit already stores the hitmap and packed ToTs. The old code re-scanned all 16
        // pixels (calling qcore_offset_to_index per pixel) to rebuild a lut_index that is, by
        // construction, identical to the stored hitmap. Use the hitmap directly and gather the ToTs
        // by walking its set bits in ascending index order (BMI2 tzcnt + clear-lowest-set-bit),
        // matching the decoder-side hitmap handling.
        uint16_t lut_index = buffered_qcore_.get_hitmap();

        if (!opt_.raw_hitmap) {
            uint32_t encoded;
            auto len = BinaryTreeLUT::encode(lut_index, encoded);
            cb_.stream_bits(encoded >> (30 - len), len);
        } else {
            cb_.stream_bits(lut_index, 16);
        }
        if (!opt_.drop_tot) {
            uint64_t qtot = buffered_qcore_.get_qtot();
            uint16_t bits = lut_index;
            while (bits != 0) {
                int index = std::countr_zero(bits);
                cb_.stream_bits((qtot >> (index * 4)) & 0xf, 4);
                bits &= static_cast<uint16_t>(bits - 1);  // clear lowest set bit
            }
        }

        last_sent_qcol_ = buffered_qcol;
        last_q_row_[buffered_qcol] = buffered_qrow;
        buffered_valid_ = false;
        return true;
    }

    intf::Options opt_;
    OutputCallback& cb_;

    /**
     * @brief Memory for keeping track of the last processed QRow for each QCol,
     * as required by ITkPix protocol. (affects the is_neighbour bit)
     */
    std::array<int, defs::ItkChip::N_C_COL> last_q_row_{-1};
    /**
     * @brief The QCol that was last sent (affects the is_last bit)
     */
    int last_sent_qcol_{-1};
    /**
     * @brief Do we have valid data in the buffered QCore?
     */
    bool buffered_valid_{false};
    /**
     * @brief The previous qcore that is buffered while the current one is being processed.
     * We need this two-level buffering to determine the 2 status bits (is_last, is_neighbour)
     */
    ds::QCoreHit buffered_qcore_;
    /**
     * @brief Collect hits of the current QCore.
     */
    ds::QCoreHit current_qcore_;
    /**
     * @brief Do we have valid data in the current QCore.
     *
     */
    bool current_qcore_valid_ = false;
};

static_assert(concepts::EncCore<EncStream<intf::StreamCallback>>);

}  // namespace itksw::pix::endec
