#pragma once

#include <cstdint>

namespace itksw::itkpix::endec {

struct IdleFrame {
  bool clock_compensation = false;
  bool channel_bonding = false;
  bool not_ready = false;
  bool strict_alignment = false;
};

enum class AuroraKWord {
  Idle,
  RegBothAutoRead,
  RegFirstAutoRead,
  RegSecondAutoRead,
  RegNoAutoRead,
  Error,
  Unknown
};

// Single register read
struct RegisterRead {
  uint16_t address;
  uint16_t value;
  bool auto_read;
};

struct RegisterFrame {
  uint8_t id;
  bool warning;
  bool error;
  RegisterRead read1;
  RegisterRead read2;
};

enum class ServiceFrameType {
  RegisterFrame,
  RegisterFrameError, // register frame with code 0xcc
  IdleFrame,
  Unknown // unknown K-code
};

struct ServiceFrame {
  ServiceFrameType type;
  union {
    RegisterFrame reg_frame; // valid if type == register frame
    IdleFrame idle_frame; // valid if type == idle frame
  };
};

ServiceFrame decode_service_frame(uint64_t frame);
uint64_t encode_service_frame(const ServiceFrame& frame);

}
