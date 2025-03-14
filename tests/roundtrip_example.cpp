#include <chrono>

#include "endec/Decoder.hpp"
#include "endec/Encoder.hpp"
#include "endec/HistogramOutput.hpp"
#include "endec/HitMapGenerator.hpp"
#include "endec/MemoryWrapper.hpp"
#include "endec/Options.hpp"
#include <tuple>
#include <bit>

constexpr size_t N = 10000;
itk::itkpix::endec::HitMapGenerator gen(0.2, 42);
std::vector<itk::itkpix::endec::HitMap> hit_maps(N);
std::vector<itk::itkpix::endec::HitMap> output(N);
using EncodedStream = std::vector<uint64_t>;
std::vector<EncodedStream> streams;

void generate() {
  // generate and encode events
  std::cout << "Generate N = " << N << " events\n";
  auto start = std::chrono::high_resolution_clock::now();
  for (int i = 0; i < N; ++i) {
    gen.generate(hit_maps[i]);
    auto occ = hit_maps[i].occupancy();
    EncodedStream stream;
    itk::itkpix::endec::Encoder encoder(&stream);
    // add additional word to stream
    stream.push_back(0);
    encoder.add_event(i&0xff, hit_maps[i], true);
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
    itk::itkpix::endec::MemWrapper<uint64_t> mem(streams[i].data(), streams[i].size());
    itk::itkpix::endec::StreamDecoder<itk::itkpix::endec::MemWrapper<uint64_t>, itk::itkpix::endec::HitMap> decoder(mem, output[i]);
    decoder.decode();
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
    if (output[i] != hit_maps[i]) {
      std::cout << "Validation failed for hit map #" << i << "\n";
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
