//! Parallel stream decoding via rayon. Rust port of the C++ `StreamSplit.hpp` +
//! `ParallelDecode.hpp`.
//!
//! A fully-recognized frame buffer splits into independent, ES/NS-delimited streams (see
//! [`split_streams`]). Each stream is a self-contained input for [`decode_stream`] with a fresh
//! [`DecStreamState`] and no shared mutable state, so the slices decode in parallel. Two combined
//! outputs are provided:
//!
//! * [`decode_histograms_parallel`] — each worker fills a private [`ChipHistograms`]; the results
//!   are reduced by summation ([`ChipHistograms::merge`]).
//! * [`decode_events_parallel`] — each worker decodes into its own record list; the lists are
//!   concatenated in stream order, matching a serial decode.

use itksw_defs::{find_eos_rd53b, find_eos_rd53c, ChipType};
use itksw_ds::{ChipHistograms, HitContainer, PixelStorageMode};
use rayon::prelude::*;

use crate::callbacks::{EventRecord, EventRecordCallback, HistogramCallback};
use crate::callbacks_traits::DebugEventVoid;
use crate::dec_stream::{decode_stream, decode_stream_end, DecStreamState};
use crate::mem_stream::MemStreamProvider;
use crate::options::DataFormat;

/// Split a frame buffer into fully-recognized, independently-decodable stream slices.
///
/// Single serial pass using the chip-type-appropriate end-of-stream search (bit 63 = ES for
/// RD53C on the current word, NS for RD53B on the following word, plus chip-ID filtering). Only
/// complete streams are returned; a trailing incomplete stream is dropped since it cannot be
/// decoded in isolation. Returned ranges index into `frames` (no data copied).
#[must_use]
pub fn split_streams(frames: &[u64], chip_type: ChipType, chip_id_filter: u8) -> Vec<(usize, usize)> {
    let mut streams = Vec::new();
    let size = frames.len();
    let mut cur = 0usize;

    while cur < size {
        // RD53C: a lone all-zero filler frame between streams is skipped (matches DecEngine).
        if chip_type == ChipType::Rd53c && frames[cur] == 0 {
            cur += 1;
            continue;
        }
        let end = match chip_type {
            ChipType::Rd53b => find_eos_rd53b(frames, cur, chip_id_filter),
            ChipType::Rd53c => find_eos_rd53c(frames, cur, chip_id_filter),
        };
        match end {
            None => break, // trailing incomplete stream: not decodable in isolation
            Some(e) => {
                streams.push((cur, e + 1));
                cur = e + 1;
            }
        }
    }
    streams
}

/// Decode one already-recognized stream slice into `cb` with a fresh state.
fn decode_one_stream<C: crate::callbacks_traits::EventCallback>(slice: &[u64], fmt: &DataFormat, cb: &mut C) {
    let reserved = fmt.options.reserved_bits();
    let mut prov = MemStreamProvider::new(slice, (64 - reserved) as usize, 0b1111);
    let mut debug_cb = DebugEventVoid;
    let mut state = DecStreamState::default();
    decode_stream(fmt, cb, &mut prov, &mut debug_cb, &mut state);
    decode_stream_end(fmt, cb, &mut prov, &mut debug_cb, &mut state);
}

/// Decode a frame buffer in parallel into a combined [`ChipHistograms`].
///
/// The buffer is split into complete streams, decoded across the rayon thread pool into private
/// per-thread histograms, then reduced by summation. The result is independent of thread count.
#[must_use]
pub fn decode_histograms_parallel(
    frames: &[u64],
    fmt: &DataFormat,
    pixel_mode: PixelStorageMode,
    chip_id_filter: u8,
) -> ChipHistograms {
    let streams = split_streams(frames, fmt.chip_type, chip_id_filter);

    // Partition the stream list into one contiguous chunk per worker and decode each chunk into a
    // single private histogram. This bounds the number of (large) per-pixel histogram allocations
    // and merges to the worker count -- rayon's per-work-item `fold` would otherwise allocate and
    // merge a fresh histogram for every stolen sub-range, which for the big FULL/hit_count pixel
    // arrays dominates the runtime and destroys scaling.
    let n_workers = rayon::current_num_threads().max(1);
    let chunk_size = streams.len().div_ceil(n_workers).max(1);
    streams
        .par_chunks(chunk_size)
        .map(|chunk| {
            let mut cb = HistogramCallback::new(pixel_mode);
            for &(begin, end) in chunk {
                decode_one_stream(&frames[begin..end], fmt, &mut cb);
            }
            cb.histograms
        })
        .reduce(
            || ChipHistograms::new(pixel_mode),
            |mut a, b| {
                let _ = a.merge(&b);
                a
            },
        )
}

