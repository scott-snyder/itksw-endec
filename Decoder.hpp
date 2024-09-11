#pragma once

#include <bit>
#include <bitset>
#include <concepts>
#include <cstdint>
#include <iostream>
#include <type_traits>

#include "BinaryTree.hpp"
#include "Bitstream.hpp"
#include "interfaces/DataBuffer.hpp"
#include "interfaces/DecoderOutput.hpp"
#include "interfaces/ItkChip.hpp"
#include "interfaces/Options.hpp"
#include <bitset>
#include "print_utils.hpp"
static inline print<false> logger;
namespace itkpix::codec {
/**
 * @class StreamDecoder
 * @brief Decode a ITK pixel data stream
 * @tparam T Data buffer type
 * @tparam OutPut The type of output processor
 * @tparam Opts Decoder options
 */
template <itkpix::concepts::DataBuffer T, itkpix::concepts::DecoderOutput OutPut, bool EnableLogging=false>
class StreamDecoder {
  using ItkChip = itkpix::frontend::ItkChip;
  static inline print<EnableLogging> logger;
 public:
  StreamDecoder(T const &data_, OutPut &proc, Options options = Options())
      : data(data_, options.enable_id ? 3 : 0), out(proc), options_(options) {}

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
      if(ccol == 0) return false;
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
      logger.hitmap(hit_map>>(30-len), len, decoded);
      auto hits = std::popcount(decoded);
      auto [result1, tots] = data.fetch(hits * 4);
      logger.tot(tots, hits);
      int hit_count = hits;
      for(int i = 0; i < 16 ; ++i) {
        if((decoded&(1<<i)) == 0) continue;
        auto col_offset = i % 8;
        auto row_offset = i / 8;
        auto col = (ccol-1) * ItkChip::nColInCCol + col_offset;
        auto row = qrow * ItkChip::nRowInQRow + row_offset;
        hit_count--;
        auto tot = (tots >> (hit_count*4)) & 0xf;
        out.add_hit(col, row, tot+1);
      }
      return result;
    };
    bool result;
    std::tie(result, tag) = data.fetch(8);
    logger.tag(tag);
    out.start_event(tag);
    while (data.left() > 6 && ccol!=0) {
      if (is_last) {
        auto success = fetch_ccol();
        if(!success) break;
      };
      fetch_ctrl();
      if (!is_neighbor) {
        bool result;
        std::tie(result, qrow) = data.fetch(8);
        logger.qrow(qrow);
      } else  qrow++;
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
