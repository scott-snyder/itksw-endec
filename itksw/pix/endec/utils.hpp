#pragma once

#include <cassert>
#include <cstdint>
#include <functional>
#include <optional>
#include <tuple>

#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

constexpr uint8_t ZERO_TOT = 0xf;
constexpr uint64_t QCORE_ZERO_TOT = ~0;  // 0xffff....

// Bit-banging functions

template <typename T>
inline size_t N_bits() {
  return sizeof(T) * 8;
}

inline uint64_t mask(size_t N) {
  assert(N <= 64);
  if (N == 64) {
    return ~0;
  } else {
    return (1UL << N) - 1;
  }
}

// Mask first N bits (from LSB)
inline uint64_t mask(int N) {
  assert(N >= 0);
  return mask(static_cast<size_t>(N));
}

template <typename T>
T align_msb(T lsb, int lsb_bits) {
  return lsb << (N_bits<T>() - lsb_bits);
}

// Extract N_extract bits out of lsb-aligned other bits
// Ex. 4 out of 0x000abc -> 0xa
template <typename T>
T lsb_head(T bits, int N_bits, int N_extract) {
  assert(N_extract <= N_bits);
  int shift = N_bits - N_extract;
  return (bits >> shift) & mask(N_extract);
}

// Insert lsb-aligned bits into msb-aligned word (towards lsb)
//   0xAAAAA00000000000
// , 0x000000000000cbbb
// = 0xAAAAAcbbb0000000
// A = dest, b = insert
template <typename T>
T insert_lsb_in_msb(T dest, int dest_bits, T insert_lsb, int insert_bits) {
  int trailing_zeros = sizeof(T) * 8 - insert_bits - dest_bits;
  return dest | (insert_lsb << trailing_zeros);
}

// Extract bits from from to downto, including the positions.
// E.g. 0xaa[from=3,downto=0]=0xa
template <typename T>
inline T bit_extract(T val, size_t from, size_t downto) {
  assert(from <= N_bits<T>());
  assert(downto <= N_bits<T>());
  assert(from >= downto);
  return (val >> downto) & static_cast<T>(mask(from - downto + 1));
}

// Sets bits from:downto to value new_val_lsb[N:0], with N of the
// appropriate size to be inserted
template <typename T>
inline T bit_set(T val, size_t from, size_t downto, T new_val_lsb) {
  assert(from <= N_bits<T>());
  assert(downto <= N_bits<T>());
  assert(from >= downto);
  size_t N = from - downto + 1;
  // clear insert position
  val = val & (~(mask(N) << downto));
  // insert
  val = val | ((new_val_lsb & mask(N)) << downto);
  return val;
}

// Flip a bit
template <typename T>
inline T bit_flip(T val, size_t idx) {
  T mask = 1UL << idx;
  return (val & (~mask)) | ((~(val & mask)) & mask);
}

// Chip format related functions

inline int reserved_bits(intf::Options& options) {
  int reserved = 1;  // ES/NS
  if (options.en_chip_id) {
    reserved += 2;
  }
  return reserved;
}

// Checks if the options are such that the ITkPix inserts a full
// empty frame if less than 6 bits are left after EOS.
inline bool is_filler_frame_en(intf::Options& options) { return options.en_eos; }

// Helper to read chip id position in frame
inline uint8_t read_chip_id(uint64_t frame) {
  return static_cast<uint8_t>(bit_extract<uint64_t>(frame, 62, 61));
}

// Check if frame has chip ID according to allowed mask (Nth bit = chip ID N allowed)
inline bool check_chip_id(uint64_t frame, uint8_t allowed_mask) {
  return ((allowed_mask >> read_chip_id(frame)) & 1) == 1;
}

// Read NS/ES bit
inline uint8_t read_header(uint64_t frame) {
  return static_cast<uint8_t>(bit_extract<uint64_t>(frame, 63, 63));
}

// returns the index of the next stream end after start_index.
// Or empty, if no end is found
inline std::optional<size_t> find_eos_rd53b(const uint64_t* buffer, size_t buffer_size, size_t start_index, uint8_t chip_id_mask=0b1111) {
  assert(buffer);
  assert(start_index < buffer_size);

  size_t cur_index = start_index;
  while (cur_index + 1 < buffer_size) {
    uint64_t next_word = buffer[cur_index + 1];
    if (read_header(next_word) == 1 && check_chip_id(next_word, chip_id_mask)) {
      // Next word has new stream -> current stream ends
      return cur_index;
    }
    cur_index += 1;
  }

  return {};
}

