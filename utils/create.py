#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e


def main() -> None:
    parser = argparse.ArgumentParser(description="Create template endec JSON-lines files.")
    parser.add_argument("type", choices=["format", "hitmaps", "events", "hitdata"])
    parser.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    parser.add_argument(
        "-f",
        "--format",
        default="rd53c",
        help="Comma-separated format tokens, e.g. rd53c,eos,id,drop_tot,l1id,raw,crc.",
    )
    args = parser.parse_args()

    fmt = e.format_from_string(args.format)

    if args.type == "format":
        e.store_format(args.output, fmt["chip_type"], fmt["options"])
    elif args.type == "hitmaps":
        e.store_hitmaps(args.output, [])
    elif args.type == "events":
        e.store_events(args.output, fmt["chip_type"], fmt["options"], [])
    elif args.type == "hitdata":
        e.store_hitdata(args.output, fmt["chip_type"], fmt["options"], [])
    else:
        raise AssertionError("unreachable")


if __name__ == "__main__":
    main()
