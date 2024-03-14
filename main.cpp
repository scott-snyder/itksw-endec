#include "HitMapGenerator.hpp"
#include "Encoder.hpp"
int main() {
    HitMap hitmap{};
    ItkHiMaoGenrator gen(hitmap, 36);
    std::vector<uint64_t> data(1<<20);
    MemWrapper<uint64_t> stream(data.data(), data.size());

    auto nEvents = 0;
    do {
        Encoder<BitStreamMemWrapper> encoder(hitmap,
                                             stream,
                        EncoderOptions{.eventsPerStream=64,
                                       .chipID=2}
                        );
        bool last = true;
        do {
            gen.generate(0.03);
            //gen.set_all(16);
            last = encoder.add_event();
            nEvents++;
        } while (last);
        std::cout<< nEvents << " " << encoder.size() << "\n";
    } while(nEvents<100);
}
