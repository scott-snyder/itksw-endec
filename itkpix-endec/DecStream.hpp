#pragma once

#include <cstdint>
#include <cassert>

#include "itkpix-endec/DecoderOptions.hpp"
#include "itkpix-endec/interface/options.hpp"
#include "itkpix-endec/interface/evtcallback.hpp"
#include "itkpix-endec/interface/deccore.hpp"

namespace itksw::itkpix::endec {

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