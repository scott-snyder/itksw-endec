// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cstdint>
#include <format>
#include <functional>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/QCoreHit.hpp"
#include "itksw/pix/ds/concepts/DataFmt.hpp"

namespace itksw::pix::ds {

/**
 * @brief HitVec defines a set of hits on a chip, with only one hit per pixel.
 *
 * The rules are:
 * Each hit position may only be used once.
 * Empty hits are not stored.
 *
 * The methods of this class need to ensure that these rules are followed.
 *
 * HitVec implements the HitMap interface, where each chip pixel has tot value ZERO_TOT unless
 * a different value is saved in the internal list of hits.
 * Thus, it is a more compact alternative to HitMap.
 */
struct HitVec {
    /**
     * @brief Define hit type
     */
    using HitT = Hit;

    /**
     * @brief The vector of hits, which must be accessible as a member
     */
    std::vector<Hit> hits;

    /**
     * @brief Default constructor (empty HitVec)
     */
    HitVec() = default;

    /**
     * @brief Construct a new HitVec object from a vector of hits
     * @param hits
     */
    explicit HitVec(std::vector<HitT>&& hits) {
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitVec object from a vector of hits
     * @param hits
     */
    explicit HitVec(const std::vector<HitT>& hits) {
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitVec object from another HitVec
     * @param hitvec The source HitVec
     */
    HitVec(const HitVec& hitvec) = default;

    /**
     * @brief Construct a new HitVec object from another HitVec
     * @param hitvec The source HitVec
     */
    HitVec(HitVec&& hitvec) noexcept = default;

    /**
     * @brief Construct a new HitVec object from another hit container
     * @param hit_container The source hit container
     */
    template <typename Container>
        requires(!std::same_as<std::remove_cvref_t<Container>, HitVec> &&
                 requires(const Container& hits, const std::function<void(Hit)>& fn) { hits.iterate_hits(fn); })
    explicit inline HitVec(const Container& hit_container) {
        add_hits(hit_container);
    }

    /**
     * @brief Construct a new HitVec object from a vector of QCore hits
     * @param qcore_vec The source vector of QCore hits
     */
    inline explicit HitVec(const std::vector<QCoreHit>& qcore_vec) {
        for (const auto& qcore : qcore_vec) {
            for (size_t qcol_off = 0; qcol_off < defs::ItkChip::N_COL_IN_C_COL; qcol_off++) {
                for (size_t qrow_off = 0; qrow_off < defs::ItkChip::N_ROW_IN_Q_ROW; qrow_off++) {
                    if (!qcore.has_hit(qcol_off, qrow_off)) {
                        continue;
                    }
                    int global_col, global_row;
                    std::tie(global_col, global_row) =
                        defs::qcore_to_global(qcore.get_qcol(), qcore.get_qrow(), qcol_off, qrow_off);
                    add_hit(HitT(global_col, global_row, qcore.get_tot(qcol_off, qrow_off)));
                }
            }
        }
    }

    /**
     * @brief Construct a new HitVec object from the list of hits
     * @param hits The source list of hits
     */
    inline HitVec(std::initializer_list<HitT> hits) {
        add_hits(hits);
    }

    /**
     * @brief Are all of the other hits contained in this HitVec by address AND ToT?
     * Used to check equality by value.
     * @param other The other HitVec to check
     * @return true if all hits are contained, false otherwise
     */
    inline bool contains(const HitVec& other) const {
        return std::ranges::all_of(
            other.hits, [&](const auto& other_hit) { return get_hit(other_hit.col, other_hit.row) == other_hit.tot; });
    }

    /**
     * @brief Check equality by value
     * @param other The other HitVec to check against
     * @return true if equal, false otherwise
     */
    inline bool operator==(const HitVec& other) const {
        // Set-like comparison
        return contains(other) && other.contains(*this);
    }

    /**
     * @brief Check inequality by value
     * @param other The other HitVec to check against
     * @return true if not equal, false otherwise
     */
    inline bool operator!=(const HitVec& other) const {
        return !(this->operator==(other));
    }

    /**
     * @brief Assignment operator
     * @param other The other HitVec to assign from
     * @return HitVec&
     */
    inline HitVec& operator=(const HitVec& other) = default;

    /**
     * @brief Move assignment operator
     * @param other The other HitVec to move from
     * @return HitVec&
     */
    HitVec& operator=(HitVec&& other) noexcept = default;

    /**
     * @brief Reorder hits by QCore coordinates.
     * This is needed if the hits shall be input to the encoder,
     * to avoid QROW_OUT_OF_ORDER errors.
     */
    void reorder_by_qcore() {
        std::sort(hits.begin(), hits.end(),
                  [](const Hit& a, const Hit& b) { return a.get_qcore_index() < b.get_qcore_index(); });
    }

    // HitMap functions

    /**
     * @brief Clear the HitVec
     */
    void clear() {
        hits.clear();
    }

    /**
     * @brief Add a hit to the HitVec
     * @param hit The hit to add
     */
    void add_hit(const HitT& hit) {
        if (hit.get_tot() != defs::ZERO_TOT && std::find(hits.begin(), hits.end(), hit) == hits.end()) {
            hits.push_back(hit);
        }
    }

    /**
     * @brief Add a hit to the HitVec
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        add_hit(HitT(col, row, tot));
    }

    /**
     * @brief Append a hit unconditionally, without the uniqueness/empty-ToT checks of add_hit.
     *
     * This skips the O(n) duplicate scan in @ref add_hit and is intended for callers (e.g. the
     * decoder) that already guarantee each pixel is emitted at most once per event. Using this on
     * the hot path turns the per-event insert cost from O(hits^2) back into O(hits).
     *
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    void append_hit(uint16_t col, uint16_t row, uint16_t tot) {
        hits.emplace_back(col, row, tot);
    }

    /**
     * @brief Add hits from an iterable of Hit objects.
     *
     * @param hits The source hits
     */
    template <typename Hits>
    void add_hits(const Hits& hits) {
        for (auto hit : hits) {
            add_hit(hit);
        }
    }

    /**
     * @brief Add hits from another hit container.
     *
     * @param hits The source hit container
     */
    template <typename Container>
        requires requires(const Container& hits, const std::function<void(Hit)>& fn) { hits.iterate_hits(fn); }
    void add_hits(const Container& hits) {
        hits.iterate_hits([&](Hit hit) { add_hit(hit); });
    }

    /**
     * @brief Add hits of a QCore
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap (1 bit for each pixel)
     * @param tots The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid if it is non-empty (non-0xf)
     */
    void add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
        defs::iterate_qtot(qtot, [&](int qcol_off, int qrow_off, uint8_t tot) {
            add_hit(HitT(qcol + qcol_off, qrow + qrow_off, tot));
        });
    }

    // HitMap interface

    /**
     * @brief Get the ToT value at the specified column and row
     * @param col The pixel column
     * @param row The pixel row
     * @return uint16_t The ToT value
     */
    uint16_t get_hit(uint16_t col, uint16_t row) const {
        auto maybe_hit = std::find_if(hits.begin(), hits.end(),
                                      [&col, &row](Hit hit) { return hit.get_col() == col && hit.get_row() == row; });
        if (maybe_hit == hits.end()) {
            return defs::ZERO_TOT;
        }
        return maybe_hit->get_tot();
    }

    /**
     * @brief Set the ToT value at the specified column and row
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The ToT value
     */
    void set_hit(uint16_t col, uint16_t row, uint16_t tot) {
        add_hit(col, row, tot);
    }

    /**
     * @brief Get the qcore ToT value at the specified quarter core column and row
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @return uint64_t The qcore ToT value
     */
    uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const {
        uint64_t qtot = defs::QCORE_ZERO_TOT;
        for (size_t qcol_off = 0; qcol_off < defs::ItkChip::N_COL_IN_C_COL; qcol_off++) {
            for (size_t qrow_off = 0; qrow_off < defs::ItkChip::N_ROW_IN_Q_ROW; qrow_off++) {
                int global_col;
                int global_row;
                std::tie(global_col, global_row) = defs::qcore_to_global(qcol, qrow, qcol_off, qrow_off);
                qtot = defs::qtot_set_hit(qtot, qcol_off, qrow_off, get_hit(global_col, global_row));
            }
        }
        return qtot;
    }

    /**
     * @brief Set the qcore ToT value at the specified quarter core column and row
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The qcore ToT value
     */
    void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
        add_qcore(qcol, qrow, qtot);
    }

