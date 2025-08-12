// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 *  @file outcallback.hpp
 *  @brief Interfaces for ITkPix encoder output callback.
 */
#pragma once

#include <cstdint>
#include <concepts>

namespace itksw::pix::endec {

namespace intf {
 
/**
 * @struct OutputError
 * @brief Callback on event decoding error.
 */
struct OutputError {

  /// @brief Encoding errors.
  enum error_t {
    UNDEFINED         = 0, ///< undefined
    QCOL_RANGE_ERROR  = 1, ///< qcol out of range
    QROW_RANGE_ERROR  = 2, ///< qrow out of range
    QROW_ORDER_ERROR  = 3, ///< incorrect order of qrow
    WRONG_STATE_ERROR = 4, ///< wrong state
    TOT_NOHIT_ERROR   = 5  ///< appeared "no hit" ToT = 0xF, which should never appear
  };

  error_t code; ///< error code
  uint8_t qcol; ///< error qcol
  uint8_t qrow; ///< error qrow

};

}

namespace concepts {

template<typename T>
concept OutputCallback =
  std::destructible<T> and
  requires(T self) {
    { self.out_init() } -> std::same_as<void>;
    { self.out_done() } -> std::same_as<void>;
  } and
  requires(T self, uint64_t data) {
    { self.out_data(data) } -> std::same_as<void>;
  } and
  requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
  };

template<typename T>
concept StreamCallback =
  std::destructible<T> and
  requires(T self) {
    { self.stream_init() } -> std::same_as<void>;
    { self.stream_done() } -> std::same_as<void>;
  } and
  requires(T self, uint64_t data, uint8_t num) {
    { self.stream_bits(data, num) } -> std::same_as<void>;
  } and
  requires(T self, intf::OutputError error) {
    { self.on_error(error) } -> std::same_as<uint8_t>;
  };

} // concepts

namespace intf {

/**
 * @class OutputCallback
 * @brief Callback interface for output.
 */
class OutputCallback {
public:
  /// @brief Destructor.
  virtual ~OutputCallback() = default;

  /// @brief Mark start of stream
  virtual void out_init() = 0;

  /// @brief Finalize the stream
  virtual void out_done() = 0;

  /// @brief Output 64-bit data word for current event.
  /// @param data - 64 bit data frame
  virtual void out_data(uint64_t data) = 0;

  /// @brief Callback on encoding error.
  /// @param error - event error
  /// @return - feedback on error, 0 - continue decoding, 1 - drop the rest of the event
  virtual uint8_t on_error(OutputError error) = 0;
};

class StreamCallback {
public:
  virtual ~StreamCallback() = default;
  virtual void stream_init() = 0;
  virtual void stream_done() = 0;
  virtual void stream_bits(uint64_t bits, uint8_t num) = 0;
  virtual uint8_t on_error(OutputError error) = 0;
};

} // intf

static_assert(concepts::OutputCallback<intf::OutputCallback>);
static_assert(concepts::StreamCallback<intf::StreamCallback>);

} // itksw::itkpix::endec
