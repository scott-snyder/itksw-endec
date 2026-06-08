#!/usr/bin/env python3

import argparse

import itksw.pix.endec as e


def main() -> None:
    parser = argparse.ArgumentParser(description="Decode endec Hitdata into Events.")
    parser.add_argument("input")
    parser.add_argument("output")
    parser.add_argument("--container", choices=["hitvec", "hitmap"], default="hitvec")
    args = parser.parse_args()

    hitdata = e.load_hitdata(args.input)
    fmt = hitdata["format"]

    callback = e.HitMapRecordCallback() if args.container == "hitmap" else e.HitVecRecordCallback()
    decoder = callback.make_decoder(fmt["options"], fmt["chip_type"])
    decoder.initialize()
    for entry in hitdata["entries"]:
        if isinstance(entry, dict) and "error" in entry:
            continue
        decoder.decode(entry)
    decoder.finalize()

    entries = list(callback.records)
    entries.extend({"error": error} for error in callback.orphan_errors)
    e.store_events(args.output, fmt["chip_type"], fmt["options"], entries)


if __name__ == "__main__":
    main()
