#!/usr/bin/env python3

import argparse
import sys

import itksw.pix.endec as e
from itksw.pix.endec import serdes


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate hitmaps using the bound hit generators.")
    parser.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    parser.add_argument("-n", "--events", type=int, default=1)
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--container", choices=["hitmap", "hitvec"], default="hitmap")
    subparsers = parser.add_subparsers(dest="mode", required=True)

    fixed_occ = subparsers.add_parser("fixed-occ", help="Generate a fixed number of hits per event.")
    fixed_occ.add_argument("occupancy", type=int)

    fixed_prob = subparsers.add_parser("fixed-prob", help="Generate hits with a fixed per-pixel probability.")
    fixed_prob.add_argument("probability", type=float)

    args = parser.parse_args()

    if args.mode == "fixed-occ":
        generator = e.FixedOccHitGen(args.seed, args.occupancy)
    else:
        generator = e.FixedProbHitGen(args.seed, args.probability)

    container_type = e.HitMap if args.container == "hitmap" else e.HitVec
    hitmaps = []
    for _ in range(args.events):
        hits = container_type()
        generator.apply(hits)
        hitmaps.append(hits)

    serdes.store_hitmaps(args.output, hitmaps)


if __name__ == "__main__":
    main()
