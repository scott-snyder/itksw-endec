#!/usr/bin/env python3

import argparse
import sys
import matplotlib.pyplot as plt
import numpy as np

import itksw.pix.endec as e
from itksw.pix.endec import serdes

def decode_entries(entries, fmt: e.DataFormat, callback, chip_id: int | None = None) -> None:
    decoder = callback.make_decoder(fmt)
    if chip_id is not None:
        decoder.set_chip_id(chip_id)
    decoder.initialize()
    for entry in entries:
        decoder.decode(entry)
    decoder.finalize()

def main() -> None:
    parser = argparse.ArgumentParser(description="Decode and plot occupancy map of data")
    parser.add_argument("-i", "--input", type=argparse.FileType("r"), default=sys.stdin)
    # parser.add_argument("-o", "--output", type=argparse.FileType("w"), default=sys.stdout)
    # parser.add_argument("--container", choices=["hitvec", "hitmap"], default="hitvec")
    args = parser.parse_args()

    hitdata = serdes.load_hitdata(args.input)
    fmt = hitdata["format"]

    callbacks = []
    if fmt.options.en_chip_id:
        for chip_id in range(4):
            callback = e.HistogramCallback(e.PixelStorageMode.HIT_COUNT)
            decode_entries(hitdata["entries"], fmt, callback, chip_id)
            callbacks.append((chip_id, callback))
            # entries.extend(collect_entries(callback, chip_id))
    else:
        callback = e.HistogramCallback(e.PixelStorageMode.HIT_COUNT)
        decode_entries(hitdata["entries"], fmt, callback)
        callbacks.append((None, callback))
        # entries.extend(collect_entries(callback))

    for chip_id, callback in callbacks:
        chip_label = f"Chip ID {chip_id}" if chip_id is not None else "All chips"
        print(f"{chip_label} events: {callback.histograms.num_events}")
        print(f"{chip_label} hits: {callback.histograms.global_hit_count()}")
        print(f"{chip_label} errors: {callback.histograms.error_dist.array}")
        print(f"{chip_label} occupancy shape: {np.shape(callback.histograms.pixel_hists_array)}")

    if len(callbacks) == 4:
        fig, axes = plt.subplots(2, 2, constrained_layout=True)
        axes = list(axes.flat)
    else:
        fig, axes = plt.subplots(constrained_layout=True)
        axes = [axes]

    occupancies = [
        callback.histograms.pixel_hists_array[:, :, 0]
        for _, callback in callbacks
    ]
    vmax = max(np.max(occupancy) for occupancy in occupancies)

    images = []
    for ax, (chip_id, _), occupancy in zip(axes, callbacks, occupancies):
        image = ax.imshow(occupancy, origin="lower", aspect="auto", vmin=0, vmax=vmax)
        images.append(image)
        ax.set_title(f"Chip ID {chip_id}" if chip_id is not None else "Pixel Occupancy")
        ax.set_xlabel("Column")
        ax.set_ylabel("Row")

    fig.colorbar(images[-1], ax=axes, label="Hits")
    plt.show()

if __name__ == "__main__":
    main()
