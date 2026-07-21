//! Encoder/decoder options and formats. Rust port of `intf/options.hpp`,
//! `DataFormat.hpp`, `EncoderOptions.hpp`.

use itksw_defs::ChipType;

/// Common encoder/decoder options.
///
/// Defaults match the C++ `intf::Options`: chip ID and EoS marker enabled, everything else
/// off. `en_l1id`, `en_bcid`, `en_crc`, and `raw_hitmap` are asserted-off by the cores
/// (unimplemented), same as C++.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Options {
    /// Enable chip ID.
    pub en_chip_id: bool,
    /// Enable trigger (L1) ID.
    pub en_l1id: bool,
    /// Enable BCID.
    pub en_bcid: bool,
    /// Enable CRC.
    pub en_crc: bool,
    /// Enable end-of-stream marker.
    pub en_eos: bool,
    /// Drop ToT values.
    pub drop_tot: bool,
    /// Use raw (uncompressed) 16-bit hitmaps.
    pub raw_hitmap: bool,
}

impl Default for Options {
    fn default() -> Self {
        Self {
            en_chip_id: true,
            en_l1id: false,
            en_bcid: false,
            en_crc: false,
            en_eos: true,
            drop_tot: false,
            raw_hitmap: false,
        }
    }
}

impl Options {
    /// Number of reserved status bits per frame: 1 (ES/NS) plus 2 if chip ID is enabled.
    #[must_use]
    pub fn reserved_bits(&self) -> i32 {
        1 + if self.en_chip_id { 2 } else { 0 }
    }
}

impl std::fmt::Display for Options {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            f,
            "Options{{en_chip_id={},en_l1id={},en_bcid={},en_crc={},en_eos={},drop_tot={},raw_hitmap={}}}",
            self.en_chip_id,
            self.en_l1id,
            self.en_bcid,
            self.en_crc,
            self.en_eos,
            self.drop_tot,
            self.raw_hitmap,
        )
    }
}

/// The format of ITkPix data: chip type plus options.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DataFormat {
    /// Chip type (RD53B / RD53C).
    pub chip_type: ChipType,
    /// Hit-data format options.
    pub options: Options,
}

impl Default for DataFormat {
    fn default() -> Self {
        Self {
            chip_type: ChipType::Rd53c,
            options: Options::default(),
        }
    }
}

/// Encoding-specific options not part of the on-wire format.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncoderOptions {
    /// Chip output format (RD53B vs RD53C).
    pub chip_type: ChipType,
    /// Chip ID to report in the output frames.
    pub chip_id: u8,
}

impl Default for EncoderOptions {
    fn default() -> Self {
        Self {
            chip_type: ChipType::Rd53c,
            chip_id: 0,
        }
    }
}
