//! Decode-only micro-benchmark: encode a batch of events once, then decode the *same*
//! pre-built streams repeatedly into different hit containers to compare decode cost.
//!
//! Run:  cargo run --release --example decode_bench -- 20000 0.2 42

use std::time::Instant;

use itksw_ds::{FixedProbHitGen, HitContainer, HitGen, HitMap};
use itksw_endec::{
    ChipIDBehaviour, DecoderV2, Encoder, EncoderOptions, HistogramCallback, HitMapRecordCallback,
    HitVecRecordCallback, Options,
};

fn frames_as_bytes(frames: &[u64]) -> Vec<u8> {
    let mut out = Vec::with_capacity(frames.len() * 8);
    for &f in frames {
        out.extend_from_slice(&f.to_le_bytes());
    }
    out
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let (n, occ, seed): (usize, f32, u32) = if args.len() == 4 {
        (args[1].parse().unwrap(), args[2].parse().unwrap(), args[3].parse().unwrap())
    } else {
        (20000, 0.2, 42)
    };

    let opt = Options { en_eos: false, ..Options::default() };

    // Build streams + pre-convert to bytes ONCE, outside the timed region.
    let mut gen = FixedProbHitGen::new(seed, occ);
    let mut byte_streams: Vec<Vec<u8>> = Vec::with_capacity(n);
    let mut n_bits: f64 = 0.0;
    for _ in 0..n {
        let mut hm = HitMap::new();
        gen.apply_map(&mut hm);
        let mut encoder = Encoder::new(opt, EncoderOptions::default());
        encoder.initialize();
        encoder.encode_hitmap(0xff, &hm);
        encoder.finalize();
        let s = encoder.get_data().to_vec();
        n_bits += s.len() as f64 * 64.0;
        byte_streams.push(frames_as_bytes(&s));
    }
    println!("n={n} occ={occ} bits={n_bits}");

    // --- decode into HitMap (dense, current default) ---
    let start = Instant::now();
    let cb = HitMapRecordCallback::with_capacity(n.max(1));
    let mut dec = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, 0);
    dec.initialize();
    for b in &byte_streams {
        dec.decode(b);
    }
    dec.finalize();
    let ms = start.elapsed().as_secs_f64() * 1e3;
    let recs = dec.into_callback().take_records();
    let hits: i32 = recs.iter().map(|r| r.hits.count_hits()).sum();
    println!("HitMap : {ms:8.2} ms  {:.4} Gbps  ({hits} hits)", n_bits / ms / 1e6);

    // --- decode into HitVec (sparse) ---
    let start = Instant::now();
    let cb = HitVecRecordCallback::with_capacity(n.max(1));
    let mut dec = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, 0);
    dec.initialize();
    for b in &byte_streams {
        dec.decode(b);
    }
    dec.finalize();
    let ms = start.elapsed().as_secs_f64() * 1e3;
    let recs = dec.into_callback().take_records();
    let hits: i32 = recs.iter().map(|r| r.hits.count_hits()).sum();
    println!("HitVec : {ms:8.2} ms  {:.4} Gbps  ({hits} hits)", n_bits / ms / 1e6);

    // --- decode into a Histogram (no per-event container allocation): isolates the
    //     decode bit-work hot path from container churn ---
    let start = Instant::now();
    let cb = HistogramCallback::default();
    let mut dec = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, 0);
    dec.initialize();
    for b in &byte_streams {
        dec.decode(b);
    }
    dec.finalize();
    let ms = start.elapsed().as_secs_f64() * 1e3;
    let hits = dec.into_callback().histograms.global_hit_count();
    println!("Histo  : {ms:8.2} ms  {:.4} Gbps  ({hits} hits)", n_bits / ms / 1e6);
}
