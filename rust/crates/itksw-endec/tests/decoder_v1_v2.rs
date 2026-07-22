//! Rust port of the C++ `tests/test_DecoderV1.cpp`, `test_DecoderV2.cpp`, and
//! `test_decoder_continuation.cpp` catch2 tests.

use itksw_defs::ChipType;
use itksw_ds::{FixedProbHitGen, Hit, HitGen, HitMap, HitVec};
use itksw_endec::{
    ChipIDBehaviour, DecoderV1, DecoderV2, Encoder, EncoderOptions, EventErrorCode,
    HitMapRecordCallback, Options,
};

/// Reinterpret a slice of 64-bit frames as little-endian bytes (mirrors the C++
/// `frames_as_bytes`, which reinterpret-casts the buffer).
fn frames_as_bytes(frames: &[u64]) -> Vec<u8> {
    let mut out = Vec::with_capacity(frames.len() * 8);
    for &f in frames {
        out.extend_from_slice(&f.to_le_bytes());
    }
    out
}

/// Swap the two 32-bit halves of every 64-bit frame in place (FELIX reordering), operating on
/// the byte buffer like the C++ `reorder_felix_frame_bytes`.
fn reorder_felix_frame_bytes(bytes: &mut [u8]) {
    assert_eq!(bytes.len() % 8, 0);
    for frame in bytes.chunks_mut(8) {
        for byte_idx in 0..4 {
            frame.swap(byte_idx, byte_idx + 4);
        }
    }
}

fn sample_hits() -> HitVec {
    HitVec::from_hits(&[
        Hit::new(13, 9, 1),
        Hit::new(36, 71, 4),
        Hit::new(144, 128, 7),
        Hit::new(257, 319, 3),
        Hit::new(385, 381, 12),
    ])
}

fn encode_hits(opt: Options, chip_type: ChipType, chip_id: u8, hits: &HitVec) -> Vec<u64> {
    let mut encoder = Encoder::new(opt, EncoderOptions { chip_type, chip_id });
    encoder.initialize();
    encoder.encode_hitvec(0x42, hits);
    encoder.finalize();
    assert!(encoder.get_errors().is_empty(), "encode errors: {:?}", encoder.get_errors());
    encoder.get_data().to_vec()
}

fn run_v1_roundtrip(behaviour: ChipIDBehaviour, reorder: bool) {
    let opt = Options { en_chip_id: true, en_eos: true, ..Options::default() };
    let encoded_chip_id = 2u8;
    let decoder_chip_id = if behaviour == ChipIDBehaviour::Ignore { 1 } else { encoded_chip_id };
    let hits = sample_hits();
    let expected = HitMap::from(&hits);

    let frames = encode_hits(opt, ChipType::Rd53b, encoded_chip_id, &hits);
    let mut bytes = frames_as_bytes(&frames);
    if reorder {
        reorder_felix_frame_bytes(&mut bytes);
    }

    let cb = HitMapRecordCallback::new();
    let mut decoder = DecoderV1::new(opt, cb, behaviour, decoder_chip_id);
    decoder.initialize();
    if reorder {
        decoder.decode_reorder(&bytes);
    } else {
        decoder.decode(&bytes);
    }
    decoder.finalize();

    let cb = decoder.into_callback();
    assert!(cb.orphan_errors().is_empty(), "orphan errors for {behaviour:?}/{reorder}");
    let records = cb.records();
    assert_eq!(records.len(), 1);
    assert!(records[0].errors.is_empty());
    assert_eq!(records[0].tag, 0x42);
    assert_eq!(records[0].hits, expected);
}

fn run_v2_roundtrip(behaviour: ChipIDBehaviour, reorder: bool) {
    let opt = Options { en_chip_id: true, en_eos: false, ..Options::default() };
    let encoded_chip_id = 2u8;
    let decoder_chip_id = if behaviour == ChipIDBehaviour::Ignore { 1 } else { encoded_chip_id };
    let hits = sample_hits();
    let expected = HitMap::from(&hits);

    let frames = encode_hits(opt, ChipType::Rd53c, encoded_chip_id, &hits);
    let mut bytes = frames_as_bytes(&frames);
    if reorder {
        reorder_felix_frame_bytes(&mut bytes);
    }

    let cb = HitMapRecordCallback::new();
    let mut decoder = DecoderV2::new(opt, cb, behaviour, decoder_chip_id);
    decoder.initialize();
    if reorder {
        decoder.decode_reorder(&bytes);
    } else {
        decoder.decode(&bytes);
    }
    decoder.finalize();

    let cb = decoder.into_callback();
    assert!(cb.orphan_errors().is_empty(), "orphan errors for {behaviour:?}/{reorder}");
    let records = cb.records();
    assert_eq!(records.len(), 1);
    assert!(records[0].errors.is_empty());
    assert_eq!(records[0].tag, 0x42);
    assert_eq!(records[0].hits, expected);
}

