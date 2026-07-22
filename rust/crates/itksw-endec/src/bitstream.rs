//! Generic bit reader/writer. Rust port of `endec/Bitstream.hpp`.
//!
//! The C++ lives in the separate `itksw::itkpix::endec` namespace and is templated over the
//! buffer's word type. It is not used by the main encode/decode pipeline (which uses
//! `EncStream`/`MemStreamProvider`); this port covers the `u64`-word case, preserving the
//! `Offset` (per-word reserved header-bit) accounting and the one/two/three-word fetch and
//! write paths.

/// Extract `len` bits starting at bit `start` (LSB-relative) from `value`.
#[inline]
#[must_use]
pub fn bit_extract(value: u64, start: usize, len: usize) -> u64 {
    if len == 0 {
        return 0;
    }
    let mask = if len >= 64 { u64::MAX } else { (1u64 << len) - 1 };
    (value >> start) & mask
}

/// Insert the low `len` bits of `value` into `dst` starting at bit `start` (LSB-relative).
#[inline]
pub fn bit_insert(value: u64, dst: &mut u64, start: usize, len: usize) {
    if len == 0 {
        return;
    }
    let field_mask = if len >= 64 { u64::MAX } else { (1u64 << len) - 1 };
    let extracted = value & field_mask;
    let mask = field_mask << start;
    *dst &= !mask;
    *dst |= extracted << start;
}

const N_BITS: usize = 64;

/// Reads MSB-first bit fields from a `&[u64]` buffer, honoring an `offset` of reserved header
/// bits at the top of every word. Rust port of `BitStreamReader<Buffer>` for `u64` words.
pub struct BitStreamReader<'a> {
    data: &'a [u64],
    size: usize,
    offset: usize,
    index: usize,
    n_bits_in_word: usize,
}

impl<'a> BitStreamReader<'a> {
    /// Construct over `data` with `offset` reserved header bits per word.
    #[must_use]
    pub fn new(data: &'a [u64], offset: usize) -> Self {
        Self {
            data,
            size: data.len() * N_BITS,
            offset,
            index: offset,
            n_bits_in_word: N_BITS - offset,
        }
    }

    /// The first word of the buffer.
    #[must_use]
    pub fn first_word(&self) -> u64 {
        self.data[0]
    }

    /// Number of bits left to read.
    #[must_use]
    pub fn left(&self) -> usize {
        self.size.saturating_sub(self.index)
    }

    /// Current bit index.
    #[must_use]
    pub fn index(&self) -> usize {
        self.index
    }

    /// Seek to absolute bit position `n` (plus the offset). Returns false if out of range.
    pub fn set(&mut self, n: usize) -> bool {
        if n >= self.size {
            return false;
        }
        self.index = n + self.offset;
        true
    }

    /// Advance the read position by `n` bits without reading. Returns false if out of range.
    pub fn advance(&mut self, n: usize) -> bool {
        if self.index + n > self.size {
            return false;
        }
        let i_bit = self.index % N_BITS;
        let left = N_BITS - i_bit;
        if n <= left {
            self.index += n;
            if n == left {
                self.index += self.offset;
            }
            return true;
        }
        let w2 = n - left;
        if w2 <= self.n_bits_in_word {
            self.index += n + self.offset;
            if w2 == self.n_bits_in_word {
                self.index += self.offset;
            }
            return true;
        }
        self.index += 2 * self.offset + n;
        true
    }

    fn fetch_impl(&mut self, n: usize, advance: bool) -> (bool, u64) {
        if self.index + n > self.size {
            return (false, 0);
        }
        let i_word = self.index / N_BITS;
        let i_bit = self.index % N_BITS;
        let left = N_BITS - i_bit;
        if n <= left {
            let value = bit_extract(self.data[i_word], left - n, n);
            if advance {
                self.index += n;
                if n == left {
                    self.index += self.offset;
                }
            }
            return (true, value);
        }
        let w2 = n - left;
        if w2 <= self.n_bits_in_word {
            let word_1 = bit_extract(self.data[i_word], 0, left);
            let word_2 = bit_extract(self.data[i_word + 1], self.n_bits_in_word - w2, w2);
            let value = word_2 | (word_1 << w2);
            if advance {
                self.index += n + self.offset;
                if w2 == self.n_bits_in_word {
                    self.index += self.offset;
                }
            }
            return (true, value);
        }
        let w3 = (n - left) - self.n_bits_in_word;
        let word_1 = bit_extract(self.data[i_word], 0, left);
        let word_2 = bit_extract(self.data[i_word + 1], 0, self.n_bits_in_word);
        let word_3 = bit_extract(self.data[i_word + 2], self.n_bits_in_word - w3, w3);
        let value = (word_1 << i_bit) | (word_2 << (i_bit - self.n_bits_in_word)) | word_3;
        if advance {
            self.index += 2 * self.offset + n;
        }
        (true, value)
    }

