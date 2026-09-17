// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <memory>

#include "itksw/pix/defs/ItkChip.hpp"

namespace itksw::pix::ds {

/**
 * @brief Defines a general, heap-allocated 2D array storing a value for every pixel of the ITkPix
 *
 * @tparam T The type of the value to be stored
 */
template <typename T>
struct ChipArray final {
    /**
     * @brief The underlying Array type allocated for each ChipArray instance
     */
    using ArrayType = std::array<std::array<T, defs::ItkChip::N_ROW>, defs::ItkChip::N_COL>;

    // Check whether we can copy the values.
    // Needed for copy constructor
    static_assert(std::is_trivially_copyable<T>::value, "ChipArray template type T must be trivially copyable");

    // Constructors

    /**
     * @brief Construct a new ChipArray with default values for each entry, allocating the memory
     */
    ChipArray() {                                // NOLINT(modernize-use-equals-default)
        values = std::make_unique<ArrayType>();  // allocate the memory
    }

    /**
     * @brief Construct a new ChipArray object from the values of another one
     *
     * @param other The ChipArray from which to take the values
     */
    ChipArray(const ChipArray& other) : values(std::make_unique<ArrayType>(*other.values)) {
    }

    // unique_ptr should handle move constructor well
    /**
     * @brief Move-Construct a new ChipArray object
     *
     * @param other The ChipArray to be consumed
     */
    ChipArray(ChipArray&& other) noexcept = default;

    // again, unique_ptr should handle that
    /**
     * @brief Destroy the ChipArray object, deallocating the memory
     */
    ~ChipArray() = default;

    // Standard operators

    /**
     * @brief Assign the values of another ChipArray, copying them
     *
     * @param other The other ChipArray
     * @return ChipArray& The new ChipArray with the values modified
     */
    ChipArray& operator=(const ChipArray& other) {
        if (this != &other) {
            auto new_values = std::make_unique<ArrayType>(*other.values);
            values.swap(new_values);
        }
        return *this;
    }

    /**
     * @brief Assign the values of another ChipArray
     *
     * @param other The other ChipArray
     * @return ChipArray& The new ChipArray with the values modified
     */
    ChipArray& operator=(ChipArray&& other) noexcept = default;

    /**
     * @brief Access an element of the array
     *
     * @param col The column
     * @param row The row
     * @return const T& The value at the pixel position (col, row)
     */
    const T& operator()(uint16_t col, uint16_t row) const {
        return (*values)[col][row];
    }

    /**
     * @brief Access an element of the array
     *
     * @param col The column
     * @param row The row
     * @return T& The value at the pixel position (col, row)
     */
    T& operator()(uint16_t col, uint16_t row) {
        return (*values)[col][row];
    }

    /**
     * @brief Check equality according to the Pixel values.
     *
     * @param other The ChipArray to compare to
     * @return true They are the same
     * @return false They are not the same
     */
    bool operator==(const ChipArray& other) const {
        return *values == *(other.values);
    }

    /**
     * @brief Check inequality according to the Pixel values.
     *
     * @param other The ChipArray to compare to
     * @return true They are not the same
     * @return false They are the same
     */
    bool operator!=(const ChipArray& other) const {
        return !(*this == other);
    }

    // Helper functions
    /**
     * @brief A function type which takes the values of this array one by one
     */
    using PixelIterFn = std::function<void(uint16_t col, uint16_t row, T& value)>;

    /**
     * @brief Call the given function for all values of the array
     *
     * @param fn The function to call
     */
    void iterate_pixels(PixelIterFn fn) const {
        for (int col = 0; col < defs::ItkChip::N_COL; col++) {
            for (int row = 0; row < defs::ItkChip::N_ROW; row++) {
                fn(col, row, values[col][row]);
            }
        }
    }

    /**
     * @brief A function mapping each value of the array to a new value
     */
    using PixelMapFn = std::function<T(uint16_t col, uint16_t row, T& value)>;

    /**
     * @brief Call the given function for each Pixel and update with the result
     *
     * @param fn The function
     */
    void map_pixels(PixelMapFn fn) {
        for (int col = 0; col < defs::ItkChip::N_COL; col++) {
            for (int row = 0; row < defs::ItkChip::N_ROW; row++) {
                values[col][row] = fn(col, row, values[col][row]);
            }
        }
    }

    /**
     * @brief Fill the array with a constant value
     *
     * @param value The constant value
     */
    void fill_all(T value) {
        for (auto& row : *values) {
            std::fill(row.begin(), row.end(), value);
        }
    }

    /**
     * @brief Pointer to the raw array
     */
    std::unique_ptr<ArrayType> values;
};

}  // namespace itksw::pix::ds
