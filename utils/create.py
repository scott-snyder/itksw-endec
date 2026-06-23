#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e
from itksw.pix.endec import serdes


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

    fmt = serdes.format_from_string(args.format)

    if args.type == "format":
        serdes.store_format(args.output, fmt)
    elif args.type == "hitmaps":
        serdes.store_hitmaps(args.output, [])
    elif args.type == "events":
        serdes.store_events(args.output, fmt, [])
    elif args.type == "hitdata":
        serdes.store_hitdata(args.output, fmt, [])
    else:
        raise AssertionError("unreachable")


if __name__ == "__main__":
    main()
