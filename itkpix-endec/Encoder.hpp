#pragma once

#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

class Encoder : itk::itkpix::endec::intf::OutputCallback {
public:
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    Encoder(Options opt, EncoderOptions enc_opt);
    ~Encoder() override = default;

    void initialize();
    void finalize();

    void encode(uint8_t tag, const HitMap &hmap);
    void encode(uint8_t tag, const std::vector<Hit> &hvec);
    // virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

    /// properties
    void set_stream(std::vector<uint64_t>* stream);
    std::vector<uint64_t>* get_stream();
private:
    // Implement output callback interface
    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(OutputError error) override;

    EncCore<itk::itkpix::endec::intf::OutputCallback> core_;
    std::vector<uint64_t>* stream_;
}; // Encoder

}
#include "Encoder.ipp"
