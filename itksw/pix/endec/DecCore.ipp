#include <optional>
#include <cstring>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/errors.hpp"

namespace itksw::pix::endec {

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline DecCore<TCallback>::DecCore(DataFormat fmt, TCallback& cb,
                                                          TokenOutput* token_out)
    : fmt_(fmt), cb_(cb), dec_stream_(fmt.options, cb, nullptr, DecCBType::HIT, token_out) {
  // Check for unimplemented options
  // assert(fmt.includes_tag == true);
  assert(fmt.options.en_l1id == false);
  assert(fmt.options.en_bcid == false);
  assert(fmt.options.en_crc == false);
  assert(fmt.options.raw_hitmap == false);
}

// "Legacy" constructor needed to fulfill interface implementation
template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline DecCore<TCallback>::DecCore(intf::Options opt, TCallback& cb,
                                                          TokenOutput* token_out, ChipType chip_type)
    : fmt_(DataFormat{.chip_type = chip_type, .options = opt}),
      cb_(cb),
      dec_stream_(opt, cb, nullptr, DecCBType::HIT, token_out) {
  assert(opt.en_l1id == false);
  assert(opt.en_bcid == false);
  assert(opt.en_crc == false);
  assert(opt.raw_hitmap == false);
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::initialize() {
  buffer_.clear();
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::finalize() {
  if (!buffer_.empty()) {
    // For RD53C we know that the last frame has ES bit set, check for that
    if (fmt_.chip_type == ChipType::RD53C) {
      auto last_frame = buffer_.back();
      if (read_header(last_frame) != 1) {
        intf::EventError error {
          .code = intf::EventError::DROPPED_FRAMES,
          .qcol = 0,
          .qrow = 0
        };
        if (cb_.on_error(error) == 1) { // 1 is code for dropping event
          return;
        }
      }
    }

    decode_buffer();
  }
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::decode(uint64_t data) {
  std::vector<uint64_t> vec{data};
  std::span<uint64_t> vec_span(vec.data(), vec.size());
  decode(vec_span);
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::decode(const std::span<const uint8_t> buff) {
  // assert(buff.size()%8 == 0);
  if (buff.size() % 8 != 0) {
    cb_.on_error(intf::EventError{.code = intf::EventError::TRUNCATED_STREAM, .qcol = 0, .qrow = 0});
  }

  size_t frames = buff.size() / 8;
  // It would be nice to have a version of this function in the future
  // to allow in-place editing of the buffer passed to this function,
  // to save this allocation
  std::vector<uint64_t> buff64(frames);
  std::memcpy(buff64.data(), buff.data(), frames * sizeof(uint64_t));

  // Need to shuffle bytes around:
  // 0x33 0x22 0x11 0x00 0x77 0x66 0x55 0x44
  // -> 0x0011223344556677
  for (auto &frame : buff64)
    frame = (frame >> 32) | (frame << 32);

  std::span<const uint64_t> vec_span(buff64.data(), buff64.size());
  decode(vec_span);
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::decode(const std::span<const uint64_t> buff64) {
  size_t cur_idx = 0;
  const uint64_t* data = buff64.data();
  size_t data_size = buff64.size();

  // First part of the data is dedicated to a potentially unfinished stream
  // left in the buffer
  if (!buffer_.empty()) {
    // If we observe ES for RD53B we know that the buffered data is fully complete
    if (fmt_.chip_type == ChipType::RD53B && data_size > 0 && bit_extract(data[0], 63, 63) == 1) {
      decode_buffer();
      buffer_.clear();
    }

    std::optional<size_t> buffered_end = find_eos(data, data_size, cur_idx);
    bool had_value = buffered_end.has_value();
    size_t end_idx = buffered_end.value_or(data_size - 1);
    buffer_.insert(buffer_.end(), data + cur_idx, data + (end_idx - cur_idx + 1));
    if (had_value) {  // can't decode if we still don't have the full stream
      decode_buffer();
      buffer_.clear();
    }
    cur_idx = end_idx + 1;
  }

  // Decode streams that are fully within buff
  while (cur_idx < data_size) {
    if (data[cur_idx] == 0 && fmt_.chip_type == ChipType::RD53C && is_filler_frame_en(fmt_.options)) {
      // When streaming data from file for RD53C,
      // the ES bit before a filler frame might have already
      // ended the event, so we skip the filler frame in this case.
      cur_idx += 1;
    } else {
      std::optional<size_t> maybe_stream_end = find_eos(data, data_size, cur_idx);
      if (!maybe_stream_end.has_value()) {
        break;
      }

      size_t stream_end = maybe_stream_end.value();
      decode_stream(data + cur_idx, stream_end - cur_idx + 1);
      cur_idx = stream_end + 1;
    }
  }

  // place remaining frames in buffer for later decoding
  if (cur_idx < data_size) {
    buffer_.insert(buffer_.end(), data + cur_idx, data + data_size);
  }
}

template <concepts::EventCallback TCallback>
void DecCore<TCallback>::set_chip_id_filter(uint8_t filter) {
  // Doesn't work if we don't have a chip ID in the frame
  assert(fmt_.options.en_chip_id);
  chip_id_filter_ = filter;
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline std::optional<size_t> DecCore<TCallback>::find_eos(const uint64_t* buffer,
                                                                                 size_t buffer_size,
                                                                                 size_t start_index) const {
  switch (fmt_.chip_type) {
    case ChipType::RD53B:
      return find_eos_rd53b(buffer, buffer_size, start_index, chip_id_filter_);
    case ChipType::RD53C:
      return find_eos_rd53c(buffer, buffer_size, start_index, chip_id_filter_);
  }
  return {};  // should never be reached
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::decode_buffer() {
  decode_stream(buffer_.data(), buffer_.size());
}

template <concepts::EventCallback TCallback>
[[gnu::always_inline]] inline void DecCore<TCallback>::decode_stream(const uint64_t* buff, size_t size) {
  MemStreamProvider prov(buff, size, static_cast<size_t>(64 - reserved_bits(fmt_.options)), chip_id_filter_);
  dec_stream_.initialize();
  dec_stream_.set_source(&prov);
  dec_stream_.decode_all();
  dec_stream_.set_source(nullptr);
  dec_stream_.finalize();
}

static_assert(concepts::DecCore<DecCore<intf::EventCallback>>);

}  // namespace itksw::pix::endec
