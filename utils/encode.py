#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e


def encode_hits(options: e.Options, chip_type: e.ChipType, chip_id: int, tag: int, hits) -> dict:
    encoder_options = e.EncoderOptions()
    encoder_options.chip_type = chip_type
    encoder_options.chip_id = chip_id

    encoder = e.Encoder(options, encoder_options)
    encoder.initialize()
    encoder.encode(tag, hits)
    encoder.finalize()

    entry = list(encoder.get_data())
    errors = list(encoder.get_errors())
    return {"data": entry, "errors": errors}


def load_input(stream):
    loaded = e.load(stream, e.HitVec)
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
        fmt = e.format_from_string(args.format)
    else:
        fmt = loaded["format"]

    entries = []
    for idx, entry in enumerate(loaded["entries"]):
        if "error" in entry:
            continue
        chip_id = int(entry.get("id", args.id))
        tag = int(entry.get("tag", args.tag + idx))
        result = encode_hits(fmt["options"], fmt["chip_type"], chip_id, tag, entry["hits"])
        entries.append(result["data"])
        entries.extend({"error": error} for error in result["errors"])

    e.store_hitdata(args.output, fmt["chip_type"], fmt["options"], entries)


if __name__ == "__main__":
    main()
