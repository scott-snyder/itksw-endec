//! Binary-tree hitmap compression (RD53B/RD53C). Rust port of `endec/BinaryTree.hpp`.
//!
//! The C++ builds several `constexpr` lookup tables at compile time; here they are built
//! lazily on first use via [`std::sync::OnceLock`]. The reference algorithms `encode_` /
//! `decode_impl_` are ported faithfully first; the LUTs accelerate the hot path and are
//! validated against the golden `ItkpixQCoreEncodingLUT` table in the crate tests.

use std::sync::OnceLock;

const LUT_LEN: u32 = 16;

/// Encode a 16-bit hitmap. Returns the bit length; writes the code (MSB-aligned within 30
/// bits, i.e. left-justified as produced by `encode_`) to `encoded`.
#[must_use]
pub fn encode(decoded: u32, encoded: &mut u32) -> u32 {
    let e = lut_encode()[(decoded & 0xffff) as usize];
    *encoded = (e & 0xffff_ffff) as u32;
    (e >> 32) as u32
}

/// Decode a hitmap from a 30-bit code. Returns the consumed bit length; writes the hitmap to
/// `decoded`.
#[must_use]
pub fn decode(encoded: u32, decoded: &mut u32) -> u32 {
    let enc = encoded & 0x3fff_ffff;
    let (dec_top, offset, length) = lut_top()[(enc >> (30 - LUT_LEN)) as usize];
    let mut hitmap = u32::from(dec_top);
    *decoded = hitmap;
    if offset == 0xff {
        return u32::from(length);
    }
    let enc2 = (enc >> offset) & 0x3fff;
    let (hitmap_hi, length2) = lut_bottom()[enc2 as usize];
    hitmap = *decoded & 0xff;
    hitmap |= u32::from(hitmap_hi) << 8;
    *decoded = hitmap;
    u32::from(length) + u32::from(length2)
}

/// Number of hits in a hitmap (popcount), used to size the ToT field.
#[must_use]
pub fn hit_count(hitmap: u32) -> u8 {
    (hitmap as u16).count_ones() as u8
}

/// The `(col_off, row_off)` positions of the set bits of `hitmap`, in ascending bit order.
#[must_use]
pub fn hit_positions(hitmap: u32) -> &'static [(u8, u8); 16] {
    &hit_lut()[(hitmap & 0xffff) as usize]
}

// ---- Reference (LUT-free) implementations ----

/// Port of C++ `encode_`: returns bit length, writes code to `encoded`.
fn encode_ref(decoded: u32, encoded: &mut u32) -> u32 {
    let mut b = [0u32; 8];
    for (i, bi) in b.iter_mut().enumerate() {
        *bi = (((decoded >> (2 * i)) & 0x1) << 1) | ((decoded >> (2 * i + 1)) & 0x1);
    }
    let one_bit = |value: u32| -> u32 { u32::from(value != 0) };
    let s1 = (one_bit(b[0] | b[1] | b[2] | b[3]) << 1) | one_bit(b[4] | b[5] | b[6] | b[7]);
    let s2t = (one_bit(b[0] | b[1]) << 1) | one_bit(b[2] | b[3]);
    let s2b = (one_bit(b[4] | b[5]) << 1) | one_bit(b[6] | b[7]);
    let s3tl = (one_bit(b[0]) << 1) | one_bit(b[1]);
    let s3tr = (one_bit(b[2]) << 1) | one_bit(b[3]);
    let s3bl = (one_bit(b[4]) << 1) | one_bit(b[5]);
    let s3br = (one_bit(b[6]) << 1) | one_bit(b[7]);

    let mut pos = 0u32;
    let mut code = 0u32;
    let mut write_two = |src: u32, pos: &mut u32| {
        if src == 0b01 {
            // A single 0 bit.
            *pos += 1;
        } else {
            code |= (src & 0x3) << (28 - *pos);
            *pos += 2;
        }
    };
    for val in [s1, s2t, s3tl, s3tr, b[0], b[1], b[2], b[3], s2b, s3bl, s3br, b[4], b[5], b[6], b[7]] {
        if val != 0 {
            write_two(val, &mut pos);
        }
    }
    *encoded = code;
    pos
}

