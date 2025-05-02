#pragma once

#include <cstdint>
#include <cassert>
#include <span>
#include <tuple>

#include "itkpix-endec/MemStreamProvider.hpp"
#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/Bitstream.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {

template <itk::itkpix::endec::concepts::EventCallback TCallback
    = itk::itkpix::endec::intf::EventCallback> // make generic virtual interface default
class DecCore {
public:
    using Options = itk::itkpix::endec::Options;
    using EventCallback = TCallback;

    ~DecCore() = default;
    DecCore(Options opt, TCallback& cb, TokenOutput* token_out=nullptr);

    void initialize();
    void finalize();

    void decode(uint64_t data);
    void decode(const std::span<const uint8_t> buff);
    void decode(const std::span<const uint64_t> buff64);

    inline void decode(const uint8_t *buff, size_t size) { decode({ buff, size }); }
    inline void decode(const uint64_t *buff64, size_t size64) { decode({ buff64, size64 }); }

private:
    Options opt_;
    TCallback& cb_;
    DecStream<MemStreamProvider, TCallback> dec_stream_;

    // Buffer unprocessed data between calls
    uint64_t leftover_;
    size_t leftover_bits_;
};

}

#include "DecCore.ipp"
