//! Encode/decode roundtrip benchmark, mirroring `tests/roundtrip_example.cpp` from the C++
//! tree.
//!
//! Usage: `roundtrip_example [<events> <occupancy> <seed>]`
//! (defaults: 1000 events, occupancy 0.2, seed 42).
//!
//! Run with:  cargo run --release --example roundtrip_example -- 100000 0.2 42

use std::time::Instant;

use itksw_defs::ChipType;
use itksw_ds::{FixedProbHitGen, HitContainer, HitGen, HitMap};
use itksw_endec::{DecCore, DecCoreIntf, Encoder, EncoderOptions, HitMapRecordCallback, Options};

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

    println!("N : {n}");
    println!("occupancy : {occ}");
    println!("seed : {seed}");

    let opt = Options::default();

    // --- generate ---
    println!("Generate N = {n} events");
    let mut hit_maps: Vec<HitMap> = Vec::with_capacity(n);
    let start = Instant::now();
    let mut gen = FixedProbHitGen::new(seed, occ);
    for _ in 0..n {
        let mut hm = HitMap::new();
        gen.apply_map(&mut hm);
        hit_maps.push(hm);
    }
    println!("Generation time: {:.3} ms", start.elapsed().as_secs_f64() * 1e3);

    // --- encode ---
    println!("Encode N = {n} events");
    let mut streams: Vec<Vec<u64>> = Vec::with_capacity(n);
    let start = Instant::now();
    for hm in &hit_maps {
        let mut encoder = Encoder::new(opt, EncoderOptions::default());
        encoder.initialize();
        encoder.encode_hitmap(0xff, hm);
        encoder.finalize();
        streams.push(encoder.get_data().to_vec());
    }
    let encode_ms = start.elapsed().as_secs_f64() * 1e3;
    println!("Encode time: {encode_ms:.3} ms");

    let n_bits: f64 = streams.iter().map(|s| s.len() as f64 * 64.0).sum();
    println!("Number of bits: {n_bits}");
    println!("Encode throughput: {:.4} Gbps", n_bits / encode_ms / 1e6);

    // --- decode ---
    println!("Decode N = {n} events");
    let start = Instant::now();
    let cb = HitMapRecordCallback::with_capacity(n.max(1));
    let mut dec_core = DecCore::new(opt, cb, ChipType::Rd53c);
    dec_core.initialize();
    for s in &streams {
        dec_core.decode_frames(s);
    }
    dec_core.finalize();
    let decode_ms = start.elapsed().as_secs_f64() * 1e3;
    println!("Decode time: {decode_ms:.3} ms");
    println!("Decode throughput: {:.4} Gbps", n_bits / decode_ms / 1e6);

    // --- validate ---
    println!("Validate N = {n} events");
    let start = Instant::now();
    let records = dec_core.into_callback().take_records();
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
