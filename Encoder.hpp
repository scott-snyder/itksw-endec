#pragma once

#include <iostream>
#include <random>
#include <vector>

#include "BinaryTree.hpp"
#include "EndecCommon.hpp"
#include "Bitstream.hpp"
#include "interfaces/HitMap.hpp"
#include "interfaces/ItkChip.hpp"
#include "interfaces/Options.hpp"

namespace itkpix::codec {

namespace detail {

using DataArray = std::array<uint64_t, 1 << 16>;
using BitStreamArrayWriter = BitStreamWriter<DataArray>;
using BitSreamVectorWriter = BitStreamWriter<std::vector<uint64_t>>;

template <typename Writer = BitSreamVectorWriter, typename ChipTraits = itkpix::frontend::ItkChip>
class Encoder : public ChipTraits {
  using HitMap = itk::data::HitMap;
  using BinaryTreeLUT = itkpix::codec::BinaryTreeLUT;
 public:
  explicit Encoder(Writer::buffer_type *data, Options options = Options{})
      : data_(data), writer_(*data, itkpix::codec::reserved_bits(options)), opts_{options} {}
  void new_stream(Writer::buffer_type *data) {
    data_ = data;
    writer_ = Writer(*data, itkpix::codec::reserved_bits(opts_));
  }
  bool add_event(uint8_t tag, HitMap const &hitmap, bool last = false) {
    if (opts_.enable_tag) {
      if (currEvent_ == 0) {
        writer_.write(tag, 8);
      } else {
        // add internal tag
        uint16_t int_tag = tag | (0xf << 8);
        writer_.write(int_tag, 11);
      }
    }
    encode_event(hitmap);
    currEvent_++;
    if (currEvent_ == opts_.events || last) {
      if (opts_.enable_id) writer_.setHeaders(opts_.chip_id);
      currEvent_ = 0;
      return false;
    }
    return true;
  }
  std::size_t size() const { return writer_.wordSize(); }
  std::size_t bits_left() const { return writer_.left(); }

 private:
  void encode_event(HitMap const &hitmap) {
    auto hit_in_q_core = [&](const uint CCol, const uint QRow) -> bool {
      uint32_t col = CCol * ChipTraits::nColInCCol;
      uint32_t row = QRow * ChipTraits::nRowInQRow;

      for (uint32_t pix_row = row; pix_row < row + ChipTraits::nRowInQRow; pix_row++) {
        for (uint32_t pix_col = col; pix_col < col + ChipTraits::nColInCCol; pix_col++) {
          if (hitmap(pix_col, pix_row)) return true;
        }
      }

      return false;
    };

    auto encode_qcore = [&](const uint nCCol, const uint nQRow) {
      uint32_t col = nCCol * ChipTraits::nColInCCol;
      uint32_t row = nQRow * ChipTraits::nRowInQRow;
      int hits{};
      uint16_t lut_index = 0x0000;
      std::array<uint8_t, 16> tots{};
      int i = 0;
      for (uint32_t pix_row = row; pix_row < row + ChipTraits::nRowInQRow; pix_row++) {
        for (uint32_t pix_col = col; pix_col < col + ChipTraits::nColInCCol; pix_col++) {
          if (hitmap(pix_col, pix_row)) {
            lut_index |= (0x1 << i);
            tots[hits++] = (hitmap(pix_col, pix_row) - 1);
          }
          i++;
        }
      }
      if (opts_.compress_hitmap) {
        uint32_t encoded;
        auto len = BinaryTreeLUT::encode(lut_index, encoded);
        writer_.write(encoded>>(30-len), len);
      } else {
        writer_.write(lut_index, 16);
      }
      if (!opts_.enable_tot) return;
      for (i = 0; i < hits; i++) {
        writer_.write(tots[i], 4);
      }
    };
    auto hit_q_cores = std::array<std::array<bool, ChipTraits::nQRow>, ChipTraits::nCCol>{false};
    auto last_q_row = std::array<uint, ChipTraits::nCol>{0};
    for (uint32_t c_col = 0; c_col < ChipTraits::nCCol; c_col++) {
      for (uint32_t q_row = 0; q_row < ChipTraits::nQRow; q_row++) {
        hit_q_cores[c_col][q_row] = hit_in_q_core(c_col, q_row);
        if (hit_q_cores[c_col][q_row]) last_q_row[c_col] = q_row + 1;
      }
    }

    for (int c_col = 0; c_col < ChipTraits::nCCol; c_col++) {
      if (last_q_row[c_col] == 0) continue;
      writer_.write(c_col + 1, 6);
      int previous_q_row = -99999;
      for (int q_row = 0; q_row < ChipTraits::nQRow; q_row++) {
        if (!hit_q_cores[c_col][q_row]) continue;
        uint32_t is_last = (q_row + 1 == last_q_row[c_col]) ? 1 : 0;
        writer_.write(is_last, 1);

        uint32_t neighbor = (q_row == previous_q_row + 1) ? 1 : 0;
        writer_.write(neighbor, 1);
        if (neighbor == 0) writer_.write(q_row, 8);
        encode_qcore(c_col, q_row);
        previous_q_row = q_row;
      }
    }
  }

  Writer writer_;
  Writer::buffer_type *data_{};
  uint32_t currEvent_{};
  Options opts_{};
};
}
using Encoder = detail::Encoder<>;
}  // namespace itkpix::codec