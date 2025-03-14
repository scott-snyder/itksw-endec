#include <chrono>

#include "endec/Decoder.hpp"
#include "endec/Encoder.hpp"
#include "endec/HistogramOutput.hpp"
#include "endec/HitMapGenerator.hpp"
#include "endec/MemoryWrapper.hpp"
#include "endec/HitMap.hpp"
#include "endec/Options.hpp"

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

