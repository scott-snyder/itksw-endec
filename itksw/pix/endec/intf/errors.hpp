/*!
 *  @file errors.hpp
 *  @brief Interfaces for ITkPix encoder error structs.
 */

#pragma once
#include <cstdint>
#include <string>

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

  inline std::string to_string() const {
    std::string result = "OutputError{code=";
    switch (code) {
    case UNDEFINED:
      result += "UNDEFINED";
      break;
    case QCOL_RANGE_ERROR:
      result += "QCOL_RANGE_ERROR";
      break;
    case QROW_RANGE_ERROR:
      result += "QROW_RANGE_ERROR";
      break;
    case QROW_ORDER_ERROR:
      result += "QROW_ORDER_ERROR";
      break;
    case WRONG_STATE_ERROR:
      result += "WRONG_STATE_ERROR";
      break;
    case TOT_NOHIT_ERROR:
      result += "TOT_NOHIT_ERROR";
      break;
    default:
      result += "UNKNOWN";
      break;
    }
    result += ",qcol=" + std::to_string(qcol);
    result += ",qrow=" + std::to_string(qrow);
    result += "}";
    return result;
  }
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

  inline std::string to_string() const {
    std::string result = "EventError{code=";
    switch (code) {
    case UNDEFINED:
      result += "UNDEFINED";
      break;
    case DROPPED_FRAMES:
      result += "DROPPED_FRAMES";
      break;
    case NO_ZERO_CCOL:
      result += "NO_ZERO_CCOL";
      break;
    case TRUNCATED_STREAM:
      result += "TRUNCATED_STREAM";
      break;
    case QCOL_RANGE_ERROR:
      result += "QCOL_RANGE_ERROR";
      break;
    case QROW_RANGE_ERROR:
      result += "QROW_RANGE_ERROR";
      break;
    case QROW_NOT_ASSIGNED:
      result += "QROW_NOT_ASSIGNED";
      break;
    case QROW_ORDER_ERROR:
      result += "QROW_ORDER_ERROR";
      break;
    case WRONG_STATE_ERROR:
      result += "WRONG_STATE_ERROR";
      break;
    case DATA_AFTER_EOS:
      result += "DATA_AFTER_EOS";
      break;
    case TOT_NOHIT_ERROR:
      result += "TOT_NOHIT_ERROR";
      break;
    default:
      result += "UNKNOWN";
      break;
    }
    result += ",qcol=" + std::to_string(qcol);
    result += ",qrow=" + std::to_string(qrow);
    result += "}";
    return result;
  }
};

}  // namespace intf
}  // namespace itksw::pix::endec
