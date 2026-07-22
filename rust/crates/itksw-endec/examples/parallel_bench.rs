//! Parallel decode throughput benchmark (rayon). Rust counterpart of the C++ `bench_parallel`.
//!
//! Builds a buffer of independent RD53C streams once, then measures:
//!   1. split  - the serial ES/NS boundary scan
//!   2. decode - histogram output (reduce = ChipHistograms::merge) over 1..N rayon threads
//!   3. decode - event-list output (reduce = ordered concat) over 1..N rayon threads
//!
//! Run: cargo run --release --example parallel_bench -- [n_streams] [occ] [seed] [full|stats|hit_count]

use std::time::Instant;

use itksw_ds::{FixedProbHitGen, HitGen, HitMap, HitVec, PixelStorageMode};
use itksw_endec::{
    decode_events_parallel, decode_histograms_parallel, split_streams, Encoder, EncoderOptions,
    Options,
};
use itksw_defs::ChipType;
use itksw_endec::options::DataFormat;

fn thread_counts(max: usize) -> Vec<usize> {
    let mut out: Vec<usize> = [1, 2, 4, 8, 16, 32].iter().copied().filter(|&n| n <= max).collect();
    if out.last() != Some(&max) {
        out.push(max);
    }
    out
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let n: usize = args.get(1).and_then(|s| s.parse().ok()).unwrap_or(20000);
    let occ: f32 = args.get(2).and_then(|s| s.parse().ok()).unwrap_or(0.01);
    let seed: u32 = args.get(3).and_then(|s| s.parse().ok()).unwrap_or(42);
    let pmode = match args.get(4).map(String::as_str) {
        Some("hit_count") => PixelStorageMode::HitCount,
        Some("stats") => PixelStorageMode::HitCountAndStats,
        _ => PixelStorageMode::Full,
    };

    let opt = Options { en_eos: false, ..Options::default() };
    let fmt = DataFormat { chip_type: ChipType::Rd53c, options: opt };

    // Build the buffer of independent streams once (each event = its own ES-terminated stream).
    let mut gen = FixedProbHitGen::new(seed, occ);
    let mut buffer: Vec<u64> = Vec::new();
    for i in 0..n {
        let mut hm = HitMap::new();
        gen.apply_map(&mut hm);
        let mut enc = Encoder::new(opt, EncoderOptions::default());
        enc.initialize();
        enc.encode_hitmap((i & 0xff) as u8, &hm);
        enc.finalize();
        buffer.extend_from_slice(enc.get_data());
    }
    let total_bits = buffer.len() as f64 * 64.0;
    let max_threads = std::thread::available_parallelism().map(|n| n.get()).unwrap_or(1);

    println!("parallel_bench: n_streams={n} occ={occ} seed={seed} pixel_mode={pmode:?}");
    println!("  buffer: {} frames, {:.2} Mbit, max_threads={max_threads}\n", buffer.len(), total_bits / 1e6);

    // 1. split (serial)
    let t0 = Instant::now();
    let streams = split_streams(&buffer, fmt.chip_type, 0b1111);
    let ms = t0.elapsed().as_secs_f64() * 1e3;
    println!("[split ] {ms:8.2} ms  {:8.3} Gbps  ({} streams)\n", total_bits / ms / 1e6, streams.len());

    // reference (serial via 1-thread pool) for correctness
    let reference = decode_histograms_parallel(&buffer, &fmt, pmode, 0b1111);

    // 2. histogram output scaling
    println!("HISTOGRAM output (reduce = ChipHistograms::merge)");
    println!("  {:<8} {:>10} {:>10} {:>8} {:>8}", "threads", "time[ms]", "Gbps", "speedup", "eff");
    let mut base_ms = 0.0;
    for nt in thread_counts(max_threads) {
        let pool = rayon::ThreadPoolBuilder::new().num_threads(nt).build().unwrap();
        let combined = pool.install(|| {
            let _ = decode_histograms_parallel(&buffer, &fmt, pmode, 0b1111); // warm up
            let t = Instant::now();
            let c = decode_histograms_parallel(&buffer, &fmt, pmode, 0b1111);
            (c, t.elapsed().as_secs_f64() * 1e3)
        });
        let (c, ms) = combined;
        if nt == 1 {
            base_ms = ms;
        }
        let ok = c.num_events == reference.num_events
            && c.pixel_hists == reference.pixel_hists
            && c.global_tot_stats == reference.global_tot_stats
            && c.tot_dist == reference.tot_dist
            && c.tag_dist == reference.tag_dist;
        println!(
            "  {:<8} {:>10.2} {:>10.3} {:>8.2} {:>7.0}%  {}",
            nt, ms, total_bits / ms / 1e6, base_ms / ms, (base_ms / ms) / nt as f64 * 100.0,
            if ok { "ok" } else { "MISMATCH" }
        );
    }

    // 3. event-list output scaling
    println!("\nEVENT-LIST output (reduce = ordered concat)");
    println!("  {:<8} {:>10} {:>10} {:>8} {:>8}", "threads", "time[ms]", "Gbps", "speedup", "eff");
    let mut base_ms_e = 0.0;
    for nt in thread_counts(max_threads) {
        let pool = rayon::ThreadPoolBuilder::new().num_threads(nt).build().unwrap();
        let (recs, ms) = pool.install(|| {
            let _ = decode_events_parallel::<HitVec>(&buffer, &fmt, 0b1111); // warm up
            let t = Instant::now();
            let r = decode_events_parallel::<HitVec>(&buffer, &fmt, 0b1111);
            (r, t.elapsed().as_secs_f64() * 1e3)
        });
        if nt == 1 {
            base_ms_e = ms;
        }
        println!(
            "  {:<8} {:>10.2} {:>10.3} {:>8.2} {:>7.0}%  ({} records)",
            nt, ms, total_bits / ms / 1e6, base_ms_e / ms, (base_ms_e / ms) / nt as f64 * 100.0, recs.len()
        );
    }
}
