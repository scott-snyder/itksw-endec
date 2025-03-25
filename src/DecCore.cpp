#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {

DecCore::DecCore(Options opt, EventCallback& cb, bool print)
    : opt_(opt), cb_(cb), dec_stream_(opt, cb, nullptr, DecCBType::HIT, print) {
    // Check for unimplemented options
    assert(opt.en_l1id == false);
    assert(opt.en_bcid == false);
    assert(opt.en_crc == false);
    assert(opt.drop_tot == false);
    assert(opt.raw_hitmap == false);
}

void DecCore::initialize() {
    leftover_ = 0;
    leftover_bits_ = 0;
    dec_stream_.initialize();
}

void DecCore::finalize() {
    dec_stream_.finalize();
}

void DecCore::decode(uint64_t data) {
    std::vector<uint64_t> vec{data};
    std::span<uint64_t> vec_span(vec.data(), vec.size());
    decode(vec_span);
}

void DecCore::decode(const std::span<const uint8_t> buff) {
    // Just reshuffle for now, but it would be more efficient to
    // have a custom mapper for this case
    std::vector<uint64_t> frames;
    uint64_t current;
    // assert(buff.size()%8 == 0);
    if (buff.size()%8 != 0) {
        cb_.on_error(itk::itkpix::endec::EventError{
            .code = itk::itkpix::endec::EventError::TRUNCATED_STREAM,
            .qcol = 0,
            .qrow = 0
        });
    }
    for (int i = 0; i < buff.size()/8; i++) {
        // BIG TODO: check mapping, I'm going from memory
        // 4.5 6.7 0.1 2.3
        current = 0;
        uint32_t lower = 0;
        uint32_t upper = 0;
        for (int j = 0; j < 8; j ++) {
            if (j < 4) {
                upper = upper << 8;
                upper = upper | buff[i*8 + j];
            }
            else {
                lower = lower << 8;
                lower = lower | buff[i*8 + j];
            }
        }
        current = ((uint64_t) lower) << 32 | upper;
        frames.push_back(current);
    }
    decode(frames);
}

void DecCore::decode(const std::span<const uint64_t> buff64) {
    Span64Mapper mapper
        ( leftover_, leftover_bits_
        , reserved_bits(opt_), buff64
        );
    MemStreamProvider prov(mapper);
    dec_stream_.set_source(&prov);
    dec_stream_.decode_all();

    assert(prov.get_leftover(&leftover_, &leftover_bits_));
    // I think for lifetime reasons I should remove ref. to prov/mapper
    dec_stream_.set_source(nullptr);
}

static_assert(itk::itkpix::endec::concepts::DecCore<DecCore>);

// MemStreamProvider

MemStreamProvider::MemStreamProvider(Span64Mapper& mapper) 
    : mapper_(mapper), cur_pos_(0) {}

bool MemStreamProvider::peek(int N_bits, uint64_t* out, bool pad) {
    if (N_bits == 0) {
        return true;
    }
    int end_pos = cur_pos_ + N_bits - 1;
    bool wraps_word;
    if (end_pos >= mapper_.N_bits()) {
        if (pad) {
            end_pos = mapper_.N_bits() - 1;
            int new_N = end_pos - cur_pos_ + 1;
            *out = mapper_.get_bits(cur_pos_, end_pos, &wraps_word);
            *out = *out << (N_bits - new_N);
        }
        else {
            return false;
        }
    }
    else {
        *out = mapper_.get_bits(cur_pos_, end_pos, &wraps_word);
    }
    return true;
}

FetchResult MemStreamProvider::fetch(int N_bits, uint64_t* out) {
    if (N_bits == 0) {
        return FetchResult::Okay;
    }
    int end_pos = cur_pos_ + N_bits - 1;
    if (end_pos >= mapper_.N_bits()) {
        return FetchResult::OutOfData;
    }
    bool wraps_word;
    *out = mapper_.get_bits(cur_pos_, end_pos, &wraps_word);
    cur_pos_ = end_pos + 1;
    return wraps_word ? FetchResult::HeaderChanged : FetchResult::Okay;
}

