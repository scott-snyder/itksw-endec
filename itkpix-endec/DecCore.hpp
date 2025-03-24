#pragma once

#include <cstdint>
#include <cassert>
#include <span>
#include <tuple>

#include "itkpix-endec/DecoderOptions.hpp"
#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/Bitstream.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

// Map bitstream within a span over 64 bit words (+ an additional previous word)
// The first might be leftover bits from a previous decoding pass
// The purpose is to be able to index the bits as a continuous stream,
// even though they are actually split between frames and separated by headers
// The indexing is done in reading direction, so (number = index % 10)
// 0xhhh-----01234....012 (first word)
// 0xhhh3456789012....890
// 0xhhh1234567890....789
// first should be full frame, or at least contain header, unless it has no bits
class Span64Mapper {
public:
    Span64Mapper
        ( uint64_t first, int first_bits
        , int header_size, const std::span<const uint64_t>& sp
        );

    size_t N_bits();
    size_t N_headers();
    size_t get_frame_offset(); // first bits
    uint64_t get_bits(int start_index, int end_index, bool* wraps_word_out);
    uint64_t get_header(int header_index);
    int header_index(int bit_index);
private:
    // bit index to word, bit_in_word
    std::tuple<int, int> map_global(int index);
    // 0 = first_entry, rest indexes into sp_
    uint64_t get_word(int word_idx);

    uint64_t first_entry_;
    int first_entry_bits_;
    int header_size_;
    const std::span<const uint64_t>& sp_;
};

// TODO Span8Mapper with custom FELIX ordering

class MemStreamProvider : public DecStreamProvider {
public:
    MemStreamProvider(Span64Mapper& mapper);
    ~MemStreamProvider() = default;
    bool peek(int N_bits, uint64_t* out, bool pad=false) override; // pad = fill with 0's if less than N_bits available
    FetchResult fetch(int N_bits, uint64_t* out) override;
    uint64_t get_cur_header() override;

    bool get_leftover(uint64_t* bits_out, int* N_bits_out);
private:
    Span64Mapper& mapper_;
    int cur_pos_; // current reader bit index
};

class DecCore {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;
    using Options = itk::itkpix::endec::Options;

    ~DecCore() = default;
    DecCore(Options opt, EventCallback& cb, bool print=false);

    void initialize();
    void finalize();

    void decode(uint64_t data);
    void decode(const std::span<const uint8_t> buff);
    void decode(const std::span<const uint64_t> buff64);

    inline void decode(const uint8_t *buff, size_t size) { decode({ buff, size }); }
    inline void decode(const uint64_t *buff64, size_t size64) { decode({ buff64, size64 }); }

private:
    Options opt_;
    EventCallback& cb_;
    DecStream dec_stream_;

    // Buffer unprocessed data between calls
    uint64_t leftover_;
    int leftover_bits_;
};

}