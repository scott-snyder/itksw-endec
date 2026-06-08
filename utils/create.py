#!/usr/bin/env python3

import argparse

import itksw.pix.endec as e


def set_bool(value: str) -> bool:
    if value.lower() in {"1", "true", "yes", "on"}:
        return True
    if value.lower() in {"0", "false", "no", "off"}:
        return False
    raise argparse.ArgumentTypeError(f"invalid boolean value: {value}")


def make_options(args: argparse.Namespace) -> e.Options:
    options = e.Options()
    options.en_chip_id = args.en_chip_id
    options.en_l1id = args.en_l1id
    options.en_bcid = args.en_bcid
    options.en_crc = args.en_crc
    options.en_eos = args.en_eos
    options.drop_tot = args.drop_tot
    options.raw_hitmap = args.raw_hitmap
    return options


def main() -> None:
    parser = argparse.ArgumentParser(description="Create template endec JSON-lines files.")
    parser.add_argument("output")
    parser.add_argument("type", choices=["format", "hitmaps", "events", "hitdata"])
    parser.add_argument("--chip-type", choices=["RD53B", "RD53C"], default="RD53C")
    parser.add_argument("--en-chip-id", type=set_bool, default=True)
    parser.add_argument("--en-l1id", type=set_bool, default=False)
    parser.add_argument("--en-bcid", type=set_bool, default=False)
    parser.add_argument("--en-crc", type=set_bool, default=False)
    parser.add_argument("--en-eos", type=set_bool, default=True)
    parser.add_argument("--drop-tot", type=set_bool, default=False)
    parser.add_argument("--raw-hitmap", type=set_bool, default=False)
    args = parser.parse_args()

    options = make_options(args)

    if args.type == "format":
        e.store_format(args.output, args.chip_type, options)
    elif args.type == "hitmaps":
        e.store_hitmaps(args.output, [])
    elif args.type == "events":
        e.store_events(args.output, args.chip_type, options, [])
    elif args.type == "hitdata":
        e.store_hitdata(args.output, args.chip_type, options, [])
    else:
        raise AssertionError("unreachable")


if __name__ == "__main__":
    main()