uint64_t MemStreamProvider::get_cur_header() {
    assert(cur_pos_ < mapper_.N_bits());
    return mapper_.get_header(mapper_.header_index(cur_pos_));
}

bool MemStreamProvider::get_leftover(uint64_t* bits_out, int* N_bits_out) {
    int end_pos = mapper_.N_bits() - 1;
    if (end_pos - cur_pos_ > 63) {
        return false;
    }
    else {
        *N_bits_out = end_pos - cur_pos_ + 1;
        fetch(*N_bits_out, bits_out);
        return true;
    }
}

// Span64Mapper

Span64Mapper::Span64Mapper
    ( uint64_t first, int first_bits
    , int header_size, const std::span<const uint64_t>& sp
    ) :
    first_entry_(first), first_entry_bits_(first_bits),
    header_size_(header_size), sp_(sp) {
}

size_t Span64Mapper::N_bits() {
    return first_entry_bits_ + sp_.size() * (64 - header_size_);
}

size_t Span64Mapper::N_headers() {
    return first_entry_bits_ == 0 ? sp_.size() : sp_.size() + 1;
}

size_t Span64Mapper::get_frame_offset() {
    return first_entry_bits_;
}

uint64_t Span64Mapper::get_bits(int start_index, int end_index, bool* wraps_word_out) {
    assert(start_index < N_bits() && end_index < N_bits());
    int N = end_index - start_index + 1;
    assert(N <= 64 && N > 0);
    if (N > 64 || N <= 0) {
        end_index = start_index + 63;
    }
    int start_word, end_word, start_bit, end_bit;
    std::tie(start_word, start_bit) = map_global(start_index);
    std::tie(end_word, end_bit) = map_global(end_index);

    // Since this function can return max. 64 bits,
    // the output will either be on the same frame or on
    // two consecutive ones.
    assert(start_word == end_word || start_word+1 == end_word);
    uint64_t result = 0;
    if (start_word == end_word) {
        *wraps_word_out = false;
        // start=v   v=end
        // hhh---xxxxx----
        uint64_t word = get_word(start_word);
        result = (word >> end_bit) & mask(N);
    }
    else if (start_word + 1 == end_word) {
        //     start=v
        // hhh-------xxxxx (first)
        // hhhxxxxx------- (second)
        //        ^=end
        *wraps_word_out = true;
        uint64_t first_word = get_word(start_word);
        uint64_t second_word = get_word(end_word);
        int first_len = start_bit + 1;
        int second_len = 64 - header_size_ - end_bit;
        uint64_t first = first_word & mask(first_len);
        uint64_t second = (second_word >> end_bit) & mask(second_len);
        result = (first << second_len) | second;
    }
    return result;
}

uint64_t Span64Mapper::get_header(int header_index) {
    assert(header_index < N_headers());
    uint64_t word;
    if (first_entry_bits_ == 0) {
        word = sp_[header_index];
    }
    else {
        word = header_index == 0 ? first_entry_bits_ : sp_[header_index - 1];
    }
    return (word >> (64-header_size_)) & mask(header_size_);
}

int Span64Mapper::header_index(int bit_index) {
    int word, bit;
    std::tie(word, bit) = map_global(bit_index);
    return word;
}

// Needs to match get_word!
std::tuple<int, int> Span64Mapper::map_global(int index) {
    assert(index < N_bits() && index >= 0);
    int bits_per_word = 64 - header_size_;

    int word, bit;
    // if no first entry bits this will always get skipped bc. index >= 0
    if (index < first_entry_bits_) {
        //           v=first_entry_bits-1
        // 0xhhh-----01234....012 (first word)
        word = 0;
        bit = first_entry_bits_ - 1 - index;
    }
    else {
        index -= first_entry_bits_; // index is now within sp_;
        word = index / bits_per_word + 1; // + 1 to access sp, not first
        // if index = 0 should take left-most bit, so invert
        // -1 because it's an index
        bit = bits_per_word - (index % bits_per_word) - 1;

    }
    return {word, bit};
}

uint64_t Span64Mapper::get_word(int word_idx) {
    assert(word_idx < sp_.size() + 1); // + 1 for first
    if (word_idx == 0) {
        return first_entry_;
    }
    else {
        return sp_[word_idx - 1];
    }
}

}