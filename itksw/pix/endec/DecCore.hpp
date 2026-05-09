#pragma once

#include <cassert>
#include <cstdint>
#include <span>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStream.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/MemStreamProvider.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"

namespace itksw::pix::endec {

/**
 * @brief An object for decoding ITkPix data frames into the events contained within. The output is given as
 * calls to a callback object.
 *
 * Calls to this object need to be done in a fixed order:
 * 1. initialize()
 * 2. Repeated calls to the decode() functions
 * 3. finalize()
 *
 * DecCore can handle multiple events present within the data.
 * DecCore can handle incomplete data. If incomplete data is supplied, it will be buffered inside DecCore
 * until a full event is received or finalize() is called.
 *
 * @tparam TCallback The type of the callback object, to be known at compile time.
 */
template <concepts::EventCallback TCallback = intf::EventCallback>  // make generic virtual interface default
class DecCore : public intf::DecCore {
 public:
  using EventCallback = TCallback;

  /**
   * @brief Destroy the DecCore object
   */
  ~DecCore() = default;
  /**
   * @brief Construct a new DecCore object
   *
   * @param fmt The format the input data is expected to have
   * @param cb The callback, to which the decoding result is given
   * @param token_out A separate callback for retrieving the tokens within the stream (for
   * debugging/information). Safe to set to nullptr
   */
  DecCore(DataFormat fmt, TCallback& cb, TokenOutput* token_out = nullptr);
  /**
   * @brief Construct a new DecCore object
   *
   * This is the constructor conforming to the interface definition
   *
   * @param opt The ITkPix format options the data is expected to have
   * @param cb The callback, to which the decoding result is given
   * @param token_out A separate callback for retrieving the tokens within the stream (for
   * debugging/information). Safe to set to nullptr
   * @param chip_type The chip type that created the data (RD53B vs. RD53C)
   */
  DecCore(intf::Options opt, TCallback& cb, TokenOutput* token_out = nullptr,
          ChipType chip_type = ChipType::RD53C);

  /**
   * @brief Initialize the decoder. Call this before decoding any data!
   */
  void initialize();

  /**
   * @brief Finalize the decoder. Call this after inputting the data to process buffered data!
   */
  void finalize();

  /**
   * @brief Decode a single ITkPix frame
   *
   * @param data The 64 bit ITkPix data frame
   */
  void decode(uint64_t data);

  /**
   * @brief Decode a sequence of bytes storing ITkPix frames in the FELIX output order
   *
   * @param buff The FELIX output buffer
   */
  void decode(const std::span<const uint8_t> buff);

  /**
   * @brief Decode a sequence of ITkPix frames
   *
   * @param buff64 The ITkPix frames
   */
  void decode(const std::span<const uint64_t> buff64);

  /**
   * @brief Decode a sequence of bytes storing ITkPix frames in the FELIX output order
   *
   * @param buff Buffer pointer
   * @param size Buffer size
   */
  inline void decode(const uint8_t* buff, size_t size) { decode({buff, size}); }
  /**
   * @brief Decode a sequence of ITkPix frames
   *
   * @param buff64 Buffer pointer
   * @param size64 Buffer size
   */
  inline void decode(const uint64_t* buff64, size_t size64) { decode({buff64, size64}); }

  /**
   * @brief Filter the data by chip ID
   *
   * @param filter Bitmask of which chip ID to enable (bit 0 = enable chip ID 0)
   */
  void set_chip_id_filter(uint8_t filter);

 private:
  /**
   * @brief Search the buffer for the end of an event starting from some index.
   *
   * The behaviour/implementation depends on the chip type.
   *
   * @param buffer The buffer to be searched
   * @param buffer_size The buffer size
   * @param start_index  The starting index. Data before this index will be skipped
   * @return std::optional<size_t> The index of the end of the event, or nothing if it was not found.
   */
  std::optional<size_t> find_eos(const uint64_t* buffer, size_t buffer_size, size_t start_index) const;

  /**
   * @brief Decode what is stored in the DecCore buffer, which stores incomplete events.
   */
  void decode_buffer();

  // Decode the given buffer, which contains exactly one stream
  /**
   * @brief Decode exactly the given data, which is expected to contain exactly one stream
   *
   * @param buff The data pointer
   * @param size The data size
   */
  void decode_stream(const uint64_t* buff, size_t size);

  /**
   * @brief The data format the data is expected to have
   */
  DataFormat fmt_;
  /**
   * @brief Output callback reference
   */
  TCallback& cb_;
  /**
   * @brief Bitmask of which chip ID to enable (bit 0 = enable chip ID 0)
   */
  uint8_t chip_id_filter_ = 0b1111;
  /**
   * @brief Object for decoding of the data stream within the ITkPix frames.
   */
  DecStream<MemStreamProvider, TCallback> dec_stream_;

  /**
   * @brief Storage of data in the case where incomplete events are supplied by the user.
   *
   * Should contain at most one incomplete event.
   */
  std::vector<uint64_t> buffer_;
};

}  // namespace itksw::pix::endec

#include "DecCore.ipp"
