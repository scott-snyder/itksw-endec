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
