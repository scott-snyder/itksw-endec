#include <chrono>

#include "endec/Decoder.hpp"
#include "endec/Encoder.hpp"
#include "endec/EncoderOptions.hpp"
#include "endec/HistogramOutput.hpp"
#include "endec/HitMapGenerator.hpp"
#include "endec/MemoryWrapper.hpp"
#include "endec/HitMap.hpp"
#include "interface/options.hpp"

using namespace itk::itkpix::endec::codec;

int main() {
  HitMapGenerator gen(0.01, 42);
  HitMap hitmap;
  using EncodedStream = std::vector<uint64_t>;
  gen.generate(hitmap);
  EncodedStream stream;
  Encoder encoder(itk::itkpix::endec::Options{}, EncoderOptions{});
  encoder.set_stream(&stream);
  encoder.initialize();
  encoder.encode(0, hitmap);
  encoder.finalize();
  MemWrapper<uint64_t> mem(stream.data(), stream.size());
  HitMap output;
  StreamDecoder<MemWrapper<uint64_t>, HitMap, true> decoder(mem, output);
  decoder.decode();
  std::cout << "\n";
  return 0;
}

