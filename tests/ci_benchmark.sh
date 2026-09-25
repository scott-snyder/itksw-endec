#!/usr/bin/env bash

CI_COMMIT_SHORT_SHA=$1
TDAQ_VERSION=$2
BUILD_DIR=$3
PERF_FILE_DECCORE=$4
PERF_FILE_DECODERV2=$5

if [ x"$CI_COMMIT_SHORT_SHA" = x ]; then
  echo "error: missing CI_COMMIT_SHORT_SHA"
  exit 1
fi
if [ x"$TDAQ_VERSION" = x ]; then
  echo "error: missing TDAQ_VERSION"
  exit 1
fi
if [ x"$BUILD_DIR" = x ]; then
  echo "error: missing BUILD_DIR"
  exit 1
fi
if [ x"$PERF_FILE_DECCORE" = x ]; then
  echo "error: missing PERF_FILE_DECCORE"
  exit 1
fi
if [ x"$PERF_FILE_DECODERV2" = x ]; then
  echo "error: missing PERF_FILE_DECODERV2"
  exit 1
fi

echo "CI_COMMIT_SHORT_SHA: $CI_COMMIT_SHORT_SHA"
echo "TDAQ_VERSION: $TDAQ_VERSION"
echo "BUILD_DIR: $BUILD_DIR"
echo "PERF_FILE_DECCORE: $PERF_FILE_DECCORE"
echo "PERF_FILE_DECODERV2: $PERF_FILE_DECODERV2"

source /cvmfs/atlas.cern.ch/repo/sw/tdaq/tools/cmake_tdaq/bin/cm_setup.sh $TDAQ_VERSION
rm -rf $BUILD_DIR
cmake -S . -B $BUILD_DIR
cmake --build $BUILD_DIR -j

THROUGHPUT_LATENCY_DECCORE=`$BUILD_DIR/bench_from_file_deccore ./tests/ttbar_event.txt \
  | awk 'BEGIN{tput=0;lat=0} /throughput/{tput=$2} /latency/{lat=$2} END{printf "%s;%s\n", tput, lat}'`
if [ $? -ne 0 -o "$THROUGHPUT_LATENCY_DECCORE" = "0;0" ]; then
  echo "deccore failed: $THROUGHPUT_LATENCY_DECCORE"
  exit 1
fi
THROUGHPUT_DECCORE=`echo $THROUGHPUT_LATENCY_DECCORE | sed 's/;.*//'`
LATENCY_DECCORE=`echo $THROUGHPUT_LATENCY_DECCORE | sed 's/.*;//'`

THROUGHPUT_LATENCY_DECODERV2=`$BUILD_DIR/bench_from_file_decoderv2 ./tests/ttbar_event.txt \
  | awk 'BEGIN{tput=0;lat=0} /throughput/{tput=$2} /latency/{lat=$2} END{printf "%s;%s\n", tput, lat}'`
if [ $? -ne 0 -o "$THROUGHPUT_LATENCY_DECODERV2" = "0;0" ]; then
  echo "decoderv2 failed: $THROUGHPUT_LATENCY_DECODERV2"
  exit 1
fi
THROUGHPUT_DECODERV2=`echo $THROUGHPUT_LATENCY_DECODERV2 | sed 's/;.*//'`
LATENCY_DECODERV2=`echo $THROUGHPUT_LATENCY_DECODERV2 | sed 's/.*;//'`

echo "DecCore   throughput [B/s]: $THROUGHPUT_DECCORE ; latency [ms/event]: $LATENCY_DECCORE"
echo "DecoderV2 throughput [B/s]: $THROUGHPUT_DECODERV2 ; latency [ms/event]: $LATENCY_DECODERV2"

# We allow the throughput to differ by 1 % with respect to the average of the
# history we have. The script also generates plots to visualize the evolution.
# If performance is within acceptable deviation it is stored in history.
echo "DecCore:"
./tests/bench_from_file_check_perf.py --file $PERF_FILE_DECCORE \
  --throughput $THROUGHPUT_DECCORE \
  --latency $LATENCY_DECCORE \
  --commit $CI_COMMIT_SHORT_SHA \
  -s 1 \
  || exit 1
echo "DecocderV2:"
./tests/bench_from_file_check_perf.py --file $PERF_FILE_DECODERV2 \
  --throughput $THROUGHPUT_DECODERV2 \
  --latency $LATENCY_DECODERV2 \
  --commit $CI_COMMIT_SHORT_SHA \
  -s 1 \
  || exit 1
