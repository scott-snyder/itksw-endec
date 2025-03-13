#include <chrono>

#include "Decoder.hpp"
#include "Encoder.hpp"
#include "HistogramOutput.hpp"
#include "HitMapGenerator.hpp"
#include "MemoryWrapper.hpp"
#include "interfaces/HitMap.hpp"
#include "interfaces/Options.hpp"

using namespace itk::itkpix::endec;

int main() {
  HitMapGenerator gen(0.01, 42);
  HitMap hitmap;
  using EncodedStream = std::vector<uint64_t>;
  gen.generate(hitmap);
  EncodedStream stream;
  Encoder encoder(&stream);
  encoder.add_event(0, hitmap, true);
  MemWrapper<uint64_t> mem(stream.data(), stream.size());
  HitMap output;
  StreamDecoder<MemWrapper<uint64_t>, HitMap, true> decoder(mem, output);
  decoder.decode();
  std::cout << "\n";
  return 0;
}

