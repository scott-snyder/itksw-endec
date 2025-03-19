#pragma once

#include <cstdint>
#include <cassert>

#include "itkpix-endec/DecoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

class DecCore {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;
    using Options = itk::itkpix::endec::Options;

    ~DecCore() = default;
    DecCore(Options opt, EventCallback& cb);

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
};

}