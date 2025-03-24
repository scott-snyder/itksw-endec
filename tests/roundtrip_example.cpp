#include <chrono>

#include "itkpix-endec/Decoder.hpp"
#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/Encoder.hpp"
#include "itkpix-endec/HistogramOutput.hpp"
#include "itkpix-endec/HitMapGenerator.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
#include "itkpix-endec/MemoryWrapper.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/data_utils.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include <tuple>
#include <bit>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

constexpr size_t N = 1000;
HitMapGenerator gen(0.2, 42);
std::vector<HitMap> hit_maps(N);
std::vector<HitMap> output(N);
using EncodedStream = std::vector<uint64_t>;
std::vector<EncodedStream> streams;

Options opt;

void generate() {
  // generate and encode events
  std::cout << "Generate N = " << N << " events\n";
  auto start = std::chrono::high_resolution_clock::now();
  for (int i = 0; i < N; ++i) {
    gen.generate(hit_maps[i]);
    auto occ = hit_maps[i].occupancy();
    EncodedStream stream;
    Encoder encoder(opt, EncoderOptions{});
    encoder.set_stream(&stream);
    encoder.initialize();
    encoder.encode(0xff, hit_maps[i]);
    encoder.finalize();
    // add additional word to stream
    // stream.push_back(0);
    streams.emplace_back(stream);
  }
  auto end = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double, std::milli> duration = end - start;
  std::cout << "Generation time: " << duration.count() << " ms\n";
}
void decode() {
  std::cout << "Decode N = " << N << " events\n";
  auto start =
      std::chrono::high_resolution_clock::now();
  for (int i = 0; i < N; ++i) {
    HitMapCallback cb(output[i]);
    DecCore dec_core(opt, cb);
    dec_core.initialize();
    dec_core.decode(streams[i]);
    dec_core.finalize();
  }
  auto end = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double, std::milli> duration = end - start;
  std::cout << "Decode time: " << duration.count() << " ms\n";
  double n_bits = 0;
  for (int i = 0; i < N; ++i) {
    //std::cout << streams[i].size() << "\n";
    n_bits += streams[i].size() * 64;
  }
  std::cout << "Number of bits: " << n_bits << std::endl;
  std::cout << "Decode throughput: " << n_bits/(duration.count()) / 1'000'000 << " Gbps\n";
}

bool validate() {
   std::cout << "Validate N = " << N << " events\n";
  auto start = std::chrono::high_resolution_clock::now();
  bool success = true;
  for (int i = 0; i < N; ++i) {
    // for (int col = 0; col < ItkChip::nCol; col ++) {
    //   for (int row = 0; row < ItkChip::nRow; row ++) {
    //     if (output[i](col, row) != hit_maps[i](col, row)) {
    //       std::cout << "Failing pixel (" << col << "," << row << "), exp="
    //         << hit_maps[i](col, row) << " got=" << output[i](col, row) << std::endl;
    //     }
    //   }
    // }
    if (output[i] != hit_maps[i]) {
      // save_hitmap_calls(hit_maps[i], "failed.txt");
      std::cout << "Validation failed for hit map #" << i << "\n";
      return false;
      success = false;
    }
  }
  auto end = std::chrono::high_resolution_clock::now();
  auto duration = end - start;
  std::cout << "Validation time: " << duration.count() << " ms\n";
  return success;
}

int main() {
 generate();
 decode();
 bool success = validate();
 return success ? 0 : 255;
}
