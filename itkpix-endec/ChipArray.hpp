#pragma once

#include <array>
#include <memory>
#include <cstring>
#include <functional>
#include <algorithm>

#include "itkpix-endec/ItkChip.hpp"

namespace itksw::itkpix::endec {

// Defines a general, heap-allocated 2D array storing a value
// at every pixel of the ITkPix
template <typename T>
struct ChipArray final {
    using ArrayType = std::array<std::array<T, ItkChip::nRow>, ItkChip::nCol>;
    // Check whether we can copy the values.
    // Needed for copy constructor
    static_assert(std::is_trivially_copyable<T>::value
      , "ChipArray template type T must be trivially copyable");

    // Constructors

    ChipArray() {
        values = std::make_unique<ArrayType>(); // allocate the memory
    }

    ChipArray(const ChipArray &other) : values(std::make_unique<ArrayType>(*other.values)) {}

    // unique_ptr should handle move constructor well
    ChipArray(ChipArray &&other) noexcept = default;

    // again, unique_ptr should handle that
    ~ChipArray() = default;

    // Standard operators

    ChipArray& operator=(const ChipArray& other) {
        if (this != &other) {
            auto newValues = std::make_unique<ArrayType>(*other.values);
            values.swap(newValues);
        }
        return *this;
    }

    ChipArray& operator=(ChipArray&& other) noexcept = default;

    inline const T& operator()(uint16_t col, uint16_t row) const {
        return (*values)[col][row];
    }

    inline T& operator()(uint16_t col, uint16_t row) {
        return (*values)[col][row];
    }

    inline bool operator==(const ChipArray& other) const {
        return *values == *(other.values);
    }

    inline bool operator!=(const ChipArray& other) const {
        return !(*this == other);
    }

    // Helper functions
    using PixelIterFn = std::function<void(uint16_t col, uint16_t row, T& value)>;
    void iterate_pixels(PixelIterFn fn) const {
        for (int col = 0; col < ItkChip::nCol; col ++) {
            for (int row = 0; row < ItkChip::nRow; row ++) {
                fn(col, row, values[col][row]);
            }
        }
    }

    using PixelMapFn = std::function<T(uint16_t col, uint16_t row, T& value)>;
    void map_pixels(PixelMapFn fn) {
        for (int col = 0; col < ItkChip::nCol; col ++) {
            for (int row = 0; row < ItkChip::nRow; row ++) {
                values[col][row] = fn(col, row, values[col][row]);
            }
        }
    }

    void fill_all(T value) {
        for (auto& row : *values) {
            std::fill(row.begin(), row.end(), value);
        }
    }

    std::unique_ptr<ArrayType> values;
};

}
