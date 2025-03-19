#pragma once

#include <cstdint>
#include <cassert>

#include "endec/DecoderOptions.hpp"
#include "interface/options.hpp"
#include "interface/evtcallback.hpp"
#include "interface/deccore.hpp"

namespace itk::itkpix::endec::codec {

class DecStreamProvider {
    virtual ~DecStreamProvider() = 0;
    virtual bool peek(int N_bits, uint32_t* out) = 0;
    virtual bool fetch(int N_bits, uint32_t* out) = 0;
}

class DecStream {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;

    ~DecStream() = default;
    DecStream(Options opt, EventCallback& cb);

    void initialize();
    void finalize();

    void decode_all(); // decode until stream ends

private:
    Options opt_;
    EventCallback& cb_;
};

}