/// Port of C++ `decode_impl_`; `decode_all` selects the top-level vs bottom-only walk.
fn decode_impl(encoded: u32, decoded: &mut u32, decode_all: bool) -> u32 {
    let mut pos = 0u32;
    let mut s1 = 0u32;
    let mut s2t = 0u32;
    let mut s3tl = 0u32;
    let mut s3tr = 0u32;
    let mut s2b = 0u32;
    let mut s3bl = 0u32;
    let mut s3br = 0u32;
    let mut b = [0u32; 8];

    let read_two = |dst: &mut u32, pos: &mut u32| {
        let val = (encoded >> (28 - *pos)) & 0x3;
        if val == 0b00 || val == 0b01 {
            *dst = 0b01;
            *pos += 1;
        } else {
            *dst = val;
            *pos += 2;
        }
    };

    let read = |branch: u32, index: usize, b: &mut [u32; 8], pos: &mut u32| {
        match branch & 3 {
            0b10 => read_two(&mut b[index], pos),
            0b01 => read_two(&mut b[index + 1], pos),
            0b11 => {
                read_two(&mut b[index], pos);
                read_two(&mut b[index + 1], pos);
            }
            _ => {}
        }
    };

    let read_bottom = |b: &mut [u32; 8], pos: &mut u32, s2b: &mut u32, s3bl: &mut u32, s3br: &mut u32| {
        read_two(s2b, pos);
        match *s2b & 3 {
            0b10 => {
                read_two(s3bl, pos);
                read(*s3bl, 4, b, pos);
            }
            0b01 => {
                read_two(s3br, pos);
                read(*s3br, 6, b, pos);
            }
            0b11 => {
                read_two(s3bl, pos);
                read_two(s3br, pos);
                read(*s3bl, 4, b, pos);
                read(*s3br, 6, b, pos);
            }
            _ => {}
        }
    };

    if decode_all {
        read_two(&mut s1, &mut pos);
        match s1 & 3 {
            0b10 => {
                read_two(&mut s2t, &mut pos);
                match s2t & 3 {
                    0b10 => {
                        read_two(&mut s3tl, &mut pos);
                        read(s3tl, 0, &mut b, &mut pos);
                    }
                    0b01 => {
                        read_two(&mut s3tr, &mut pos);
                        read(s3tr, 2, &mut b, &mut pos);
                    }
                    0b11 => {
                        read_two(&mut s3tl, &mut pos);
                        read_two(&mut s3tr, &mut pos);
                        read(s3tl, 0, &mut b, &mut pos);
                        read(s3tr, 2, &mut b, &mut pos);
                    }
                    _ => {}
                }
            }
            0b01 => {
                read_bottom(&mut b, &mut pos, &mut s2b, &mut s3bl, &mut s3br);
            }
            0b11 => {
                read_two(&mut s2t, &mut pos);
                match s2t & 3 {
                    0b10 => {
                        read_two(&mut s3tl, &mut pos);
                        read(s3tl, 0, &mut b, &mut pos);
                    }
                    0b01 => {
                        read_two(&mut s3tr, &mut pos);
                        read(s3tr, 2, &mut b, &mut pos);
                    }
                    0b11 => {
                        read_two(&mut s3tl, &mut pos);
                        read_two(&mut s3tr, &mut pos);
                        read(s3tl, 0, &mut b, &mut pos);
                        read(s3tr, 2, &mut b, &mut pos);
                    }
                    _ => {}
                }
                read_bottom(&mut b, &mut pos, &mut s2b, &mut s3bl, &mut s3br);
            }
            _ => {}
        }
    } else {
        read_bottom(&mut b, &mut pos, &mut s2b, &mut s3bl, &mut s3br);
    }

    let mut out = 0u32;
    for (i, &bi) in b.iter().enumerate() {
        out |= ((bi >> 1) & 0x1) << (i * 2);
        out |= (bi & 0x1) << (i * 2 + 1);
    }
    *decoded = out;
    pos
}

fn decode_ref(encoded: u32, decoded: &mut u32) -> u32 {
    decode_impl(encoded, decoded, true)
}

fn decode_bottom(encoded: u32, decoded: &mut u32) -> u32 {
    decode_impl(encoded, decoded, false)
}

// ---- Lazily-built lookup tables ----

fn lut_encode() -> &'static [u64; 1 << 16] {
    static LUT: OnceLock<Box<[u64; 1 << 16]>> = OnceLock::new();
    LUT.get_or_init(|| {
        let mut lut = vec![0u64; 1 << 16];
        for (i, slot) in lut.iter_mut().enumerate().skip(1) {
            let mut encoded = 0u32;
            let len = encode_ref(i as u32, &mut encoded);
            *slot = u64::from(encoded) | (u64::from(len) << 32);
        }
        boxed_array(lut)
    })
}

