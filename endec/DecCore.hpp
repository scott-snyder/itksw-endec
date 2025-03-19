#pragma once

#include <cstdint>
#include <cassert>

#include "endec/DecoderOptions.hpp"
#include "interface/options.hpp"
#include "interface/evtcallback.hpp"
#include "interface/deccore.hpp"

namespace itk::itkpix::endec::codec {

class DecCore {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;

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