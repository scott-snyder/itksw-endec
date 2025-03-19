#include <chrono>

#include "itkpix-endec/Decoder.hpp"
#include "itkpix-endec/Encoder.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/HistogramOutput.hpp"
#include "itkpix-endec/HitMapGenerator.hpp"
#include "itkpix-endec/MemoryWrapper.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/interface/endec.hpp"

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

int main() {
  HitMapGenerator gen(0.01, 42);
  HitMap hitmap;
  using EncodedStream = std::vector<uint64_t>;
  gen.generate(hitmap);
  EncodedStream stream;
  Encoder encoder(Options{}, EncoderOptions{});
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

