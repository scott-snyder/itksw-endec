//! `itksw-endec`: ITkPix encoder/decoder core (Rust port of `itksw::pix::endec`).
//!
//! Depends on [`itksw_defs`] and [`itksw_ds`], preserving the C++ `defs -> ds -> endec`
//! layering.
//!
//! Decoders: [`DecCore`] (single-pass, buffered streams) plus the frame-by-frame
//! [`DecoderV1`] (RD53B) and [`DecoderV2`] (RD53C) frontends built on [`DecodeBuffer`] and
//! [`MemStreamProvider2`]. Aurora service frames are handled in [`service_frame`] and the
//! generic bit reader/writer in [`bitstream`].

pub mod binary_tree;
pub mod bit_flipper;
pub mod bitstream;
pub mod callbacks;
pub mod callbacks_traits;
pub mod dec_core;
pub mod dec_stream;
pub mod dec_v1;
pub mod dec_v2;
pub mod decode_buffer;
pub mod enc_core;
pub mod enc_stream;
pub mod encoder;
pub mod errors;
pub mod mem_stream;
pub mod mem_stream2;
pub mod options;
pub mod parallel;
pub mod service_frame;

pub use bit_flipper::BitFlipper;
pub use callbacks::{
    DrainResult, EventRecord, EventRecordCallback, HistogramCallback, HitMapRecordCallback,
    HitVecRecordCallback,
};
pub use callbacks_traits::{
    DebugEventCallback, DebugEventVoid, DecStreamProvider, EventCallback, OutputCallback,
    StreamCallback, TokenType,
};
pub use dec_core::{DecCore, DecCoreIntf, DecEngine};
pub use dec_stream::{decode_stream, decode_stream_end, DecState, DecStreamState};
pub use dec_v1::DecoderV1;
pub use dec_v2::DecoderV2;
pub use decode_buffer::{
    copy_single_fe_v1, copy_single_fe_v2, decode_full_event, ChipIDBehaviour, DecodeBuffer,
};
pub use enc_core::EncCore;
pub use enc_stream::EncStream;
pub use encoder::Encoder;
pub use errors::{
    DecCBType, ErrorAction, ErrorContext, EventError, EventErrorCode, MemStreamContext,
    MemStreamState, OutputError, OutputErrorCode, EVENT_ERROR_COUNT, OUTPUT_ERROR_COUNT,
};
pub use mem_stream::MemStreamProvider;
pub use mem_stream2::MemStreamProvider2;
pub use options::{DataFormat, EncoderOptions, Options};
pub use parallel::{decode_events_parallel, decode_histograms_parallel, split_streams};
pub use service_frame::{
    decode_service_frame, encode_service_frame, AuroraKWord, IdleFrame, RegisterFrame,
    RegisterRead, ServiceFrame, ServiceFrameType,
};