/// Decode a frame buffer in parallel into a combined, stream-ordered event list.
///
/// Each stream slice is decoded independently and the resulting record lists are concatenated in
/// input order, so the combined list matches a serial decode.
#[must_use]
pub fn decode_events_parallel<T: HitContainer + Send>(
    frames: &[u64],
    fmt: &DataFormat,
    chip_id_filter: u8,
) -> Vec<EventRecord<T>> {
    let streams = split_streams(frames, fmt.chip_type, chip_id_filter);

    // map preserves order: per-slice record vectors are flattened in stream order.
    streams
        .par_iter()
        .map(|&(begin, end)| {
            let mut cb = EventRecordCallback::<T>::new();
            decode_one_stream(&frames[begin..end], fmt, &mut cb);
            cb.take_records()
        })
        .collect::<Vec<_>>()
        .into_iter()
        .flatten()
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    use itksw_ds::{FixedProbHitGen, HitGen, HitMap, HitVec};

    use crate::encoder::Encoder;
    use crate::options::{EncoderOptions, Options};

    /// Build a buffer of `n` independent RD53C streams (one event each).
    fn build_streams(n: usize, occ: f32, seed: u32) -> (Vec<u64>, Options) {
        let opt = Options { en_eos: false, ..Options::default() };
        let mut gen = FixedProbHitGen::new(seed, occ);
        let mut buffer = Vec::new();
        for i in 0..n {
            let mut hm = HitMap::new();
            gen.apply_map(&mut hm);
            let mut enc = Encoder::new(opt, EncoderOptions::default());
            enc.initialize();
            enc.encode_hitmap((i & 0xff) as u8, &hm);
            enc.finalize();
            buffer.extend_from_slice(enc.get_data());
        }
        (buffer, opt)
    }

    #[test]
    fn split_finds_all_streams() {
        let (buffer, _opt) = build_streams(50, 0.02, 7);
        let streams = split_streams(&buffer, ChipType::Rd53c, 0b1111);
        assert_eq!(streams.len(), 50);
        // Slices are contiguous and cover the whole buffer.
        assert_eq!(streams.first().unwrap().0, 0);
        for w in streams.windows(2) {
            assert_eq!(w[0].1, w[1].0);
        }
    }

    #[test]
    fn parallel_histograms_match_serial() {
        let (buffer, opt) = build_streams(500, 0.02, 11);
        let fmt = DataFormat { chip_type: ChipType::Rd53c, options: opt };

        // Serial reference: decode every stream into one callback.
        let streams = split_streams(&buffer, fmt.chip_type, 0b1111);
        let mut serial = HistogramCallback::new(PixelStorageMode::Full);
        for &(b, e) in &streams {
            decode_one_stream(&buffer[b..e], &fmt, &mut serial);
        }

        let parallel = decode_histograms_parallel(&buffer, &fmt, PixelStorageMode::Full, 0b1111);
        assert_eq!(parallel.num_events, serial.histograms.num_events);
        assert_eq!(parallel.pixel_hists, serial.histograms.pixel_hists);
        assert_eq!(parallel.global_tot_stats, serial.histograms.global_tot_stats);
        assert_eq!(parallel.tot_dist, serial.histograms.tot_dist);
        assert_eq!(parallel.tag_dist, serial.histograms.tag_dist);
    }

    #[test]
    fn parallel_events_preserve_order_and_count() {
        let (buffer, opt) = build_streams(500, 0.02, 13);
        let fmt = DataFormat { chip_type: ChipType::Rd53c, options: opt };
        let recs = decode_events_parallel::<HitVec>(&buffer, &fmt, 0b1111);
        assert_eq!(recs.len(), 500);
        // Tags were assigned as (i & 0xff); the concat must preserve that order.
        for (i, r) in recs.iter().enumerate() {
            assert_eq!(r.tag, (i & 0xff) as u8);
        }
    }
}