type TopEntry = (u16, u8, u8);

fn lut_top() -> &'static [TopEntry; 1 << 16] {
    static LUT: OnceLock<Box<[TopEntry; 1 << 16]>> = OnceLock::new();
    LUT.get_or_init(|| {
        let mut lut = vec![(0u16, 0u8, 0u8); 1 << LUT_LEN];
        for (i, slot) in lut.iter_mut().enumerate() {
            let mut decoded = 0u32;
            let mut length = decode_ref((i as u32) << (30 - LUT_LEN), &mut decoded);
            let mut offset = 0xffu32;
            if length > 16 {
                let shift = decoded & 0xff;
                let mut encoded = 0u32;
                length = encode_ref(shift, &mut encoded);
                offset = 16 - length;
            }
            *slot = ((decoded & 0xffff) as u16, (offset & 0xff) as u8, (length & 0xff) as u8);
        }
        boxed_array(lut)
    })
}

type BottomEntry = (u8, u8);

fn lut_bottom() -> &'static [BottomEntry; 1 << (30 - LUT_LEN)] {
    static LUT: OnceLock<Box<[BottomEntry; 1 << (30 - LUT_LEN)]>> = OnceLock::new();
    LUT.get_or_init(|| {
        let mut lut = vec![(0u8, 0u8); 1 << (30 - LUT_LEN)];
        for (i, slot) in lut.iter_mut().enumerate() {
            let mut decoded = 0u32;
            let length = decode_bottom((i as u32) << LUT_LEN, &mut decoded);
            *slot = ((decoded >> 8) as u8, length as u8);
        }
        boxed_array(lut)
    })
}

fn hit_lut() -> &'static [[(u8, u8); 16]; 1 << 16] {
    static LUT: OnceLock<Box<[[(u8, u8); 16]; 1 << 16]>> = OnceLock::new();
    LUT.get_or_init(|| {
        let mut lut = vec![[(0u8, 0u8); 16]; 1 << 16];
        for (hitmap, row) in lut.iter_mut().enumerate() {
            let mut index = 0usize;
            for bit in 0u8..16 {
                if (hitmap & (1 << bit)) == 0 {
                    continue;
                }
                row[index] = (bit % 8, bit / 8);
                index += 1;
            }
        }
        boxed_array(lut)
    })
}

/// Convert a `Vec<T>` of length `N` into `Box<[T; N]>` (safe, infallible by construction).
fn boxed_array<T: std::fmt::Debug, const N: usize>(v: Vec<T>) -> Box<[T; N]> {
    let boxed: Box<[T]> = v.into_boxed_slice();
    boxed
        .try_into()
        .unwrap_or_else(|_| unreachable!("vec length is N by construction"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ref_encode_decode_roundtrip_sample() {
        // Hitmap 0 (empty qcore) is never transmitted, so it is not part of the code space.
        for &hm in &[1u32, 0x8000, 0xffff, 0x1234, 0xabcd, 0x0f0f] {
            let mut encoded = 0u32;
            let len = encode_ref(hm, &mut encoded);
            let mut decoded = 0u32;
            let len2 = decode_ref(encoded, &mut decoded);
            assert_eq!(decoded, hm, "hitmap {hm:#06x}");
            assert_eq!(len, len2, "length mismatch for {hm:#06x}");
        }
    }

    #[test]
    fn lut_matches_ref_for_all_hitmaps() {
        for hm in 0u32..(1 << 16) {
            let mut enc_ref = 0u32;
            let len_ref = encode_ref(hm, &mut enc_ref);
            let mut enc_lut = 0u32;
            let len_lut = encode(hm, &mut enc_lut);
            assert_eq!((enc_ref, len_ref), (enc_lut, len_lut), "encode {hm:#06x}");

            // Decode the LUT-encoded value (left-justified into 30 bits).
            if hm != 0 {
                let code = enc_lut >> (30 - len_lut).min(30);
                let shifted = code << (30 - len_lut);
                let mut dec = 0u32;
                let dlen = decode(shifted, &mut dec);
                assert_eq!(dec, hm, "decode {hm:#06x}");
                assert_eq!(dlen, len_lut, "decode len {hm:#06x}");
            }
        }
    }
}
