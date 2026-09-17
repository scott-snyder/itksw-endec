// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <variant>

#include "itksw/pix/defs/ChipUtils.hpp"

namespace itksw::pix::endec {

// RD53C Values!!!
// For RD53B the manual says the same but b4 and d2 are swapped.
static constexpr uint8_t KWORD_IDLE = 0x78;
static constexpr uint8_t KWORD_RD53C_REGBOTHAUTOREAD = 0xb4;
static constexpr uint8_t KWORD_REGFIRSTAUTOREAD = 0x55;
static constexpr uint8_t KWORD_REGSECONDAUTOREAD = 0x99;
static constexpr uint8_t KWORD_RD53C_REGNOAUTOREAD = 0xd2;
static constexpr uint8_t KWORD_REGERROR = 0xcc;

static constexpr uint8_t KWORD_RD53B_REGBOTHAUTOREAD = KWORD_RD53C_REGNOAUTOREAD;
static constexpr uint8_t KWORD_RD53B_REGNOAUTOREAD = KWORD_RD53C_REGBOTHAUTOREAD;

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

// Decode

inline AuroraKWord decode_kword_rd53c(uint8_t kword) {
    if (kword == KWORD_IDLE) {
        return AuroraKWord::Idle;
    } else if (kword == KWORD_RD53C_REGBOTHAUTOREAD) {
        return AuroraKWord::RegBothAutoRead;
    } else if (kword == KWORD_REGFIRSTAUTOREAD) {
        return AuroraKWord::RegFirstAutoRead;
    } else if (kword == KWORD_REGSECONDAUTOREAD) {
        return AuroraKWord::RegSecondAutoRead;
    } else if (kword == KWORD_RD53C_REGNOAUTOREAD) {
        return AuroraKWord::RegNoAutoRead;
    } else if (kword == KWORD_REGERROR) {
        return AuroraKWord::Error;
    } else {
        return AuroraKWord::Unknown;
    }
}

inline AuroraKWord decode_kword_rd53b(uint8_t kword) {
    if (kword == KWORD_IDLE) {
        return AuroraKWord::Idle;
    } else if (kword == KWORD_RD53B_REGBOTHAUTOREAD) {
        return AuroraKWord::RegBothAutoRead;
    } else if (kword == KWORD_REGFIRSTAUTOREAD) {
        return AuroraKWord::RegFirstAutoRead;
    } else if (kword == KWORD_REGSECONDAUTOREAD) {
        return AuroraKWord::RegSecondAutoRead;
    } else if (kword == KWORD_RD53B_REGNOAUTOREAD) {
        return AuroraKWord::RegNoAutoRead;
    } else if (kword == KWORD_REGERROR) {
        return AuroraKWord::Error;
    } else {
        return AuroraKWord::Unknown;
    }
}

inline IdleFrame decode_idle_frame(uint64_t frame) {
    bool cc = defs::bit_extract<uint64_t>(frame, 55, 55) == 1;
    bool cb = defs::bit_extract<uint64_t>(frame, 54, 54) == 1;
    bool nr = defs::bit_extract<uint64_t>(frame, 53, 53) == 1;
    bool sa = defs::bit_extract<uint64_t>(frame, 52, 52) == 1;
    return IdleFrame{.clock_compensation = cc, .channel_bonding = cb, .not_ready = nr, .strict_alignment = sa};
}

inline RegisterFrame decode_register_frame(AuroraKWord kword, uint64_t frame) {
    uint64_t id = defs::bit_extract(frame, 55, 54);
    assert(id >= 0 && id <= 3);
    bool warn = defs::bit_extract(frame, 53, 53) == 1;
    bool err = defs::bit_extract(frame, 52, 52) == 1;
    uint64_t adr1 = defs::bit_extract(frame, 51, 42);
    uint64_t val1 = defs::bit_extract(frame, 41, 26);
    uint64_t adr2 = defs::bit_extract(frame, 25, 16);
    uint64_t val2 = defs::bit_extract(frame, 15, 0);
    return RegisterFrame{.id = static_cast<uint8_t>(id),
                         .warning = warn,
                         .error = err,
                         .read1 = RegisterRead{.address = static_cast<uint16_t>(adr1),
                                               .value = static_cast<uint16_t>(val1),
                                               .auto_read = (kword == AuroraKWord::RegBothAutoRead ||
                                                             kword == AuroraKWord::RegFirstAutoRead)},
                         .read2 = RegisterRead{.address = static_cast<uint16_t>(adr2),
                                               .value = static_cast<uint16_t>(val2),
                                               .auto_read = (kword == AuroraKWord::RegBothAutoRead ||
                                                             kword == AuroraKWord::RegSecondAutoRead)}};
}

/**
 * @brief Decode a service frame from a 64-bit ITkPix frame.
 *
 * @param frame The 64-bit ITkPix frame to decode.
 * @param chip RD53C/RD53B use different K-words due to a bug
 * @return ServiceFrame The decoded service frame.
 */
inline ServiceFrame decode_service_frame(uint64_t frame, defs::ChipType chip) {
    uint64_t kword = defs::bit_extract(frame, 63, 56);
    AuroraKWord kword_dec;
    if (chip == defs::ChipType::RD53B) {
        kword_dec = decode_kword_rd53b(kword);
    } else {
        kword_dec = decode_kword_rd53c(kword);
    }
    switch (kword_dec) {
        case AuroraKWord::Idle:
            return ServiceFrame{.type = ServiceFrameType::IdleFrame, .frame = decode_idle_frame(frame)};
        case AuroraKWord::RegBothAutoRead:
        case AuroraKWord::RegFirstAutoRead:
        case AuroraKWord::RegSecondAutoRead:
        case AuroraKWord::RegNoAutoRead:
            return ServiceFrame{.type = ServiceFrameType::RegisterFrame,
                                .frame = decode_register_frame(kword_dec, frame)};
        case AuroraKWord::Error:
            return ServiceFrame{.type = ServiceFrameType::RegisterFrameError};
        case AuroraKWord::Unknown:
            return ServiceFrame{.type = ServiceFrameType::Unknown};
        default:
            assert(false);  // should have been handled by caller
            return ServiceFrame{.type = ServiceFrameType::Unknown};
    }
}

// Encode

inline uint64_t encode_idle_frame(const IdleFrame& idle) {
    auto val = defs::bit_set<uint64_t>(0UL, 63, 56, KWORD_IDLE);
    if (idle.clock_compensation) {
        val = defs::bit_set<uint64_t>(val, 55, 55, 1);
    }
    if (idle.channel_bonding) {
        val = defs::bit_set<uint64_t>(val, 54, 54, 1);
    }
    if (idle.not_ready) {
        val = defs::bit_set<uint64_t>(val, 53, 53, 1);
    }
    if (idle.strict_alignment) {
        val = defs::bit_set<uint64_t>(val, 52, 52, 1);
    }
    return val;
}

inline uint64_t encode_register_frame(const RegisterFrame& reg, defs::ChipType chip) {
    uint64_t val = 0;

    // set k-word
    uint8_t kword = 0;
    if (reg.read1.auto_read && reg.read2.auto_read) {
        if (chip == defs::ChipType::RD53B) {
            kword = KWORD_RD53B_REGBOTHAUTOREAD;
        } else {
            kword = KWORD_RD53C_REGBOTHAUTOREAD;
        }
    } else if (reg.read1.auto_read && !reg.read2.auto_read) {
        kword = KWORD_REGFIRSTAUTOREAD;
    } else if (!reg.read1.auto_read && reg.read2.auto_read) {
        kword = KWORD_REGSECONDAUTOREAD;
    } else {
        if (chip == defs::ChipType::RD53B) {
            kword = KWORD_RD53B_REGNOAUTOREAD;
        } else {
            kword = KWORD_RD53C_REGNOAUTOREAD;
        }
    }
    val = defs::bit_set(val, 63, 56, static_cast<uint64_t>(kword));

    // set fields
    assert(reg.id >= 0 && reg.id <= 3);
    val = defs::bit_set(val, 55, 54, static_cast<uint64_t>(reg.id));
    val = defs::bit_set(val, 53, 53, static_cast<uint64_t>(reg.warning ? 1UL : 0UL));
    val = defs::bit_set(val, 52, 52, static_cast<uint64_t>(reg.error ? 1UL : 0UL));
    val = defs::bit_set(val, 51, 42, static_cast<uint64_t>(reg.read1.address));
    val = defs::bit_set(val, 41, 26, static_cast<uint64_t>(reg.read1.value));
    val = defs::bit_set(val, 25, 16, static_cast<uint64_t>(reg.read2.address));
    val = defs::bit_set(val, 15, 0, static_cast<uint64_t>(reg.read2.value));

    return val;
}

/**
 * @brief Encode a service frame into a 64-bit ITkPix frame.
 *
 * @param frame The service frame to encode.
 * @param chip RD53C/RD53B use different K-words due to a bug
 * @return uint64_t The encoded 64-bit ITkPix frame.
 */
inline uint64_t encode_service_frame(const ServiceFrame& frame, defs::ChipType chip) {
    switch (frame.type) {
        case ServiceFrameType::Unknown:
            return 0UL;
        case ServiceFrameType::RegisterFrameError:
            return defs::bit_set<uint64_t>(0UL, 63, 56, KWORD_REGERROR);
        case ServiceFrameType::RegisterFrame:
            return encode_register_frame(std::get<RegisterFrame>(frame.frame), chip);
        case ServiceFrameType::IdleFrame:
            return encode_idle_frame(std::get<IdleFrame>(frame.frame));
        default:
            assert(false);
            return 0UL;
    }
}

}  // namespace itksw::pix::endec
