//! Aurora service-frame decode/encode. Rust port of `endec/ServiceFrame.hpp`.
//!
//! Service frames carry idle/clock-compensation markers and register-read results in the
//! ITkPix/Aurora protocol. RD53B and RD53C swap two of the K-word values (a documented chip
//! bug), so decode/encode take the [`ChipType`].

use itksw_defs::{bit_extract, bit_set, ChipType};

// RD53C values. For RD53B the manual says the same but b4 and d2 are swapped.
/// Idle-frame K-word.
pub const KWORD_IDLE: u8 = 0x78;
/// RD53C register read, both fields auto-read.
pub const KWORD_RD53C_REGBOTHAUTOREAD: u8 = 0xb4;
/// Register read, first field auto-read.
pub const KWORD_REGFIRSTAUTOREAD: u8 = 0x55;
/// Register read, second field auto-read.
pub const KWORD_REGSECONDAUTOREAD: u8 = 0x99;
/// RD53C register read, no field auto-read.
pub const KWORD_RD53C_REGNOAUTOREAD: u8 = 0xd2;
/// Register-error K-word.
pub const KWORD_REGERROR: u8 = 0xcc;

/// RD53B register read, both fields auto-read (swapped vs RD53C).
pub const KWORD_RD53B_REGBOTHAUTOREAD: u8 = KWORD_RD53C_REGNOAUTOREAD;
/// RD53B register read, no field auto-read (swapped vs RD53C).
pub const KWORD_RD53B_REGNOAUTOREAD: u8 = KWORD_RD53C_REGBOTHAUTOREAD;

/// Information contained in an ITkPix/Aurora idle frame.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct IdleFrame {
    /// Clock-compensation frame.
    pub clock_compensation: bool,
    /// Channel-bonding frame.
    pub channel_bonding: bool,
    /// Not-ready frame.
    pub not_ready: bool,
    /// Sender requires strict alignment.
    pub strict_alignment: bool,
}

/// The K-word class of a service frame.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AuroraKWord {
    /// Idle frame.
    Idle,
    /// Register read, both fields auto-read.
    RegBothAutoRead,
    /// Register read, first field auto-read.
    RegFirstAutoRead,
    /// Register read, second field auto-read.
    RegSecondAutoRead,
    /// Register read, no field auto-read.
    RegNoAutoRead,
    /// Error frame.
    Error,
    /// Invalid/undecodable K-word.
    Unknown,
}

/// A single register-read result.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct RegisterRead {
    /// Register address that was read.
    pub address: u16,
    /// Value read from the register.
    pub value: u16,
    /// Whether the read was performed automatically.
    pub auto_read: bool,
}

/// A register frame carrying two register reads.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct RegisterFrame {
    /// Chip ID that sent this frame.
    pub id: u8,
    /// Warning flag.
    pub warning: bool,
    /// Error flag.
    pub error: bool,
    /// First register read.
    pub read1: RegisterRead,
    /// Second register read.
    pub read2: RegisterRead,
}

/// The kind of a decoded [`ServiceFrame`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ServiceFrameType {
    /// A register frame with two register reads.
    RegisterFrame,
    /// A register frame carrying an error (K-word `0xcc`).
    RegisterFrameError,
    /// An idle frame.
    IdleFrame,
    /// An unknown K-code.
    Unknown,
}

/// A decoded service frame: a tag plus its optional payload. Rust port of `ServiceFrame`
/// (`std::variant<monostate, RegisterFrame, IdleFrame>`).
#[derive(Debug, Clone, Copy, PartialEq)]
pub enum ServiceFrame {
    /// A register frame.
    Register(RegisterFrame),
    /// An idle frame.
    Idle(IdleFrame),
    /// A register-error frame (no payload).
    RegisterError,
    /// An unknown K-code (no payload).
    Unknown,
}

impl ServiceFrame {
    /// The [`ServiceFrameType`] tag of this frame.
    #[must_use]
    pub fn frame_type(&self) -> ServiceFrameType {
        match self {
            ServiceFrame::Register(_) => ServiceFrameType::RegisterFrame,
            ServiceFrame::Idle(_) => ServiceFrameType::IdleFrame,
            ServiceFrame::RegisterError => ServiceFrameType::RegisterFrameError,
            ServiceFrame::Unknown => ServiceFrameType::Unknown,
        }
    }
}

