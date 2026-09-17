// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/EncCore.hpp"
#include "itksw/pix/endec/intf/Options.hpp"
#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief Higher-level encoder to encode from full hitmaps into a 64-bit frame buffer.
 *
 * A single Encoder instance can be reused across many events instead of being reconstructed per
 * event: clear() to drop the previous output, then initialize() -> encode…() -> finalize(). This
 * avoids per-event construction and output-buffer reallocation.
 */
class Encoder : intf::OutputCallback {
   public:
    /**
     * @brief Construct a new Encoder object
     *
     * @param opt The ITkPix options
     * @param enc_opt Encoding-specific options
     */
    Encoder(intf::Options opt, EncoderOptions enc_opt) : core_(opt, *this, enc_opt) {
    }

    ~Encoder() override = default;

    /**
     * @brief Initialize the encoder
     */
    void initialize() {
        core_.initialize();
    }
    /**
     * @brief Finalize the encoder (flushing buffers)
     */
    void finalize() {
        core_.finalize();
    }

    /**
     * @brief Encode the given hitmap
     *
     * @param tag The tag the event should have
     * @param hmap The hitmap of the event
     */
    void encode(uint8_t tag, const ds::HitMap& hmap) {
        core_.evt_init(tag);
        // Build each quarter core directly from the dense array and hand the finished (hitmap, qtot)
        // pair to the encoder core. This replaces the previous per-pixel add_hit() funnel, which ran
        // a global_to_qcore div/mod plus a current-qcore comparison for every hit. Here the qcore
        // location is known from the loop indices and the in-qcore bit index is computed with cheap
        // shifts/adds. Empty quarter cores are skipped entirely.
        constexpr int N_COL_IN_C_COL = defs::ItkChip::N_COL_IN_C_COL;  // 8
        constexpr int N_ROW_IN_Q_ROW = defs::ItkChip::N_ROW_IN_Q_ROW;  // 2
        for (int qcol = 0; qcol < defs::ItkChip::N_C_COL; ++qcol) {
            const int base_col = qcol * N_COL_IN_C_COL;
            for (int qrow = 0; qrow < defs::ItkChip::N_Q_ROW; ++qrow) {
                const int base_row = qrow * N_ROW_IN_Q_ROW;
                uint16_t hitmap = 0;
                // Accumulate the packed ToTs starting from 0 with a plain OR instead of a
                // read-modify-write clear. The dense hmap already stores each ToT in the 4-bit chip
                // representation (0xf = empty, 0..14 = hit), so OR-ing every pixel's raw ToT into a
                // zeroed accumulator reproduces the canonical qtot exactly: empty pixels contribute
                // 0xf (== QCORE_ZERO_TOT's per-slot value), hit pixels contribute their ToT. This
                // drops the per-pixel mask/clear and, together with the branchless hitmap update
                // below, removes the ~80%-mispredicted "is this pixel empty" branch (occ 0.2).
                uint64_t qtot = 0;
                // ChipArray is stored column-major ([col][row] with rows contiguous), so iterate the
                // two rows of a fixed column back-to-back before moving to the next column: those
                // reads are adjacent in memory, whereas striding across columns for a fixed row
                // jumps N_ROW elements each step.
                for (int col_off = 0; col_off < N_COL_IN_C_COL; ++col_off) {
                    const int col = base_col + col_off;
                    for (int row_off = 0; row_off < N_ROW_IN_Q_ROW; ++row_off) {
                        const uint16_t tot = hmap(col, base_row + row_off);
                        const int index = (row_off * N_COL_IN_C_COL) + col_off;
                        qtot |= (static_cast<uint64_t>(tot) & 0xfUL) << (index * 4);
                        hitmap |= static_cast<uint16_t>(static_cast<unsigned>(tot != defs::ZERO_TOT) << index);
                    }
                }
                if (hitmap != 0) {
                    core_.add_complete_qcore(static_cast<uint16_t>(qcol), static_cast<uint16_t>(qrow), hitmap, qtot);
                }
            }
        }
        core_.evt_done();
    }

    void encode(uint8_t tag, const ds::HitVec& hvec) {
        encode(tag, hvec.hits);
    }

    /**
     * @brief Encode the given hits.
     *
     * The hits may be given in any order; they are sorted into ITkPix quarter-core order before
     * encoding, so the resulting frames are identical to encoding the equivalent dense HitMap.
     *
     * If the caller already holds the hits in quarter-core order (ascending
     * ds::Hit::get_qcore_index()), prefer encode_ordered() to skip the sort.
     *
     * @param tag The tag the event should have
     * @param hvec The hits of the event (only non-zero hits)
     */
    void encode(uint8_t tag, const std::vector<ds::Hit>& hvec) {
        // Sort by quarter-core index (qcol*N_Q_ROW + qrow), matching the order in which
        // iterate_by_q_core visits qcores, so the byte stream is canonical. The key involves a
        // div/mod per hit, so compute it once instead of inside the comparator.
        std::vector<std::pair<size_t, const ds::Hit*>> keyed;
        keyed.reserve(hvec.size());
        for (const auto& hit : hvec) {
            keyed.emplace_back(hit.get_qcore_index(), &hit);
        }
        std::sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

        core_.evt_init(tag);
        for (const auto& [key, hit] : keyed) {
            core_.add_hit(hit->get_col(), hit->get_row(), hit->get_tot());
        }
        core_.evt_done();
    }

    /**
     * @brief Encode hits that are already in quarter-core order.
     *
     * This is the fast path for callers that hold sparse hits pre-sorted by
     * ds::Hit::get_qcore_index() (ascending qcol*N_Q_ROW + qrow). No sort and no copy is performed,
     * so the work is proportional to the number of hits rather than the whole chip, unlike
     * encode(tag, const ds::HitMap&) which scans every pixel.
     *
     * The output is byte-identical to encode(tag, HitMap) / encode(tag, vector<Hit>) for the same
     * set of hits. Hit order within a single quarter core is irrelevant.
     *
     * @param tag The tag the event should have
     * @param hits The hits of the event, sorted by quarter-core index. Passing unordered hits
     * violates the ITkPix QRow ordering and produces QROW_ORDER_ERROR / malformed output.
     */
    void encode_ordered(uint8_t tag, const std::vector<ds::Hit>& hits) {
        core_.evt_init(tag);
        for (const auto& hit : hits) {
            core_.add_hit(hit.get_col(), hit.get_row(), hit.get_tot());
        }
        core_.evt_done();
    }
    // virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

    const std::vector<uint64_t>& get_data() {
        return data_;
    }
    const std::vector<intf::OutputError>& get_errors() {
        return errors_;
    }
    void clear() {
        data_.clear();
        errors_.clear();
    }

   private:
    // Implement output callback interface
    void out_init() override {
    }
    void out_done() override {
    }
    void out_data(uint64_t data) override {
        data_.push_back(data);
    }
    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        errors_.push_back(error);
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }

    EncCore<intf::OutputCallback> core_;

    std::vector<uint64_t> data_;
    std::vector<intf::OutputError> errors_;
};  // Encoder

}  // namespace itksw::pix::endec
