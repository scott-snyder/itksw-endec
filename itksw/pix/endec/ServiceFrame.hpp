#pragma once

#include <cstdint>
#include <variant>

namespace itksw::pix::endec {

/**
 * @brief The information contained in an ITkPix/Aurora idle frame.
 */
struct IdleFrame {
  /**
   * @brief True, if this is a clock compensation frame.
   */
  bool clock_compensation = false;
  /**
   * @brief True, if this is a channel bonding frame.
   */
  bool channel_bonding = false;
  /**
   * @brief True, if this is a not ready frame.
   */
  bool not_ready = false;
  /**
   * @brief True, if the sender requires strict alignment.
   */
  bool strict_alignment = false;
};

/**
 * @brief The K-word values used in the ITkPix/Aurora protocol.
 *
 * These are used to identify the type of service frame.
 */
enum class AuroraKWord {
  /**
   * @brief Idle frame K-value
   */
  Idle,
  /**
   * @brief A register read frame, with both fields being auto-read.
   */
  RegBothAutoRead,
  /**
   * @brief A register read frame, with the first field being auto-read.
   */
  RegFirstAutoRead,
  /**
   * @brief A register read frame, with the second field being auto-read.
   */
  RegSecondAutoRead,
  /**
   * @brief A register read frame, with no fields being auto-read.
   */
  RegNoAutoRead,
  /**
   * @brief An error frame.
   */
  Error,
  /**
   * @brief An invalid K-word, which could not be decoded.
   */
  Unknown
};

/**
 * @brief Defines a single register read result.
 */
struct RegisterRead {
  /**
   * @brief The address of the register that was read.
   */
  uint16_t address;
  /**
   * @brief The value read from the register.
   */
  uint16_t value;
  /**
   * @brief True, if this register read was performed automatically.
   */
  bool auto_read;
};

/**
 * @brief Defines a register frame, which contains two register reads.
 */
struct RegisterFrame {
  /**
   * @brief The chip ID of the chip which sent this frame.
   */
  uint8_t id;
  /**
   * @brief True, if the ITkPix issued a warning.
   */
  bool warning;
  /**
   * @brief True, if the ITkPix issued an error.
   */
  bool error;
  /**
   * @brief The first register read.
   */
  RegisterRead read1;
  /**
   * @brief The second register read.
   */
  RegisterRead read2;
};

/**
 * @brief Defines the type of service frame.
 */
enum class ServiceFrameType {
  /**
   * @brief A register frame, which contains two register reads.
   */
  RegisterFrame,
  /**
   * @brief A register frame with an error.
   *
   * The error code is 0xcc.
   */
  RegisterFrameError,
  /**
   * @brief An idle frame.
   */
  IdleFrame,
  /**
   * @brief An unknown K-code, which cannot be decoded.
   */
  Unknown
};

/**
 * @brief A service frame, which can be either a register frame or an idle frame.
 *
 * This is used to decode the service frames sent by the ITkPix/Aurora protocol.
 */
struct ServiceFrame {
  ServiceFrameType type;
  std::variant<std::monostate, RegisterFrame, IdleFrame> frame;
};

/**
 * @brief Decode a service frame from a 64-bit ITkPix frame.
 *
 * @param frame The 64-bit ITkPix frame to decode.
 * @param chip RD53C/RD53B use different K-words due to a bug
 * @return ServiceFrame The decoded service frame.
 */
inline ServiceFrame decode_service_frame(uint64_t frame, ChipType chip);
/**
 * @brief Encode a service frame into a 64-bit ITkPix frame.
 *
 * @param frame The service frame to encode.
 * @param chip RD53C/RD53B use different K-words due to a bug
 * @return uint64_t The encoded 64-bit ITkPix frame.
 */
inline uint64_t encode_service_frame(const ServiceFrame& frame, ChipType chip);

}  // namespace itksw::pix::endec

#include "ServiceFrame.ipp"