// === Decode ===

/// Classify an RD53C K-word.
#[must_use]
pub fn decode_kword_rd53c(kword: u8) -> AuroraKWord {
    match kword {
        KWORD_IDLE => AuroraKWord::Idle,
        KWORD_RD53C_REGBOTHAUTOREAD => AuroraKWord::RegBothAutoRead,
        KWORD_REGFIRSTAUTOREAD => AuroraKWord::RegFirstAutoRead,
        KWORD_REGSECONDAUTOREAD => AuroraKWord::RegSecondAutoRead,
        KWORD_RD53C_REGNOAUTOREAD => AuroraKWord::RegNoAutoRead,
        KWORD_REGERROR => AuroraKWord::Error,
        _ => AuroraKWord::Unknown,
    }
}

/// Classify an RD53B K-word (both/no auto-read swapped vs RD53C).
#[must_use]
pub fn decode_kword_rd53b(kword: u8) -> AuroraKWord {
    match kword {
        KWORD_IDLE => AuroraKWord::Idle,
        KWORD_RD53B_REGBOTHAUTOREAD => AuroraKWord::RegBothAutoRead,
        KWORD_REGFIRSTAUTOREAD => AuroraKWord::RegFirstAutoRead,
        KWORD_REGSECONDAUTOREAD => AuroraKWord::RegSecondAutoRead,
        KWORD_RD53B_REGNOAUTOREAD => AuroraKWord::RegNoAutoRead,
        KWORD_REGERROR => AuroraKWord::Error,
        _ => AuroraKWord::Unknown,
    }
}

/// Decode an idle frame's flag bits.
#[must_use]
pub fn decode_idle_frame(frame: u64) -> IdleFrame {
    IdleFrame {
        clock_compensation: bit_extract(frame, 55, 55) == 1,
        channel_bonding: bit_extract(frame, 54, 54) == 1,
        not_ready: bit_extract(frame, 53, 53) == 1,
        strict_alignment: bit_extract(frame, 52, 52) == 1,
    }
}

/// Decode a register frame given its (already classified) K-word.
#[must_use]
pub fn decode_register_frame(kword: AuroraKWord, frame: u64) -> RegisterFrame {
    let id = bit_extract(frame, 55, 54);
    debug_assert!(id <= 3);
    let warn = bit_extract(frame, 53, 53) == 1;
    let err = bit_extract(frame, 52, 52) == 1;
    let adr1 = bit_extract(frame, 51, 42);
    let val1 = bit_extract(frame, 41, 26);
    let adr2 = bit_extract(frame, 25, 16);
    let val2 = bit_extract(frame, 15, 0);
    let read1_auto =
        kword == AuroraKWord::RegBothAutoRead || kword == AuroraKWord::RegFirstAutoRead;
    let read2_auto =
        kword == AuroraKWord::RegBothAutoRead || kword == AuroraKWord::RegSecondAutoRead;
    RegisterFrame {
        id: id as u8,
        warning: warn,
        error: err,
        read1: RegisterRead {
            address: adr1 as u16,
            value: val1 as u16,
            auto_read: read1_auto,
        },
        read2: RegisterRead {
            address: adr2 as u16,
            value: val2 as u16,
            auto_read: read2_auto,
        },
    }
}

/// Decode a 64-bit frame into a [`ServiceFrame`] for the given chip type.
#[must_use]
pub fn decode_service_frame(frame: u64, chip: ChipType) -> ServiceFrame {
    let kword = bit_extract(frame, 63, 56) as u8;
    let kword_dec = match chip {
        ChipType::Rd53b => decode_kword_rd53b(kword),
        ChipType::Rd53c => decode_kword_rd53c(kword),
    };
    match kword_dec {
        AuroraKWord::Idle => ServiceFrame::Idle(decode_idle_frame(frame)),
        AuroraKWord::RegBothAutoRead
        | AuroraKWord::RegFirstAutoRead
        | AuroraKWord::RegSecondAutoRead
        | AuroraKWord::RegNoAutoRead => {
            ServiceFrame::Register(decode_register_frame(kword_dec, frame))
        }
        AuroraKWord::Error => ServiceFrame::RegisterError,
        AuroraKWord::Unknown => ServiceFrame::Unknown,
    }
}

