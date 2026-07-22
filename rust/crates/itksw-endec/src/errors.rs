//! Error structs and codes. Rust port of `intf/errors.hpp`.

/// Number of encoding error codes (`intf::OUTPUT_ERROR_COUNT`).
pub const OUTPUT_ERROR_COUNT: usize = 6;
/// Number of decoding error codes (`intf::EVENT_ERROR_COUNT`).
pub const EVENT_ERROR_COUNT: usize = 14;

/// Encoding error codes. Discriminants match the C++ `OutputError::error_t`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum OutputErrorCode {
    /// Undefined.
    Undefined = 0,
    /// qcol out of range.
    QcolRangeError = 1,
    /// qrow out of range.
    QrowRangeError = 2,
    /// Incorrect order of qrow.
    QrowOrderError = 3,
    /// Wrong state.
    WrongStateError = 4,
    /// Appeared "no hit" ToT = 0xF, which should never appear.
    TotNohitError = 5,
}

impl OutputErrorCode {
    /// Uppercase name matching the C++ enum, used by `to_string`/Python bindings.
    #[must_use]
    pub fn name(self) -> &'static str {
        match self {
            OutputErrorCode::Undefined => "UNDEFINED",
            OutputErrorCode::QcolRangeError => "QCOL_RANGE_ERROR",
            OutputErrorCode::QrowRangeError => "QROW_RANGE_ERROR",
            OutputErrorCode::QrowOrderError => "QROW_ORDER_ERROR",
            OutputErrorCode::WrongStateError => "WRONG_STATE_ERROR",
            OutputErrorCode::TotNohitError => "TOT_NOHIT_ERROR",
        }
    }

    /// Numeric code (`output_error_code_to_int`).
    #[must_use]
    pub fn as_usize(self) -> usize {
        self as usize
    }
}

/// An encoding error with location.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct OutputError {
    /// Error code.
    pub code: OutputErrorCode,
    /// qcol at the error.
    pub qcol: u8,
    /// qrow at the error.
    pub qrow: u8,
}

impl std::fmt::Display for OutputError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            f,
            "OutputError{{code={},qcol={},qrow={}}}",
            self.code.name(),
            self.qcol,
            self.qrow
        )
    }
}

/// Decoding error codes. Discriminants match the C++ `EventError::error_t`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum EventErrorCode {
    /// Undefined.
    Undefined = 0,
    /// Dropped 64-bit words.
    DroppedFrames = 1,
    /// No ccol = '000000' at the end of stream.
    NoZeroCcol = 2,
    /// Truncated stream.
    TruncatedStream = 3,
    /// qcol out of range.
    QcolRangeError = 4,
    /// qrow out of range.
    QrowRangeError = 5,
    /// qrow is not assigned.
    QrowNotAssigned = 6,
    /// Incorrect order of qrow.
    QrowOrderError = 7,
    /// Wrong state.
    WrongStateError = 8,
    /// Dropping data after EOS.
    DataAfterEos = 9,
    /// Appeared "no hit" ToT = 0xF, which should never appear.
    TotNohitError = 10,
    /// FELIX packet which is not a multiple of 64 bits.
    Non64BitRoundPacket = 11,
    /// Unexpected chip ID received.
    InvalidChipId = 12,
    /// Unsupported decoder settings.
    InvalidSettings = 13,
}

impl EventErrorCode {
    /// Uppercase name matching the C++ enum.
    #[must_use]
    pub fn name(self) -> &'static str {
        match self {
            EventErrorCode::Undefined => "UNDEFINED",
            EventErrorCode::DroppedFrames => "DROPPED_FRAMES",
            EventErrorCode::NoZeroCcol => "NO_ZERO_CCOL",
            EventErrorCode::TruncatedStream => "TRUNCATED_STREAM",
            EventErrorCode::QcolRangeError => "QCOL_RANGE_ERROR",
            EventErrorCode::QrowRangeError => "QROW_RANGE_ERROR",
            EventErrorCode::QrowNotAssigned => "QROW_NOT_ASSIGNED",
            EventErrorCode::QrowOrderError => "QROW_ORDER_ERROR",
            EventErrorCode::WrongStateError => "WRONG_STATE_ERROR",
            EventErrorCode::DataAfterEos => "DATA_AFTER_EOS",
            EventErrorCode::TotNohitError => "TOT_NOHIT_ERROR",
            EventErrorCode::Non64BitRoundPacket => "NON_64_BIT_ROUND_PACKET",
            EventErrorCode::InvalidChipId => "INVALID_CHIP_ID",
            EventErrorCode::InvalidSettings => "INVALID_SETTINGS",
        }
    }

    /// Numeric code, used for histogram binning (`ChipHistograms::record_error`).
    #[must_use]
    pub fn as_usize(self) -> usize {
        self as usize
    }
}

/// A decoding error with location.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EventError {
    /// Error code.
    pub code: EventErrorCode,
    /// qcol at the error.
    pub qcol: u8,
    /// qrow at the error.
    pub qrow: u8,
}

impl std::fmt::Display for EventError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            f,
            "EventError{{code={},qcol={},qrow={}}}",
            self.code.name(),
            self.qcol,
            self.qrow
        )
    }
}

/// The control-flow return of `on_error`: continue decoding, or drop the rest of the event.
///
/// Replaces the C++ `uint8_t` return (0 = continue, 1 = drop).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ErrorAction {
    /// Keep going.
    Continue,
    /// Abort the current event.
    DropEvent,
}

impl ErrorAction {
    /// Map from the C++ `uint8_t` convention.
    #[must_use]
    pub fn from_code(code: u8) -> Self {
        if code == 1 {
            ErrorAction::DropEvent
        } else {
            ErrorAction::Continue
        }
    }

    /// Map to the C++ `intf::ErrorRecoveryStrategy` / `uint8_t` convention
    /// (0 = continue, 1 = drop).
    #[must_use]
    pub fn to_code(self) -> u8 {
        match self {
            ErrorAction::Continue => 0,
            ErrorAction::DropEvent => 1,
        }
    }
}

/// Read position inside a multi-word bit stream. Rust port of `DecStreamDefs::MemStreamState`.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct MemStreamState {
    /// Index of the current word in the stream.
    pub index: usize,
    /// Current bit position in the word, counted from the LSB (0 = end of word).
    pub bit: usize,
}

/// Context for the data chunk being decoded. Rust port of `DecStreamDefs::MemStreamContext`.
///
/// Borrows the frame slice backing the stream provider.
#[derive(Debug, Clone, Copy)]
pub struct MemStreamContext<'a> {
    /// The data frames backing the stream provider.
    pub data: &'a [u64],
    /// Number of payload bits in a frame.
    pub frame_size: usize,
}

/// Optional context supplied when reporting a decoding error. Rust port of
/// `DecStreamDefs::ErrorContext`.
#[derive(Debug, Clone, Copy)]
pub struct ErrorContext<'a> {
    /// Data chunk being decoded.
    pub stream: MemStreamContext<'a>,
    /// Stream position where the error was detected.
    pub position: MemStreamState,
    /// Data format of the stream.
    pub format: crate::options::DataFormat,
}

/// Selects which hit-data function the decoder invokes on the output callback. Rust port of
/// `DecStreamDefs::DecCBType`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DecCBType {
    /// Call `add_hit`.
    Hit,
    /// Call `add_hmap`.
    HitmapTot,
    /// Call `add_qcore`.
    QcoreTot,
    /// Don't call any hit-data function (e.g. only check the stream for errors).
    Ignore,
}

