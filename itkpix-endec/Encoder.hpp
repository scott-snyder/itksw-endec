#pragma once

#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief Higher-level encoder to encode from full hitmaps into a 64-bit frame buffer.
 */
class Encoder : itk::itkpix::endec::intf::OutputCallback {
public:
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    /**
     * @brief Construct a new Encoder object
     * 
     * @param opt The ITkPix options
     * @param enc_opt Encoding-specific options
     */
    Encoder(Options opt, EncoderOptions enc_opt);
    ~Encoder() override = default;

    /**
     * @brief Initialize the encoder
     */
    void initialize();
    /**
     * @brief Finalize the encoder (flushing buffers)
     */
    void finalize();

    /**
     * @brief Encode the given hitmap
     * 
     * @param tag The tag the event should have
     * @param hmap The hitmap of the event
     */
    void encode(uint8_t tag, const HitMap &hmap);
    /**
     * @brief Encode the given hitmap
     * 
     * @param tag The tag the event should have
     * @param hvec The hitmap of the event given as only the non-zero hits
     */
    void encode(uint8_t tag, const std::vector<Hit> &hvec);
    // virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

    /**
     * @brief Set the output vector to be written to
     * 
     * @param stream The pointer to the output
     */
    void set_stream(std::vector<uint64_t>* stream);
    /**
     * @brief Get the output location 
     */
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