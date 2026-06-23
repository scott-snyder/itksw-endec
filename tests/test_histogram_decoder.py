import numpy as np
import itksw.pix.endec as e
import itksw.pix.ds as ds

test_data = [
    0x0000c6e811e23940,
    0x0ba7948523986373,
    0x1295d0c3a4bb6b82,
    0x105e47a8b5521319,
    0x8c29200000000000
]

h = e.HistogramCallback(ds.PixelStorageMode.FULL)
dec = h.make_decoder(e.Options(), e.ChipType.RD53C)
dec.initialize()
dec.decode(test_data)
dec.finalize()

hist = h.histograms
pixel_array = hist.pixel_hists.array
pixel_values = hist.pixel_hists.values

print(f"Global hit count: {hist.global_hit_count()}")
print(f"Global ToT mean: {hist.global_tot_mean()}")
print(f"Global ToT dist shape: {hist.tot_dist.array.shape}")
print(f"Global tag dist shape: {hist.tag_dist.array.shape}")
print(f"Error dist shape: {hist.error_dist.array.shape}")
print(f"Number of events: {hist.num_events}")
print(f"Pixel histogram shape: {pixel_array.shape}")
print(f"Histogram convenience shape: {hist.pixel_hists.shape}")
print(f"Histogram convenience dtype: {hist.pixel_hists.dtype}")

hit_count_channel = hist.pixel_layout.hit_count_channel()
tot_sum_channel = hist.pixel_layout.tot_sum_channel()
totsq_sum_channel = hist.pixel_layout.totsq_sum_channel()
pixel_stats_channels = ds.HistogramStatsChannels(hit_count_channel, tot_sum_channel, totsq_sum_channel)

non_zero_pixels = np.argwhere(pixel_array[:, :, hit_count_channel] > 0)
print("Non-zero per-pixel stats:")
for row, col in non_zero_pixels:
    hit_count = int(pixel_array[row, col, hit_count_channel])
    tot_sum = int(pixel_array[row, col, tot_sum_channel])
    totsq_sum = int(pixel_array[row, col, totsq_sum_channel])
    mean = hist.pixel_hists.get_mean(pixel_stats_channels, col, row)
    variance = hist.pixel_hists.get_variance(pixel_stats_channels, col, row)
    stddev = hist.pixel_hists.get_stddev(pixel_stats_channels, col, row)
    print(
        f"  col={col}, row={row}, hits={hit_count}, tot_sum={tot_sum}, "
        f"totsq_sum={totsq_sum}, mean={mean}, stddev={stddev}"
    )

assert isinstance(pixel_array, np.ndarray)
assert isinstance(pixel_values, np.ndarray)
assert pixel_array.shape == (e.ItkChip.nRow, e.ItkChip.nCol, hist.pixel_layout.channel_count())
assert pixel_values.shape == (e.ItkChip.nRow * e.ItkChip.nCol * hist.pixel_layout.channel_count(),)
assert hist.pixel_hists.shape == (e.ItkChip.nRow, e.ItkChip.nCol, hist.pixel_layout.channel_count())
assert hist.pixel_hists.ndim == 3
assert hist.pixel_hists.dtype == "uint32"
assert hist.error_dist.array.shape == (e.ItkChip.nQRow + 1, e.ItkChip.nCCol + 1, e.EVENT_ERROR_COUNT)
assert hist.num_events == 1
assert hist.global_hit_count() > 0
assert hist.tot_dist.array.sum() == hist.global_hit_count()
assert e.event_error_code_to_int(e.EventErrorCode.QROW_RANGE_ERROR) == 5
assert e.output_error_code_to_int(e.OutputErrorCode.QROW_RANGE_ERROR) == 2
