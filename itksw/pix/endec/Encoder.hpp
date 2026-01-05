#pragma once

#include "itksw/pix/endec/EncCore.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/outcallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief Higher-level encoder to encode from full hitmaps into a 64-bit frame buffer.
 */
class Encoder : intf::OutputCallback {
 public:
  /**
   * @brief Construct a new Encoder object
   *
   * @param opt The ITkPix options
   * @param enc_opt Encoding-specific options
   */
  inline Encoder(intf::Options opt, EncoderOptions enc_opt);
  ~Encoder() override = default;

  /**
   * @brief Initialize the encoder
   */
  inline void initialize();
  /**
   * @brief Finalize the encoder (flushing buffers)
   */
  inline void finalize();

  /**
   * @brief Encode the given hitmap
   *
   * @param tag The tag the event should have
   * @param hmap The hitmap of the event
   */
  inline void encode(uint8_t tag, const HitMap& hmap);

  inline void encode(uint8_t tag, const HitVec& hvec);

  /**
   * @brief Encode the given hitmap
   *
   * @param tag The tag the event should have
   * @param hvec The hitmap of the event given as only the non-zero hits
   */
  inline void encode(uint8_t tag, const std::vector<Hit>& hvec);
  // virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

  inline const std::vector<uint64_t>& get_data();
  inline const std::vector<intf::OutputError>& get_errors();
  inline void clear();

 private:
  // Implement output callback interface
  inline void out_init() override;
  inline void out_done() override;
  inline void out_data(uint64_t data) override;
  inline uint8_t on_error(intf::OutputError error) override;

  EncCore<intf::OutputCallback> core_;

  std::vector<uint64_t> data_;
  std::vector<intf::OutputError> errors_;
};  // Encoder

}  // namespace itksw::pix::endec

#include "Encoder.ipp"
