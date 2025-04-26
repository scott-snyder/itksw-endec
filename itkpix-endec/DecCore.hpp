#pragma once

#include <cstdint>
#include <cassert>
#include <span>
#include <tuple>

#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/Bitstream.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

class MemStreamProvider {
public:
    MemStreamProvider
        (uint64_t leftover, int leftover_bits
         , int reserved_bits, const uint64_t* data, int data_size);

    FetchResult fetch(int N_bits, uint64_t* out);
    bool peek(int N_bits, uint64_t* out, bool pad=false);

    bool get_leftover(uint64_t* bits_out, int* N_bits_out);
private:
    uint64_t cur_word_; // Without header
    int cur_bits_;
    int cur_index_;
    int reserved_bits_;
    const uint64_t* data_;
    int data_size_;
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
    DecStream<MemStreamProvider> dec_stream_;

    // Buffer unprocessed data between calls
    uint64_t leftover_;
    int leftover_bits_;
};

}
