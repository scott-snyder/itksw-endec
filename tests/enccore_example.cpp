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
  core.evt_init(0x05);
  core.add_hit(0, 201, 3);
  core.add_hit(1, 201, 6);
  core.add_hit(7, 204, 6);
  core.add_hit(30, 368, 3);
  core.add_hit(31, 368, 8);
  core.add_hit(36, 239, 1);
  core.add_hit(36, 240, 7);
  core.add_hit(59, 339, 7);
  core.add_hit(60, 339, 1);
  core.add_hit(91, 271, 8);
  core.add_hit(100, 330, 1);
  core.add_hit(101, 330, 6);
  core.add_hit(115, 218, 9);
  core.add_hit(121, 4, 2);
  core.add_hit(122, 4, 3);
  core.add_hit(120, 5, 2);
  core.add_hit(121, 5, 5);
  core.add_hit(120, 6, 8);
  core.add_hit(133, 221, 5);
  core.add_hit(134, 221, 2);
  core.add_hit(134, 222, 4);
  core.add_hit(135, 222, 1);
  core.add_hit(141, 75, 8);
  core.add_hit(194, 0, 6);
  core.add_hit(195, 0, 4);
  core.add_hit(259, 290, 5);
  core.add_hit(315, 103, 7);
  core.add_hit(313, 311, 6);
  core.add_hit(312, 312, 4);
  core.add_hit(313, 312, 1);
  core.add_hit(332, 211, 2);
  core.add_hit(332, 212, 6);
  core.add_hit(344, 205, 7);
  core.add_hit(367, 297, 1);
  core.add_hit(368, 297, 8);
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

  std::cout << "REFERENCE:" << std::endl;

  std::vector<uint64_t> reference = {
    0x0282322b3699a0c2,
    0x2b88ce051dca1e53,
    0x48aa5a4e2650e883,
    0x352cb163e6da2500,
    0x05daac8c97aa8446,
    0x71a52e3414a25243,
    0x18029b24348d0b40,
    0x3343936a37568350,
    0x6928b94d64cca9ee,
    0xd28037d28aa00000
  };
  MemWrapper<uint64_t> mem2(reference.data(), reference.size());
  HitMap output2;
  StreamDecoder<MemWrapper<uint64_t>, HitMap, true> decoder2(mem2, output2, opt);
  decoder2.decode();
  std::cout << std::endl;

  assert(reference == cb.frames);

  return 0;
}

