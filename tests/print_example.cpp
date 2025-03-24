#include <chrono>

#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EventCallbacks.hpp"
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
  HitMapGenerator gen(0.001, 42);
  HitMap hitmap;
  using EncodedStream = std::vector<uint64_t>;
  gen.generate(hitmap);
  EncodedStream stream;
  Encoder encoder(Options{}, EncoderOptions{});
  encoder.set_stream(&stream);
  encoder.initialize();
  encoder.encode(0, hitmap);
  encoder.finalize();

  // for (auto elem : stream) {
  //   printf("%016lx\n", elem);
  // }

  HitMap output;
  HitMapCallback cb(output);
  DecCore dec_core(Options{}, cb, true);
  dec_core.initialize();
  dec_core.decode(stream);
  dec_core.finalize();
  std::cout << "\n";
  return 0;
}

