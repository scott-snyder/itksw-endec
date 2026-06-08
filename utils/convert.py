#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e


def load_format(path: str | None, default_format: str) -> dict:
    if path is None:
        return e.format_from_string(default_format)
    return e.load_format(path)


def hitmaps_to_events(args: argparse.Namespace) -> None:
    fmt = load_format(args.format, args.default_format)
    hitmaps = e.load_hitmaps(args.input, e.HitVec)
    entries = [
        {"id": args.chip_id, "tag": args.tag + idx, "hits": hits, "errors": []}
        for idx, hits in enumerate(hitmaps)
    ]
    e.store_events(args.output, fmt["chip_type"], fmt["options"], entries)


def events_to_hitmaps(args: argparse.Namespace) -> None:
    events = e.load_events(args.input, e.HitVec)
    hitmaps = [entry["hits"] for entry in events["entries"] if "hits" in entry]
    e.store_hitmaps(args.output, hitmaps)


def main() -> None:
    parser = argparse.ArgumentParser(description="Convert between endec Hitmaps and Events files.")
    subparsers = parser.add_subparsers(dest="command", required=True)

    to_events = subparsers.add_parser("hitmaps-to-events")
    to_events.add_argument("-i", "--input", type=argparse.FileType("r"), default=sys.stdin)
    to_events.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    to_events.add_argument("--format")
    to_events.add_argument(
        "-f",
        "--default-format",
        default="rd53c",
        help="Comma-separated format tokens used when --format is omitted.",
    )
    to_events.add_argument("--chip-id", type=int, default=0)
    to_events.add_argument("--tag", type=int, default=0)
    to_events.set_defaults(func=hitmaps_to_events)

    to_hitmaps = subparsers.add_parser("events-to-hitmaps")
    to_hitmaps.add_argument("-i", "--input", type=argparse.FileType("r"), default=sys.stdin)
    to_hitmaps.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    to_hitmaps.set_defaults(func=events_to_hitmaps)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
