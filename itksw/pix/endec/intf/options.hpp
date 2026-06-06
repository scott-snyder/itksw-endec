// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file options.hpp
 * @brief ITkPix common Encoder/Decoder options.
 */
#pragma once

namespace itksw::pix::endec::intf {

/// @brief Common encoder/decoder options.
struct Options {
  bool en_chip_id = true;   /// En. Chip ID
  bool en_l1id = false;     /// En. Trig ID
  bool en_bcid = false;     /// En. BCID
  bool en_crc = false;      /// En. CRC
  bool en_eos = true;       /// EoS marker
  bool drop_tot = false;    /// Drop ToT
  bool raw_hitmap = false;  /// Raw Map

  bool operator==(const Options& other) const = default;
};

inline int reserved_bits(Options& options) {
  int reserved = 1;  // ES/NS
  if (options.en_chip_id) {
    reserved += 2;
  }
  return reserved;
}

}  // namespace itksw::pix::endec::intf
