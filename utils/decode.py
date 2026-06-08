#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e


def make_callback(container: str):
    return e.HitMapRecordCallback() if container == "hitmap" else e.HitVecRecordCallback()


def decode_entries(entries, fmt: dict, callback, chip_id: int | None = None) -> None:
    decoder = callback.make_decoder(fmt["options"], fmt["chip_type"])
    if chip_id is not None:
        decoder.set_chip_id(chip_id)
    decoder.initialize()
    for entry in entries:
        if isinstance(entry, dict) and "error" in entry:
            continue
        decoder.decode(entry)
    decoder.finalize()


def collect_entries(callback, chip_id: int | None = None) -> list:
    entries = []
    for record in callback.records:
        if chip_id is not None:
            record.id = chip_id
        entries.append(record)
    entries.extend({"error": error} for error in callback.orphan_errors)
    return entries


def main() -> None:
    parser = argparse.ArgumentParser(description="Decode endec Hitdata into Events.")
    parser.add_argument("-i", "--input", type=argparse.FileType("r"), default=sys.stdin)
    parser.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    parser.add_argument("--container", choices=["hitvec", "hitmap"], default="hitvec")
    args = parser.parse_args()

    hitdata = e.load_hitdata(args.input)
    fmt = hitdata["format"]

    entries = []
    if fmt["options"].en_chip_id:
        for chip_id in range(4):
            callback = make_callback(args.container)
            decode_entries(hitdata["entries"], fmt, callback, chip_id)
            entries.extend(collect_entries(callback, chip_id))
    else:
        callback = make_callback(args.container)
        decode_entries(hitdata["entries"], fmt, callback)
        entries.extend(collect_entries(callback))

    e.store_events(args.output, fmt["chip_type"], fmt["options"], entries)


if __name__ == "__main__":
    main()
