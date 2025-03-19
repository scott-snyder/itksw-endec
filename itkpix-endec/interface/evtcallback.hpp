// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 *  @file evtcallback.hpp
 *  @brief Interfaces for ITkPix decoder event callback.
 */
#pragma once

#include <cstdint>
#include <concepts>

namespace itksw::itkpix::endec {

/**
 * @struct EventError
 * @brief Callback on event decoding error.
 */
struct EventError {

  /// @brief Decoding errors.
  enum error_t {
    UNDEFINED         =  0, ///< undefined
    DROPPED_FRAMES    =  1, ///< dropped 64 bit words
    NO_ZERO_CCOL      =  2, ///< no ccol = '000000' at the end of stream
    TRUNCATED_STREAM  =  3, ///< truncated stream
    QCOL_RANGE_ERROR  =  4, ///< qcol out of range
    QROW_RANGE_ERROR  =  5, ///< qrow out of range
    QROW_NOT_ASSIGNED =  6, ///< qrow is not assigned
    QROW_ORDER_ERROR  =  7, ///< incorrect order of qrow
    WRONG_STATE_ERROR =  8, ///< wrong state
    DATA_AFTER_EOS    =  9, ///< dropping data after EOS
    TOT_NOHIT_ERROR   = 10  ///< appeared "no hit" ToT = 0xF, which should never appear
  };

  error_t code; ///< error code
  uint8_t qcol; ///< error qcol
  uint8_t qrow; ///< error qrow

};


namespace intf {

/**
 * @class EventCallback
 * @brief Callback interface for event.
 */
class EventCallback {
public:
  /// @brief Destructor.
  virtual ~EventCallback() = default;

  /// @brief Initialize a new stream and create a new event.
  /// @param tag - trigger tag of a new event
  virtual void evt_init(uint8_t tag) = 0;

  /// @brief Complete the event and start the next one.
  /// @param tag - trigger tag of a new event
  virtual void evt_next(uint8_t tag) = 0;

  /// @brief Complete the event and finalize the stream.
  virtual void evt_done() = 0;

  /// @brief Add hit.
  /// @param col - column
  /// @param row - row
  /// @param tot - tot
  virtual void add_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;

  /// @brief Add quarter core: rawmap is decoded, tots are not decoded.
  /// @param qcol - quarter core column
  /// @param qrow - quarter core row
  /// @param hmap - decoded 16 bit hitmap
  /// @param tots - undecoded ToT bits
  virtual void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) = 0;

  /// @brief Add quarter core: tots are decoded to 64 bit qtot, no-hit marked as 0xF.
  /// @param qcol - quarter core column
  /// @param qrow - quarter core row
  /// @param qtot - decoded 16x4 bits of ToT according to hitmap, no-hit marked as 0xF
  virtual void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) = 0;

  /// @brief Callback on decoding error.
  /// @param error - event error
  /// @return - feedback on error, 0 - continue decoding, 1 - drop the rest of the event
  virtual uint8_t on_error(EventError error) = 0;
};

} // intf


namespace concepts {

template<typename T>
concept EventCallback =
  std::destructible<T> and
  requires(T self, uint8_t tag) {
    { self.evt_init(tag) } -> std::same_as<void>;
    { self.evt_next(tag) } -> std::same_as<void>;
  } and
  requires(T self) {
    { self.evt_done() } -> std::same_as<void>;
  } and
  requires(T self, uint16_t col, uint16_t row, uint16_t tot) {
    { self.add_hit(col, row, tot) } -> std::same_as<void>;
  } and
  requires(T self, uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    { self.add_hmap(qcol, qrow, hmap, tots) } -> std::same_as<void>;
  } and
  requires(T self, uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    { self.add_qcore(qcol, qrow, qtot) } -> std::same_as<void>;
  } and
  requires(T self, EventError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
  };

} // concepts

} // itk::itkpix::decoder