// === Encode ===

/// Encode an idle frame into a 64-bit frame.
#[must_use]
pub fn encode_idle_frame(idle: &IdleFrame) -> u64 {
    let mut val = bit_set(0, 63, 56, u64::from(KWORD_IDLE));
    if idle.clock_compensation {
        val = bit_set(val, 55, 55, 1);
    }
    if idle.channel_bonding {
        val = bit_set(val, 54, 54, 1);
    }
    if idle.not_ready {
        val = bit_set(val, 53, 53, 1);
    }
    if idle.strict_alignment {
        val = bit_set(val, 52, 52, 1);
    }
    val
}

/// Encode a register frame into a 64-bit frame for the given chip type.
#[must_use]
pub fn encode_register_frame(reg: &RegisterFrame, chip: ChipType) -> u64 {
    let kword = if reg.read1.auto_read && reg.read2.auto_read {
        match chip {
            ChipType::Rd53b => KWORD_RD53B_REGBOTHAUTOREAD,
            ChipType::Rd53c => KWORD_RD53C_REGBOTHAUTOREAD,
        }
    } else if reg.read1.auto_read && !reg.read2.auto_read {
        KWORD_REGFIRSTAUTOREAD
    } else if !reg.read1.auto_read && reg.read2.auto_read {
        KWORD_REGSECONDAUTOREAD
    } else {
        match chip {
            ChipType::Rd53b => KWORD_RD53B_REGNOAUTOREAD,
            ChipType::Rd53c => KWORD_RD53C_REGNOAUTOREAD,
        }
    };

    let mut val = bit_set(0, 63, 56, u64::from(kword));
    debug_assert!(reg.id <= 3);
    val = bit_set(val, 55, 54, u64::from(reg.id));
    val = bit_set(val, 53, 53, u64::from(reg.warning));
    val = bit_set(val, 52, 52, u64::from(reg.error));
    val = bit_set(val, 51, 42, u64::from(reg.read1.address));
    val = bit_set(val, 41, 26, u64::from(reg.read1.value));
    val = bit_set(val, 25, 16, u64::from(reg.read2.address));
    val = bit_set(val, 15, 0, u64::from(reg.read2.value));
    val
}

/// Encode a [`ServiceFrame`] into a 64-bit frame for the given chip type.
#[must_use]
pub fn encode_service_frame(frame: &ServiceFrame, chip: ChipType) -> u64 {
    match frame {
        ServiceFrame::Unknown => 0,
        ServiceFrame::RegisterError => bit_set(0, 63, 56, u64::from(KWORD_REGERROR)),
        ServiceFrame::Register(reg) => encode_register_frame(reg, chip),
        ServiceFrame::Idle(idle) => encode_idle_frame(idle),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn idle_frame_roundtrip() {
        let idle = IdleFrame {
            clock_compensation: true,
            channel_bonding: false,
            not_ready: true,
            strict_alignment: false,
        };
        let encoded = encode_idle_frame(&idle);
        match decode_service_frame(encoded, ChipType::Rd53c) {
            ServiceFrame::Idle(d) => assert_eq!(d, idle),
            other => panic!("expected idle, got {other:?}"),
        }
    }

    #[test]
    fn register_frame_roundtrip_both_chips() {
        let reg = RegisterFrame {
            id: 2,
            warning: true,
            error: false,
            read1: RegisterRead { address: 0x123, value: 0xbeef, auto_read: true },
            read2: RegisterRead { address: 0x2ab, value: 0x1234, auto_read: false },
        };
        for chip in [ChipType::Rd53b, ChipType::Rd53c] {
            let encoded = encode_register_frame(&reg, chip);
            match decode_service_frame(encoded, chip) {
                ServiceFrame::Register(d) => assert_eq!(d, reg),
                other => panic!("expected register, got {other:?}"),
            }
        }
    }

    #[test]
    fn register_error_roundtrip() {
        let encoded = encode_service_frame(&ServiceFrame::RegisterError, ChipType::Rd53c);
        assert_eq!(decode_service_frame(encoded, ChipType::Rd53c), ServiceFrame::RegisterError);
    }
}
