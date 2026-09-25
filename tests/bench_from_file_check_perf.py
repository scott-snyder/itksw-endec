#!/usr/bin/env python3
import pandas as pd
import matplotlib.pyplot as pp
import sys
import os
import argparse
import time

parser = argparse.ArgumentParser(
  description='Check that performance figures from bench_from_file_* binaries '
  'do not exceed a given threshold compared to available history. Also plots '
  'said historical data.'
  )
parser.add_argument('-f', '--file', required=True,
  help='historical data file')
parser.add_argument('-t', '--throughput', type=float, required=True,
  help='new throughput measurement in B/s to compare to history')
parser.add_argument('-l', '--latency', type=float, required=True,
  help='new latency measurement in ms/event to compare to history')
parser.add_argument('-c', '--commit', required=True,
  help='commit hash associated with the new performance figures')
parser.add_argument('-s', '--threshold', type=float, required=True,
  help='maximum acceptable performance degradation in %. If the provided '
  'figures are more than this value worse than the history average this '
  'script returns non-zero, new data is not stored in history, and plots are '
  ' not generated.')
args = parser.parse_args()

# Read history from CSV file
data = pd.read_csv(args.file, sep=";",
    names=["timestamp", "commit", "throughput", "latency"])

if data.shape[0] < 2:
  print("no reference data")
  sys.exit()

# Extract latest value
history_average = data["latency"].mean()
latest_value = args.latency
# for latency degradation means latest_value > history_average 
degradation = 100 * (latest_value - history_average) / history_average

print(f"avg [ms/evt] = {history_average:.3f}, latest [ms/evt] = {latest_value:.3f}, degradation [%] = {degradation:.2f}")

if degradation >= args.threshold:
  print("degradation above threshold")
  sys.exit(-1)

# Data is good: store in history
data.loc[data.index.max() + 1] = [
  int(time.time()), args.commit, args.throughput, args.latency
]

# Write data to csv
data.to_csv(args.file, sep=";", header=False)

# Plots
filepath_noext, _ = os.path.splitext(args.file)

# Convert seconds since epoch to python datetime
data.timestamp = pd.to_datetime(data.timestamp, unit='s')

mpl_axes_vsdate = data.plot("timestamp", "latency")
mpl_axes_vsdate.set_title("Event decoding latency as a function of commit timestamp")
mpl_axes_vsdate.set_xlabel("commit timestamp")
mpl_axes_vsdate.set_ylabel("latency [ms]")
mpl_axes_vsdate.get_figure().savefig(f"{filepath_noext}_vs_date.png")

mpl_axes_vscommit = data.plot("commit", "latency")
mpl_axes_vscommit.set_xlabel("commit")
mpl_axes_vscommit.set_ylabel("latency [ms]")
mpl_axes_vscommit.set_title("Event decoding latency as a function of commit hash")
mpl_axes_vscommit.get_figure().savefig(f"{filepath_noext}_vs_commit.png")

sys.exit()
