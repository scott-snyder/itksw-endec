#pragma once

#include <bit>
#include <bitset>
#include <concepts>
#include <cstdint>
#include <iostream>
#include <type_traits>

#include "BinaryTree.hpp"
#include "Bitstream.hpp"
#include "EndecCommon.hpp"
#include "interfaces/DataBuffer.hpp"
#include "interfaces/DecoderOutput.hpp"
#include "interfaces/Hit.hpp"
#include "interfaces/ItkChip.hpp"
#include "interfaces/Options.hpp"
#include "print_utils.hpp"
[[maybe_unused]] static inline print<false> logger;
namespace itkpix::codec {

/**
 * @class StreamDecoder
 * @brief Decode a ITK pixel data stream
 * @tparam T Data buffer type
 * @tparam OutPut The type of output processor
 * @tparam Opts Decoder options
 */
using Hit = itk::data::Hit;
template <itkpix::concepts::DataBuffer T, itkpix::concepts::DecoderOutput<Hit> OutPut,
          bool EnableLogging = false>
class StreamDecoder {
  using ItkChip = itkpix::frontend::ItkChip;
  static inline print<EnableLogging> logger;

 public:
  StreamDecoder(T const &data_, OutPut &proc, Options options = Options())
      : data(data_, reserved_bits(options)), out(proc), options_(options) {}

  ~StreamDecoder() = default;

  /**
   * @fn void StreamDecoder::decode()
   * @brief Decode the ITK pixel data stream
   *
   * This function decodes the ITK pixel data stream by reading the compressed
   * data and generating events for each code word and hit map.
   *
   * @note This function assumes that the data buffer is valid and has enough
   *       data to be processed.
   *
   * @note This function uses lambda functions to simplify the code and improve
   *       readability.
   *
   * @note The function guarantees that the bits_processed() function returns
   *       the correct number of processed bits after the function finishes.
   *
   */
  void decode() {
    uint64_t ccol = 999999;
    uint64_t tag;
    uint64_t qrow;
    bool is_neighbor{false}, is_last{true};
    auto fetch_ccol = [&]() mutable -> bool {
      bool result;
      std::tie(result, ccol) = data.fetch(6);
      logger.ccol(ccol);
      if ((ccol >> 3) == 0b111) {  // internal tag
        auto [result1, intTag] = data.fetch(5);
        intTag |= ((ccol & 0b111) << 5);
        bool result2;
        std::tie(result2, ccol) = data.fetch(6);
        logger.internal_tag(intTag);
        out.start_event(intTag);
      }
      if (ccol == 0) return false;
      return result;
    };
    auto fetch_ctrl = [&]() mutable -> bool {
      auto [result, ctrl] = data.fetch(2);
      is_last = (ctrl & 2) == 2;
      is_neighbor = (ctrl & 1) == 1;
      logger.ctrl(ctrl);
      return result;
    };

    auto fetch_hitmap = [&]() -> bool {
      auto [result, hit_map] = data.prefetch(30);
      uint32_t decoded{};
      auto len = BinaryTreeLUT::decode(hit_map, decoded);
      data.advance(len);
      logger.hitmap(hit_map >> (30 - len), len, decoded);
      // auto hits = std::popcount(decoded);
      auto hits = BinaryTreeLUT::hit_lut_length[decoded];
      auto [result1, tots] = data.fetch(hits * 4);
      logger.tot(tots, hits);
      int hit_count = hits;
      auto h = BinaryTreeLUT::hit_lut[decoded];
      uint16_t col_base = (ccol - 1) * ItkChip::nColInCCol;
      uint16_t row_base = qrow * ItkChip::nRowInQRow;
      for (int i = 0; i < hits; ++i) {
        uint16_t col = col_base + uint16_t(h[i].first);
        uint16_t row = row_base + uint16_t(h[i].second);
        hit_count--;
        uint16_t tot = ((tots >> (hit_count * 4)) & 0xf) + 1;
        // hit_cache[i] = {col, row, tot};
        out.add_hit({col, row, tot});
      }
      // out.add_hits(hit_cache.data(), hits);
      return result;
    };
    bool result;
    if (options_.enable_tag){
      std::tie(result, tag) = data.fetch(8);
      logger.tag(tag);
      out.start_event(tag);
    }
    else {
      logger.tag(0);
      out.start_event(0);
    }
    while (data.left() > 6 && ccol != 0) {
      if (is_last) {
        auto success = fetch_ccol();
        if (!success) break;
      }
      fetch_ctrl();
      if (!is_neighbor) {
        bool result;
        std::tie(result, qrow) = data.fetch(8);
        logger.qrow(qrow);
      } else
        qrow++;
      fetch_hitmap();
    }
  }

  std::size_t bits_processed() const { return data.index(); }

 private:
  static inline constexpr uint64_t bit_mask(std::size_t n) { return (uint64_t(1) << n) - 1; }

  BitStreamReader<T> data;
  OutPut &out;
  const Options options_{};
};
}  // namespace itkpix::codec
