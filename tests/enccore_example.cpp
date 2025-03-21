#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/EncStream.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/Decoder.hpp"
#include "itkpix-endec/HistogramOutput.hpp"
#include "itkpix-endec/MemoryWrapper.hpp"

#include <iostream>
#include <vector>
#include <cassert>

using namespace itksw::itkpix::endec;
using namespace itk::itkpix::endec; // interface

class DummyCallback : public intf::OutputCallback {
  void out_init() {
    printf("> out_init\n");
  }
  void out_done() {
    printf("> out_done\n");
  }
  void out_data(uint64_t data) {
    frames.push_back(data);
    printf("> out_data(0x%016lx)\n", data);
  }
  uint8_t on_error(OutputError error) {
    printf("> on_error\n");
    return 0;
  }

public:

  std::vector<uint64_t> frames;
};

class DummyStreamCallback : public intf::StreamCallback {
  void stream_init() {
    printf("> stream_init\n");
  }
  void stream_done() {
    printf("> stream_done\n");
  }
  void stream_bits(uint64_t data, uint8_t num) {
    printf("> out_data(0x%016lx, %d)\n", data, num);
  }
  uint8_t on_error(OutputError error) {
    printf("> on_error\n");
    return 0;
  }
};

int main() {
  Options opt;
  opt.en_chip_id = false;
  EncoderOptions enc_opt{.rd53b_not_rd53c = false};
  DummyCallback cb;
  EncCore core(opt, cb, enc_opt);

  // encoding event
  core.initialize();
  core.evt_init(172);
  core.add_hit(24, 216, 2);
  core.add_hit(25, 216, 2);
  core.add_hit(27, 216, 11);
  core.add_hit(30, 216, 15);
  core.add_hit(24, 217, 7);
  core.add_hit(25, 217, 10);
  core.add_hit(26, 217, 15);
  core.add_hit(29, 217, 8);
  core.add_hit(31, 217, 0);
  core.evt_done();
  core.finalize();
  
  // Try decode
  auto stream = cb.frames;
  MemWrapper<uint64_t> mem(stream.data(), stream.size());
  HitMap output;
  StreamDecoder<MemWrapper<uint64_t>, HitMap, true> decoder(mem, output, opt);
  decoder.decode();
  std::cout << std::endl;
  std::cout << std::endl;

  return 0;
}