// returns the index of the next stream end after start_index.
// Or empty, if no end is found
inline std::optional<size_t> find_eos_rd53c(const uint64_t* buffer, size_t buffer_size, size_t start_index, uint8_t chip_id_mask=0b1111) {
  assert(buffer);
  assert(start_index < buffer_size);

  size_t cur_index = start_index;
  while (cur_index < buffer_size) {
    uint64_t cur_word = buffer[cur_index];
    if (read_header(cur_word) == 1 && check_chip_id(cur_word, chip_id_mask)) {
      // potential filler frame
      if (cur_index + 1 < buffer_size && buffer[cur_index + 1] == 0) {
        return cur_index + 1;
      }
      // Current frame has end of stream
      return cur_index;
    }
    cur_index += 1;
  }
  return {};
}

// Chip coordinate transformations

// Global coordinates to qcol, qrow, qcol_off, qrow_off
inline std::tuple<int, int, int, int> global_to_qcore(int col, int row) {
  int qcol = col / ItkChip::nColInCCol;
  int qrow = row / ItkChip::nRowInQRow;
  int qcol_off = col % ItkChip::nColInCCol;
  int qrow_off = row % ItkChip::nRowInQRow;
  return {qcol, qrow, qcol_off, qrow_off};
}

// qcol, qrow, qcol_off, qrow_off to col, row
inline std::tuple<int, int> qcore_to_global(int qcol, int qrow, int qcol_off, int qrow_off) {
  int col = qcol * ItkChip::nColInCCol + qcol_off;
  int row = qrow * ItkChip::nRowInQRow + qrow_off;
  return {col, row};
}

inline int qcore_offset_to_index(int qcol_off, int qrow_off) {
  return qcol_off + qrow_off * ItkChip::nColInCCol;
}

// Returns qcol_off, qrow_off
inline std::tuple<int, int> qcore_index_to_offset(int index) {
  int row_off = index / ItkChip::nColInCCol;
  int col_off = index % ItkChip::nColInCCol;
  return {col_off, row_off};
}

inline uint64_t qtot_set_hit(uint64_t qtot, int col_off, int row_off, uint8_t tot) {
  int index_shift = qcore_offset_to_index(col_off, row_off) * 4;
  qtot = qtot & ~(0xfUL << index_shift);  // clear space
  return qtot | (tot & 0xfUL) << index_shift;
}

inline uint8_t qtot_get_hit(uint64_t qtot, int col_off, int row_off) {
  return (qtot >> (qcore_offset_to_index(col_off, row_off) * 4)) & 0xf;
}

inline uint16_t hitmap_from_qtot(uint64_t qtot) {
  uint16_t result = 0;
  int col_off;
  int row_off;
  for (int i = 0; i < 16; i++) {
    std::tie(col_off, row_off) = qcore_index_to_offset(i);
    uint8_t tot = qtot_get_hit(qtot, col_off, row_off);
    if (tot != ZERO_TOT) {
      result = result | (1 << i);
    }
  }
  return result;
}

inline void iterate_hitmap(uint16_t hitmap, std::function<void(int, int)> fn) {
  int col_off, row_off;
  for (int i = 0; i < 16; i++) {
    if (((hitmap >> i) & 1) == 1) {
      std::tie(col_off, row_off) = qcore_index_to_offset(i);
      fn(col_off, row_off);
    }
  }
}

// Iterate over the tots. Also iterates empty hits
inline void iterate_qtot(uint64_t qtot, std::function<void(int, int, uint8_t)> fn  // int = offsets
) {
  int col_off;
  int row_off;
  for (int i = 0; i < 16; i++) {
    std::tie(col_off, row_off) = qcore_index_to_offset(i);
    uint8_t tot = qtot_get_hit(qtot, col_off, row_off);
    fn(col_off, row_off, tot);
  }
}

inline int hitmap_count_hits(uint16_t hitmap) {
  int cnt = 0;
  for (int i = 0; i < 16; i++) {
    if (((hitmap >> i) & 1) == 1) {
      cnt++;
    }
  }
  return cnt;
}

}  // namespace itksw::pix::endec
