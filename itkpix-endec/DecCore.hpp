#pragma once

#include <cstdint>
#include <cassert>
#include <span>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/MemStreamProvider.hpp"
#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/DataFormat.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

template <itk::itkpix::endec::concepts::EventCallback TCallback
    = itk::itkpix::endec::intf::EventCallback> // make generic virtual interface default
class DecCore {
public:
    using Options = itk::itkpix::endec::Options;
    using EventCallback = TCallback;

    ~DecCore() = default;
    DecCore(DataFormat fmt, TCallback& cb, TokenOutput* token_out=nullptr);
    // Constructor conforming to interface
    DecCore(Options opt, TCallback& cb, TokenOutput* token_out=nullptr, ChipType chip_type=ChipType::RD53C);

    void initialize();
    void finalize();

    void decode(uint64_t data);
    void decode(const std::span<const uint8_t> buff);
    void decode(const std::span<const uint64_t> buff64);

    inline void decode(const uint8_t *buff, size_t size) { decode({ buff, size }); }
    inline void decode(const uint64_t *buff64, size_t size64) { decode({ buff64, size64 }); }

private:
    std::optional<size_t> find_eos
        (const uint64_t* buffer, size_t buffer_size, size_t start_index) const;
    void decode_buffer();
    // Decode the given buffer, which contains exactly one stream
    void decode_stream(const uint64_t* buff, size_t size);
    
    DataFormat fmt_;
    TCallback& cb_;
    DecStream<MemStreamProvider, TCallback> dec_stream_;

    // Buffer unprocessed data between calls
    // It should at most contain one incomplete event.
    std::vector<uint64_t> buffer_;
};

}

#include "DecCore.ipp"