#[test]
fn decoder_v1_roundtrip_all_modes() {
    for behaviour in [ChipIDBehaviour::Ignore, ChipIDBehaviour::Check, ChipIDBehaviour::Filter] {
        run_v1_roundtrip(behaviour, false);
        run_v1_roundtrip(behaviour, true);
    }
}

#[test]
fn decoder_v2_roundtrip_all_modes() {
    for behaviour in [ChipIDBehaviour::Ignore, ChipIDBehaviour::Check, ChipIDBehaviour::Filter] {
        run_v2_roundtrip(behaviour, false);
        run_v2_roundtrip(behaviour, true);
    }
}

#[test]
fn decoder_v2_rejects_eos_option() {
    let opt = Options { en_eos: true, ..Options::default() };
    let cb = HitMapRecordCallback::new();
    let decoder = DecoderV2::new(opt, cb, ChipIDBehaviour::Ignore, 0);
    let cb = decoder.into_callback();
    let orphans = cb.orphan_errors();
    assert_eq!(orphans.len(), 1);
    assert_eq!(orphans[0].code, EventErrorCode::InvalidSettings);
}

fn encode_hitmap(opt: Options, chip_type: ChipType, chip_id: u8, hit_map: &HitMap) -> Vec<u64> {
    let mut encoder = Encoder::new(opt, EncoderOptions { chip_type, chip_id });
    encoder.initialize();
    encoder.encode_hitmap(0xff, hit_map);
    encoder.finalize();
    assert!(encoder.get_errors().is_empty());
    encoder.get_data().to_vec()
}

#[test]
fn decoders_resume_frame_by_frame_input() {
    // DecoderV1 / RD53B
    frame_by_frame_continuation::<false>(
        Options { en_chip_id: true, en_eos: true, ..Options::default() },
        ChipType::Rd53b,
    );
    // DecoderV2 / RD53C
    frame_by_frame_continuation::<true>(
        Options { en_chip_id: true, en_eos: false, ..Options::default() },
        ChipType::Rd53c,
    );
}

fn frame_by_frame_continuation<const V2: bool>(opt: Options, chip_type: ChipType) {
    const N_EVENTS: usize = 16;
    const CHIP_ID: u8 = 0;

    let mut gen = FixedProbHitGen::new(42, 0.02);
    let mut hit_maps = Vec::with_capacity(N_EVENTS);
    let mut streams = Vec::with_capacity(N_EVENTS);
    for _ in 0..N_EVENTS {
        let mut hm = HitMap::new();
        gen.apply_map(&mut hm);
        streams.push(encode_hitmap(opt, chip_type, CHIP_ID, &hm));
        hit_maps.push(hm);
    }

    let cb = HitMapRecordCallback::with_capacity(N_EVENTS);
    // Feed one frame (8 bytes) at a time to exercise the continuation logic.
    let records = if V2 {
        let mut decoder = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, CHIP_ID);
        decoder.initialize();
        for stream in &streams {
            for &frame in stream {
                decoder.decode(&frame.to_le_bytes());
            }
        }
        decoder.finalize();
        let cb = decoder.into_callback();
        assert!(cb.orphan_errors().is_empty());
        cb.records().to_vec()
    } else {
        let mut decoder = DecoderV1::new(opt, cb, ChipIDBehaviour::Filter, CHIP_ID);
        decoder.initialize();
        for stream in &streams {
            for &frame in stream {
                decoder.decode(&frame.to_le_bytes());
            }
        }
        decoder.finalize();
        let cb = decoder.into_callback();
        assert!(cb.orphan_errors().is_empty());
        cb.records().to_vec()
    };

    assert_eq!(records.len(), N_EVENTS);
    for (idx, rec) in records.iter().enumerate() {
        assert!(rec.errors.is_empty(), "event {idx} had errors");
        assert_eq!(rec.hits, hit_maps[idx], "event {idx} mismatch");
    }
}