    /// Read `n` bits without advancing. Returns `(success, value)`.
    pub fn prefetch(&mut self, n: usize) -> (bool, u64) {
        self.fetch_impl(n, false)
    }

    /// Read `n` bits, advancing the position. Returns `(success, value)`.
    pub fn fetch(&mut self, n: usize) -> (bool, u64) {
        self.fetch_impl(n, true)
    }
}

/// Writes MSB-first bit fields into a growable `Vec<u64>`, honoring an `offset` of reserved
/// header bits per word. Rust port of `BitStreamWriter<Buffer>` for a push-back `u64` buffer.
pub struct BitStreamWriter {
    /// The backing word buffer.
    pub data: Vec<u64>,
    offset: usize,
    size: usize,
    index: usize,
    n_bits_in_word: usize,
}

impl BitStreamWriter {
    /// Construct over `data` with `offset` reserved header bits per word.
    #[must_use]
    pub fn new(data: Vec<u64>, offset: usize) -> Self {
        let size = data.len() * N_BITS;
        Self {
            data,
            offset,
            size,
            index: offset,
            n_bits_in_word: N_BITS - offset,
        }
    }

    /// Bits remaining in the currently-allocated buffer.
    #[must_use]
    pub fn left(&self) -> usize {
        self.size - self.index
    }

    /// Total buffer size in bits.
    #[must_use]
    pub fn size(&self) -> usize {
        self.size
    }

    /// Number of words used so far (rounded up).
    #[must_use]
    pub fn word_size(&self) -> usize {
        let i_word = self.index / N_BITS;
        let i_bit = self.index % N_BITS;
        i_word + usize::from(i_bit > 0)
    }

    /// Write the low `n` bits of `value`, growing the buffer as needed. Always succeeds
    /// (push-back buffer). Returns true, matching the C++ vector specialization.
    pub fn write(&mut self, value: u64, n: usize) -> bool {
        if self.index + n > self.size {
            self.data.push(0);
            self.size += N_BITS;
        }
        let i_word = self.index / N_BITS;
        let i_bit = self.index % N_BITS;
        let left = N_BITS - i_bit;
        if n <= left {
            bit_insert(value, &mut self.data[i_word], left - n, n);
            self.index += n;
            if n == left {
                self.index += self.offset;
            }
            return true;
        }
        let w2 = n - left;
        if w2 <= self.n_bits_in_word {
            let word_1 = value >> w2;
            let word_2 = value;
            bit_insert(word_1, &mut self.data[i_word], 0, left);
            bit_insert(word_2, &mut self.data[i_word + 1], self.n_bits_in_word - w2, w2);
            self.index += n + self.offset;
            if w2 == self.n_bits_in_word {
                self.index += self.offset;
            }
            return true;
        }
        let w3 = (n - left) - self.n_bits_in_word;
        let word_1 = value >> i_bit;
        let word_2 = value >> (self.offset + i_bit);
        let word_3 = value;
        bit_insert(word_1, &mut self.data[i_word], 0, left);
        bit_insert(word_2, &mut self.data[i_word + 1], 0, self.n_bits_in_word);
        bit_insert(word_3, &mut self.data[i_word + 2], self.n_bits_in_word - w3, w3);
        self.index += 2 * self.offset + n;
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn write_then_read_roundtrip() {
        let mut w = BitStreamWriter::new(Vec::new(), 0);
        let fields: [(u64, usize); 5] = [(0b101, 3), (0xff, 8), (0x1a2b, 16), (0x7, 3), (0x0, 5)];
        for &(v, n) in &fields {
            assert!(w.write(v, n));
        }
        let data = w.data.clone();
        let mut r = BitStreamReader::new(&data, 0);
        for &(v, n) in &fields {
            let (ok, got) = r.fetch(n);
            assert!(ok);
            assert_eq!(got, v, "field {v:#x}/{n}");
        }
    }
}
