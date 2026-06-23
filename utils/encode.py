#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e
from itksw.pix.endec import serdes


def encode_hits(fmt: e.DataFormat, chip_id: int, tag: int, hits) -> dict:
    encoder_options = e.EncoderOptions()
    encoder_options.chip_type = fmt.chip_type
    encoder_options.chip_id = chip_id

    encoder = e.Encoder(fmt.options, encoder_options)
    encoder.initialize()
    encoder.encode(tag, hits)
    encoder.finalize()

    entry = list(encoder.get_data())
    errors = list(encoder.get_errors())
    return {"data": entry, "errors": errors}


def load_input(stream):
    loaded = serdes.load(stream, e.HitVec)
    if isinstance(loaded, list):
        return {"format": None, "entries": [{"hits": hits} for hits in loaded]}
    return loaded


def main() -> None:
    parser = argparse.ArgumentParser(description="Encode Hitmaps or Events into endec Hitdata.")
    parser.add_argument("-i", "--input", type=argparse.FileType("r"), default=sys.stdin)
    parser.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    parser.add_argument(
        "-f",
        "--format",
        default="rd53c",
        help="Comma-separated format tokens used for Hitmaps input.",
    )
    parser.add_argument("--id", "--chip-id", type=int, default=0)
    parser.add_argument("--tag", type=int, default=0)
    args = parser.parse_args()

    loaded = load_input(args.input)
    if loaded["format"] is None:
        fmt = serdes.format_from_string(args.format)
    else:
        fmt = loaded["format"]

    entries = []
    for idx, entry in enumerate(loaded["entries"]):
        if "error" in entry:
            continue
        chip_id = int(entry.get("id", args.id))
        tag = int(entry.get("tag", args.tag + idx))
        result = encode_hits(fmt, chip_id, tag, entry["hits"])
        entries.append(result["data"])
        entries.extend({"error": error} for error in result["errors"])

    serdes.store_hitdata(args.output, fmt, entries)


if __name__ == "__main__":
    main()
