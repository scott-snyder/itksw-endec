//! Encode/decode roundtrip benchmark using the frame-by-frame `DecoderV2` (RD53C), mirroring
//! `tests/roundtrip_example_v2.cpp` from the C++ tree.
//!
//! Usage: `roundtrip_example_v2 [<events> <occupancy> <seed>]`
//! (defaults: 1000 events, occupancy 0.2, seed 42).
//!
//! Run with:  cargo run --release --example roundtrip_example_v2 -- 100000 0.2 42

use std::time::Instant;

use itksw_ds::{FixedProbHitGen, HitContainer, HitGen, HitMap};
use itksw_endec::{
    ChipIDBehaviour, DecoderV2, Encoder, EncoderOptions, HitMapRecordCallback, Options,
};

/// Reinterpret 64-bit frames as little-endian bytes (mirrors the C++ `frames_as_bytes`).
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
        (
            args[1].parse().expect("events"),
            args[2].parse().expect("occupancy"),
            args[3].parse().expect("seed"),
        )
    } else if args.len() == 1 {
        (1000, 0.2, 42)
    } else {
        eprintln!("Usage: {} <events> <occupancy> <seed>", args[0]);
        std::process::exit(1);
    };

    println!("n : {n}");
    println!("occupancy : {occ}");
    println!("seed : {seed}");

    // DecoderV2 is RD53C and does not use the EoS marker.
    let opt = Options { en_eos: false, ..Options::default() };

    // --- generate + encode ---
    println!("Generate n = {n} events");
    let mut hit_maps: Vec<HitMap> = Vec::with_capacity(n);
    let mut streams: Vec<Vec<u64>> = Vec::with_capacity(n);
    let start = Instant::now();
    let mut gen = FixedProbHitGen::new(seed, occ);
    for _ in 0..n {
        let mut hm = HitMap::new();
        gen.apply_map(&mut hm);
        let mut encoder = Encoder::new(opt, EncoderOptions::default());
        encoder.initialize();
        encoder.encode_hitmap(0xff, &hm);
        encoder.finalize();
        streams.push(encoder.get_data().to_vec());
        hit_maps.push(hm);
    }
    println!("Generation time: {:.3} ms", start.elapsed().as_secs_f64() * 1e3);

    // --- decode ---
    println!("Decode n = {n} events");
    let start = Instant::now();
    let cb = HitMapRecordCallback::with_capacity(n.max(1));
    let mut decoder = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, 0);
    decoder.initialize();
    for s in &streams {
        decoder.decode(&frames_as_bytes(s));
    }
    decoder.finalize();
    let decode_ms = start.elapsed().as_secs_f64() * 1e3;
    println!("Decode time: {decode_ms:.3} ms");

    let n_bits: f64 = streams.iter().map(|s| s.len() as f64 * 64.0).sum();
    println!("Number of bits: {n_bits}");
    println!("Decode throughput: {:.4} Gbps", n_bits / decode_ms / 1e6);

    // --- validate ---
    println!("Validate n = {n} events");
    let start = Instant::now();
    let records = decoder.into_callback().take_records();
    let mut success = true;
    if records.len() != hit_maps.len() {
        println!(
            "Decoded {} hitmaps, expected {}",
            records.len(),
            hit_maps.len()
        );
        success = false;
    } else {
        for (i, (rec, expected)) in records.iter().zip(hit_maps.iter()).enumerate() {
            if rec.hits != *expected {
                println!("Validation failed for hit map #{i}");
                success = false;
                break;
            }
        }
    }
    println!("Validation time: {:.3} ms", start.elapsed().as_secs_f64() * 1e3);
    println!("Total hits: {}", hit_maps.iter().map(HitContainer::count_hits).sum::<i32>());

    if success {
        println!("OK");
    } else {
        std::process::exit(255);
    }
}
