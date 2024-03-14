#pragma once

#include "ItkChipTraits.hpp"
#include <cstdint>
#include <random>

template<typename T>
class HitMapGenerator : public T {
    using T::nCol;
    using T::nRow;
public:
    explicit HitMapGenerator(HitMap &hitmao, uint32_t seed) : _hitmap(hitmao), seed_(seed) {
        generator_.seed(seed_);
    }

    void set_all(uint8_t value) {
        for (int col = 0; col < nCol; col++) {
            for (int row = 0; row < nRow; row++) {
                _hitmap[col][row] = value;
            }
        }
    }

    void generate(float occupancy) {
        for (int col = 0; col < nCol; col++) {
            for (int row = 0; row < nRow; row++) {
                float hitprob = hitProb_(generator_);
                if (hitprob < occupancy) {
                    _hitmap[col][row] = totProb_(generator_);
                } else _hitmap[col][row]=0;
            }
        }
    }
private:
    uint32_t seed_{};
    HitMap hitMap;
    std::mt19937 generator_{seed_};
    std::uniform_real_distribution<float> hitProb_;
    std::uniform_int_distribution<> totProb_{1, 15};
    HitMap &_hitmap;
};

using ItkHiMaoGenrator = HitMapGenerator<ItkChipTraits>;

