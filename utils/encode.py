#!/usr/bin/env python3

import argparse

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


def load_input(path: str, input_type: str):
    if input_type == "hitmaps":
        return {"format": None, "entries": [{"id": 0, "tag": 0, "hits": hits} for hits in e.load_hitmaps(path, e.HitVec)]}
    return e.load_events(path, e.HitVec)


def main() -> None:
    parser = argparse.ArgumentParser(description="Encode Hitmaps or Events into endec Hitdata.")
    parser.add_argument("input")
    parser.add_argument("output")
    parser.add_argument("--input-type", choices=["hitmaps", "events"], default="hitmaps")
    parser.add_argument("--format", help="Format file required when input-type is hitmaps.")
    parser.add_argument("--chip-id", type=int, default=0)
    parser.add_argument("--tag", type=int, default=0)
    args = parser.parse_args()

    loaded = load_input(args.input, args.input_type)
    if loaded["format"] is None:
        if args.format is None:
            raise SystemExit("--format is required when encoding Hitmaps files")
        fmt = e.load_format(args.format)
    else:
        fmt = loaded["format"]

    entries = []
    for idx, entry in enumerate(loaded["entries"]):
        if "error" in entry:
            continue
        chip_id = int(entry.get("id", args.chip_id))
        tag = int(entry.get("tag", args.tag + idx))
        result = encode_hits(fmt["options"], fmt["chip_type"], chip_id, tag, entry["hits"])
        entries.append(result["data"])
        entries.extend({"error": error} for error in result["errors"])

    e.store_hitdata(args.output, fmt["chip_type"], fmt["options"], entries)


if __name__ == "__main__":
    main()