    /**
     * @brief Set the hit at the specified position
     * @param hit
     */
    void set_hit(Hit& hit) {
        set_hit(hit.col, hit.row, hit.tot);
    }

    /**
     * @brief Set the hit at the specified position
     * @param hit
     */
    void set_hit(Hit&& hit) {
        set_hit(hit.col, hit.row, hit.tot);
    }

    /**
     * @brief Iterate over all hits (non-empty ToT values) in the HitVec
     * @param fn The function to call for each hit
     */
    void iterate_hits(std::function<void(Hit hit)> fn) const {
        for (auto& hit : hits) {
            fn(hit);
        }
    }

    std::string to_string() const {
        std::string result = "HitVec[";
        iterate_hits([&](Hit hit) { result += std::format("[{},{},{}],", hit.col, hit.row, hit.tot); });
        if (!result.empty() && result.back() == ',') {
            result.pop_back();
        }
        result += "]";
        return result;
    }

    /**
     * @brief Count the number of hits in the HitVec.
     */
    int count_hits() const {
        return hits.size();
    }

    /**
     * @brief Calculate the occupancy as a fraction of hits to total pixels.
     */
    double occupancy() const {
        return static_cast<double>(hits.size()) / defs::ItkChip::N_PIXELS;
    }
};

static_assert(concepts::HitContainer<HitVec>);

}  // namespace itksw::pix::ds
