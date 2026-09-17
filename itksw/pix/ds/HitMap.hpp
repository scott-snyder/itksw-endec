// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdlib>
#include <format>
#include <functional>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/ChipArray.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/QCoreHit.hpp"
#include "itksw/pix/ds/concepts/DataFmt.hpp"

namespace itksw::pix::ds {

/**
 * @brief The hits of an ITkPix event, stored in a 2D array.
 *
 * For a more compact alternative, use HitVec.
 *
 * The ToT is stored as sent from the chip, so 0-14 for a hit and 15 for empty.
 */
struct HitMap final {
    /**
     * @brief The heap-allocated array of ToT values.
     */
    ChipArray<uint16_t> tots;

    /**
     * @brief Construct a new, empty HitMap object
     */
    HitMap() {
        clear();
    }

    /**
     * @brief Construct a new HitMap object from another HitMap
     *
     * @param other The source HitMap
     */
    HitMap(const HitMap& other) {
        tots = ChipArray(other.tots);
    }

    /**
     * @brief Construct a new HitMap object from another HitMap
     *
     * @param other The source HitMap
     */
    HitMap(HitMap&& other) noexcept = default;

    /**
     * @brief Construct a new HitMap object from a vector of hits
     *
     * @param hits The source hits
     */
    explicit HitMap(const std::vector<Hit>& hits) {
        clear();
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitMap object from a vector of hits
     *
     * @param hits The source hits
     */
    explicit HitMap(std::vector<Hit>&& hits) {
        clear();
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitMap object from a list of hits
     *
     * @param hits The source hits
     */
    explicit HitMap(std::initializer_list<Hit> hits) {
        clear();
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitMap object from another hit container
     *
     * @param hits The source hit container
     */
    template <typename Container>
        requires(!std::same_as<std::remove_cvref_t<Container>, HitMap> &&
                 requires(const Container& hits, const std::function<void(Hit)>& fn) { hits.iterate_hits(fn); })
    explicit inline HitMap(const Container& hits) {
        clear();
        add_hits(hits);
    }

    /**
     * @brief Construct a new HitMap object from a vector of QCore hits
     *
     * @param qcore_vec The vector of QCore hits
     */
    explicit inline HitMap(const std::vector<QCoreHit>& qcore_vec) {
        clear();
        for (const auto& qcore : qcore_vec) {
            for (int col_off = 0; col_off < 8; col_off++) {
                for (int row_off = 0; row_off < 2; row_off++) {
                    if (!qcore.has_hit(col_off, row_off)) {
                        continue;
                    }
                    int col;
                    int row;
                    std::tie(col, row) = defs::qcore_to_global(qcore.get_qcol(), qcore.get_qrow(), col_off, row_off);
                    set_hit(col, row, qcore.get_tot(col_off, row_off));
                }
            }
        }
    }

    /**
     * @brief Destroy the HitMap object
     */
    inline ~HitMap() = default;

    /**
     * @brief Copy assignment operator
     *
     * @param other The source HitMap
     * @return HitMap&
     */
    HitMap& operator=(const HitMap& other) = default;

    /**
     * @brief Move assignment operator
     *
     * @param other The source HitMap
     * @return HitMap&
     */
    HitMap& operator=(HitMap&& other) noexcept = default;

    /**
     * @brief Check if two HitMap objects are equal
     *
     * This has to check each individual pixel value, so it is not a fast operation.
     *
     * @param other The source HitMap
     * @return true if equal, false otherwise
     */
    bool operator==(const HitMap& other) const = default;

    /**
     * @brief Check if two HitMap objects are not equal
     *
     * This has to check each individual pixel value, so it is not a fast operation.
     *
     * @param other The source HitMap
     * @return true if not equal, false otherwise
     */
    bool operator!=(const HitMap& other) const = default;

    /**
     * @brief Get a reference to the ToT value at the specified column and row
     *
     * @param col The column index
     * @param row The row index
     * @return const uint16_t& A const reference to the ToT value
     */
    const uint16_t& operator()(uint16_t col, uint16_t row) const {
        return tots(col, row);
    }

    /**
     * @brief Get a reference to the ToT value at the specified column and row
     *
     * @param col The column index
     * @param row The row index
     * @return uint16_t& A reference to the ToT value
     */
    uint16_t& operator()(uint16_t col, uint16_t row) {
        return tots(col, row);
    }

    // Interface concept functions

    /**
     * @brief Clear the HitMap
     */
    void clear() {
        tots.fill_all(defs::ZERO_TOT);
    }

    /**
     * @brief Get the ToT value at the specified column and row
     *
     * @param col The column index
     * @param row The row index
     * @return uint16_t The ToT value
     */
    uint16_t get_hit(uint16_t col, uint16_t row) const {
        return tots(col, row);
    }

    /**
     * @brief Set the ToT value at the specified column and row
     *
     * @param col The column index
     * @param row The row index
     * @param tot The ToT value
     */
    void set_hit(uint16_t col, uint16_t row, uint16_t tot) {
        tots(col, row) = tot;
    }

    /**
     * @brief Append a hit; equivalent to @ref set_hit for a dense map.
     *
     * Provided so decode hot paths can call a single scan-free entry point uniformly across hit
     * containers (see @ref HitVec::append_hit). Writing into the dense array is already O(1).
     *
     * @param col The column index
     * @param row The row index
     * @param tot The ToT value
     */
    void append_hit(uint16_t col, uint16_t row, uint16_t tot) {
        tots(col, row) = tot;
    }

    /**
     * @brief Get the quarter core ToT value at the specified quarter core column and row
     *
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @return uint64_t The quarter core ToT value
     */
    uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const {
        auto qtot = 0;
        for (int col_off = 0; col_off < 8; col_off++) {
            for (int row_off = 0; row_off < 2; row_off++) {
                int col;
                int row;
                std::tie(col, row) = defs::qcore_to_global(qcol, qrow, col_off, row_off);
                auto tot = get_hit(col, row);
                qtot = defs::qtot_set_hit(qtot, col_off, row_off, tot);
            }
        }
        return qtot;
    }

    /**
     * @brief Set the pixel ToT values for a quarter core
     *
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT value
     */
    void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
        for (int col_off = 0; col_off < 8; col_off++) {
            for (int row_off = 0; row_off < 2; row_off++) {
                int col;
                int row;
                std::tie(col, row) = defs::qcore_to_global(qcol, qrow, col_off, row_off);
                auto tot = defs::qtot_get_hit(qtot, col_off, row_off);
                set_hit(col, row, tot);
            }
        }
    }

    // Others

    /**
     * @brief Apply the hit to the HitMap
     * @param hit The Hit object to set
     */
    void set_hit(Hit& hit) {
        tots(hit.col, hit.row) = hit.tot;
    }

    /**
     * @brief Apply the hit to the HitMap
     * @param hit The Hit object to set
     */
    void set_hit(Hit&& hit) {
        tots(hit.col, hit.row) = hit.tot;
    }

    /**
     * @brief Add hits from an iterable of Hit objects.
     *
     * @param hits The source hits
     */
    template <typename Hits>
    void add_hits(const Hits& hits) {
        for (auto hit : hits) {
            set_hit(hit);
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
        hits.iterate_hits([&](Hit hit) { set_hit(hit); });
    }

    // Iterating

    /**
     * @brief Iterate over all hits (non-empty ToT values) in the HitMap
     * @param fn The function to call for each hit
     */
    void iterate_hits(const std::function<void(Hit hit)>& fn) const {
        for (size_t col = 0; col < defs::ItkChip::N_COL; col++) {
            for (size_t row = 0; row < defs::ItkChip::N_ROW; row++) {
                uint16_t tot = get_hit(col, row);
                if (tot != defs::ZERO_TOT) {
                    fn(Hit(col, row, tot));
                }
            }
        }
    }

    std::string to_string() const {
        std::string result = "HitMap[";
        iterate_hits([&](Hit hit) { result += std::format("[{},{},{}],", hit.col, hit.row, hit.tot); });
        if (!result.empty() && result.back() == ',') {
            result.pop_back();
        }
        result += "]";
        return result;
    }

    /**
     * @brief Count the number of hits (non-empty ToT values) in the HitMap.
     */
    int count_hits() const {
        int count = 0;
        iterate_hits([&](Hit hit) {
            (void)hit;
            count += 1;
        });
        return count;
    }

    /**
     * @brief Calculate the occupancy as a fraction of hits to total pixels.
     */
    double occupancy() const {
        return static_cast<double>(count_hits()) / defs::ItkChip::N_PIXELS;
    }
};

static_assert(concepts::HitContainer<HitMap>);

}  // namespace itksw::pix::ds
