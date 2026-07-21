//! Encode → decode roundtrip tests, mirroring `tests/test_codec.cpp` and
//! `tests/roundtrip_example.cpp` from the C++ tree.

use itksw_defs::{iterate_by_q_core, ChipType};
use itksw_ds::{FixedProbHitGen, Hit, HitContainer, HitGen, HitMap, HitVec};
use itksw_endec::{
    DecCore, DecCoreIntf, Encoder, EncoderOptions, HitMapRecordCallback, Options,
};

/// Encode one hit map and decode it back, returning the decoded HitMap.
fn roundtrip_hitmap(opt: Options, hmap: &HitMap) -> HitMap {
    let mut encoder = Encoder::new(opt, EncoderOptions::default());
    encoder.initialize();
    encoder.encode_hitmap(0xff, hmap);
    encoder.finalize();
    let data: Vec<u64> = encoder.get_data().to_vec();

    let cb = HitMapRecordCallback::new();
    let mut dec = DecCore::new(opt, cb, ChipType::Rd53c);
    dec.initialize();
    dec.decode_frames(&data);
    dec.finalize();

    let records = dec.into_callback().take_records();
    assert_eq!(records.len(), 1, "expected exactly one decoded event");
    records.into_iter().next().unwrap().hits
}

#[test]
fn single_hit_every_qcore_position() {
    let opt = Options::default();
    // One hit in each quarter core, sweeping representative positions.
    let mut tested = 0;
    iterate_by_q_core(|col, row| {
        // Only test the first pixel of each qcore to keep the test fast but broad.
        if col % 8 == 0 && row % 2 == 0 {
            let mut m = HitMap::new();
            m.set_hit(col as u16, row as u16, 7);
            let decoded = roundtrip_hitmap(opt, &m);
            assert_eq!(decoded, m, "roundtrip failed at ({col},{row})");
            tested += 1;
        }
    });
    assert!(tested > 0);
}

#[test]
fn multi_hit_event() {
    let opt = Options::default();
    let hits = [
        Hit::new(0, 0, 1),
        Hit::new(1, 1, 5),
        Hit::new(8, 2, 9),
        Hit::new(100, 200, 14),
        Hit::new(399, 383, 3),
    ];
    let m = HitMap::from_hits(&hits);
    let decoded = roundtrip_hitmap(opt, &m);
    assert_eq!(decoded, m);
}

#[test]
fn random_events_roundtrip() {
    let opt = Options::default();
    let mut gen = FixedProbHitGen::new(42, 0.05);
    for i in 0..50 {
        let mut m = HitMap::new();
        gen.apply_map(&mut m);
        let decoded = roundtrip_hitmap(opt, &m);
        assert_eq!(decoded, m, "random event #{i} failed");
    }
}

#[test]
fn hitvec_input_matches_hitmap() {
    let opt = Options::default();
    let hits = [Hit::new(3, 1, 5), Hit::new(3, 0, 6), Hit::new(10, 20, 2)];
    let hvec = HitVec::from_hits(&hits);

    let mut encoder = Encoder::new(opt, EncoderOptions::default());
    encoder.initialize();
    encoder.encode_hitvec(0x10, &hvec);
    encoder.finalize();
    let data = encoder.get_data().to_vec();

    let mut dec = DecCore::new(opt, HitMapRecordCallback::new(), ChipType::Rd53c);
    dec.initialize();
    dec.decode_frames(&data);
    dec.finalize();

    let records = dec.into_callback().take_records();
    assert_eq!(records.len(), 1);
    // The decoded HitMap should contain exactly the input hits.
    let decoded = &records[0].hits;
    assert_eq!(decoded.count_hits(), 3);
    assert_eq!(decoded.get_hit(3, 1), 5);
    assert_eq!(decoded.get_hit(3, 0), 6);
    assert_eq!(decoded.get_hit(10, 20), 2);
}

#[test]
fn drop_tot_recovers_positions_with_zero_tot() {
    let mut opt = Options::default();
    opt.drop_tot = true;
    let hits = [Hit::new(0, 0, 5), Hit::new(1, 1, 9)];
    let m = HitMap::from_hits(&hits);

    let mut encoder = Encoder::new(opt, EncoderOptions::default());
    encoder.initialize();
    encoder.encode_hitmap(0xff, &m);
    encoder.finalize();
    let data = encoder.get_data().to_vec();

    let mut dec = DecCore::new(opt, HitMapRecordCallback::new(), ChipType::Rd53c);
    dec.initialize();
    dec.decode_frames(&data);
    dec.finalize();

    let records = dec.into_callback().take_records();
    assert_eq!(records.len(), 1);
    // Positions are recovered; ToTs are 0 when dropped.
    assert_eq!(records[0].hits.get_hit(0, 0), 0);
    assert_eq!(records[0].hits.get_hit(1, 1), 0);
}
