/*!
 *  @file errors.hpp
 *  @brief Interfaces for ITkPix encoder error structs.
 */

#pragma once
#include <cstdint>

namespace itksw::pix::endec {

namespace intf {

/**
 * @struct OutputError
 * @brief Callback on event decoding error.
 */
struct OutputError {
  /// @brief Encoding errors.
  enum error_t {
    UNDEFINED = 0,          ///< undefined
    QCOL_RANGE_ERROR = 1,   ///< qcol out of range
    QROW_RANGE_ERROR = 2,   ///< qrow out of range
    QROW_ORDER_ERROR = 3,   ///< incorrect order of qrow
    WRONG_STATE_ERROR = 4,  ///< wrong state
    TOT_NOHIT_ERROR = 5     ///< appeared "no hit" ToT = 0xF, which should never appear
  };

  error_t code;  ///< error code
  uint8_t qcol;  ///< error qcol
  uint8_t qrow;  ///< error qrow
};

/**
 * @struct EventError
 * @brief Callback on event decoding error.
 */
struct EventError {
  /// @brief Decoding errors.
  enum error_t {
    UNDEFINED = 0,          ///< undefined
    DROPPED_FRAMES = 1,     ///< dropped 64 bit words
    NO_ZERO_CCOL = 2,       ///< no ccol = '000000' at the end of stream
    TRUNCATED_STREAM = 3,   ///< truncated stream
    QCOL_RANGE_ERROR = 4,   ///< qcol out of range
    QROW_RANGE_ERROR = 5,   ///< qrow out of range
    QROW_NOT_ASSIGNED = 6,  ///< qrow is not assigned
    QROW_ORDER_ERROR = 7,   ///< incorrect order of qrow
    WRONG_STATE_ERROR = 8,  ///< wrong state
    DATA_AFTER_EOS = 9,     ///< dropping data after EOS
    TOT_NOHIT_ERROR = 10    ///< appeared "no hit" ToT = 0xF, which should never appear
  };

  error_t code;  ///< error code
  uint8_t qcol;  ///< error qcol
  uint8_t qrow;  ///< error qrow
};

}  // namespace intf
}  // namespace itksw::pix::endec
