//! Validate the binary-tree codec against the golden LUT extracted from YARR
//! (`tests/ItkpixQCoreEncodingLUT.h` in the C++ tree) for all 2^16 hitmaps.
//!
//! The `Tree` table stores the encoded value right-justified (`encoded >> (30 - len)`), and
//! `Length` stores the bit length. We parse both C-array literals from the header.

use itksw_endec::binary_tree;
use std::path::Path;

fn parse_u32_array(src: &str, name: &str) -> Vec<u32> {
    let start = src
        .find(name)
        .and_then(|i| src[i..].find('{').map(|j| i + j + 1))
        .expect("array start");
    let end = src[start..].find('}').expect("array end") + start;
    // Strip `//` line comments (e.g. the `// NOLINT(...)` after the opening brace).
    let cleaned: String = src[start..end]
        .lines()
        .map(|line| line.split("//").next().unwrap_or(""))
        .collect::<Vec<_>>()
        .join(" ");
    cleaned
        .split(',')
        .map(str::trim)
        .filter(|s| !s.is_empty())
        .map(|s| {
            if let Some(hex) = s.strip_prefix("0x").or_else(|| s.strip_prefix("0X")) {
                u32::from_str_radix(hex, 16).unwrap()
            } else {
                s.parse::<u32>().unwrap()
            }
        })
        .collect()
}

#[test]
fn codec_matches_golden_lut() {
    // Header lives in the C++ tree, two levels up from the crate dir.
    let path = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../../../tests/ItkpixQCoreEncodingLUT.h");
    let src = match std::fs::read_to_string(&path) {
        Ok(s) => s,
        Err(e) => {
            eprintln!("skipping golden LUT test: cannot read {}: {e}", path.display());
            return;
        }
    };

    let tree = parse_u32_array(&src, "Itkpixv2QCoreEncodingLUT_Tree");
    let length = parse_u32_array(&src, "Itkpixv2QCoreEncodingLUT_Length");
    assert_eq!(tree.len(), 1 << 16);
    assert_eq!(length.len(), 1 << 16);

    for hm in 0u32..(1 << 16) {
        let mut encoded = 0u32;
        let len = binary_tree::encode(hm, &mut encoded);
        // Right-justify our MSB-aligned code to compare with the golden table.
        let right_justified = if hm == 0 { 0 } else { encoded >> (30 - len) };

        assert_eq!(len, length[hm as usize], "length mismatch for hitmap {hm:#06x}");
        assert_eq!(
            right_justified, tree[hm as usize],
            "encoded value mismatch for hitmap {hm:#06x}"
        );

        // And decode the right-justified golden value back.
        if hm != 0 {
            let shifted = tree[hm as usize] << (30 - len);
            let mut decoded = 0u32;
            let dlen = binary_tree::decode(shifted, &mut decoded);
            assert_eq!(decoded, hm, "decode mismatch for hitmap {hm:#06x}");
            assert_eq!(dlen, len, "decode length mismatch for hitmap {hm:#06x}");
        }
    }
}
