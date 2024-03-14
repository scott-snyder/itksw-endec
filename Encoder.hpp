#pragma once

#include <vector>
#include <iostream>
#include <random>
#include "ItkChipTraits.hpp"
#include "hitmap.hpp"
#include "bitstream.hpp"

struct EncoderOptions {
    uint32_t eventsPerStream{2};
    int chipID{0};
    bool compressesHitMap{true};
    bool dropToT{false};
    uint32_t version{2};
};

template<typename Writer = BitStreamArrayWriter,
        typename ChipTraits = ItkChipTraits>
class Encoder : public ChipTraits {
public:
    Encoder(HitMap const &hitmap, Writer::buffer_type &data,
            EncoderOptions options = EncoderOptions{}) :
            _hitmap(hitmap),
            _writer(data, options.chipID>0 ? 3 : 1),
            _opts{options} {}

    bool add_event(bool last = false) {
        if (currEvent == 0) {
            _writer.write(currStream, 8);
            currStream++;
        } else {
            // add internal tag
            uint16_t tag = currEvent | (0xf << 8);
            _writer.write(tag, 11);
        }
        encode_event(_hitmap);
        currEvent++;
        if (currEvent == _opts.eventsPerStream || last) {
            if(_opts.chipID>0)
                _writer.setHeaders(_opts.chipID);
            currEvent = 0;
            return false;
        }
        return true;
    }
    std::size_t size() const {
        return _writer.index();
    }

private:
    void encode_event(HitMap const &hitmap) {
        auto hitInQCore = [&](const uint CCol, const uint QRow) -> bool {
            uint col = CCol * ChipTraits::nColInCCol;
            uint row = QRow * ChipTraits::nRowInQRow;

            for (uint pixRow = row; pixRow < row + ChipTraits::nRowInQRow; pixRow++) {
                for (uint pixCol = col; pixCol < col + ChipTraits::nColInCCol; pixCol++) {
                    if (hitmap[pixCol][pixRow]) return true;
                }
            }

            return false;
        };

        auto encode_qcore = [&](const uint nCCol, const uint nQRow) {
            uint col = nCCol * ChipTraits::nColInCCol;
            uint row = nQRow * ChipTraits::nRowInQRow;
            int hits{};
            uint16_t lutIndex = 0x0000;
            std::array<uint8_t, 16> tots{};
            int i = 0;
            for (uint pixRow = row; pixRow < row + ChipTraits::nRowInQRow; pixRow++) {
                for (uint pixCol = col; pixCol < col + ChipTraits::nColInCCol; pixCol++) {
                    if (hitmap[pixCol][pixRow]) {
                        lutIndex |= 0x1 << i;
                        tots[hits++] = (hitmap[pixCol][pixRow] - 1);
                    }
                    i++;
                }
            }
            if(_opts.compressesHitMap) {
                uint32_t encoded;
                auto len = HitMapLUT::encode(lutIndex, encoded);
                _writer.write(encoded, len);
            } else {
                _writer.write(lutIndex, 16);
            }
            if (_opts.dropToT) return;
            for (i =0 ;i< hits;i++) {
                _writer.write(tots[i],4);
            }
        };
        auto hitQCores = std::array<std::array<bool, ChipTraits::nQRow>, ChipTraits::nCCol>{false};
        auto lastQRow = std::array<uint, ChipTraits::nCol>{0};
        for (uint cCol = 0; cCol < ChipTraits::nCCol; cCol++) {
            for (uint qRow = 0; qRow < ChipTraits::nQRow; qRow++) {
                hitQCores[cCol][qRow] = hitInQCore(cCol, qRow);
                if (hitQCores[cCol][qRow]) lastQRow[cCol] = qRow + 1;
            }
        }

        for (uint CCol = 0; CCol < ChipTraits::nCCol; CCol++) {
            if (lastQRow[CCol] == 0) continue;
            _writer.write(CCol + 1, 6);
            int previousQRow = -99999;
            for (uint QRow  = 0; QRow < ChipTraits::nQRow; QRow++) {
                if (!hitQCores[CCol][QRow]) continue;
                QRow + 1 == lastQRow[CCol] ? _writer.write(0x1, 1) : _writer.write(0x0, 1);
                if (QRow == previousQRow + 1) {
                    _writer.write(0x1, 1);
                } else {
                    _writer.write(0x0, 1);
                    _writer.write(QRow, 8);
                };
                encode_qcore(CCol, QRow);
                previousQRow = QRow;
            }
        }
    }

    Writer _writer;
    HitMap const &_hitmap;
    uint32_t currEvent{};
    uint32_t currStream{};
    EncoderOptions _opts{};
};