#include "itkpix-endec/Encoder.hpp"

#include <iostream>

namespace itksw::itkpix::endec {

Encoder::Encoder(Options opt, EncoderOptions enc_opt)
    : core_(opt, *this, enc_opt)
    , stream_(nullptr) {}

void Encoder::initialize() {
    core_.initialize();
}

void Encoder::finalize() {
    core_.finalize();
}

void Encoder::encode(uint8_t tag, const HitMap &hmap) {
    core_.evt_init(tag);
    // for (int col = 0; col < ItkChip::nCol; col ++) {
    //     for (int row = 0; row < ItkChip::nRow; row ++) {
    //         if (hmap(col, row) != ZERO_TOT) {
    //             core_.add_hit(col, row, hmap(col, row));
    //         }
    //     }
    // }
    for (int qcol = 0; qcol < ItkChip::nCCol; qcol ++) {
        for (int qrow = 0; qrow < ItkChip::nQRow; qrow ++) {
            for (int qcol_off = 0; qcol_off < ItkChip::nColInCCol; qcol_off ++) {
                for (int qrow_off = 0; qrow_off < ItkChip::nRowInQRow; qrow_off ++) {
                    int col, row;
                    std::tie(col, row) = qcore_to_global(qcol, qrow, qcol_off, qrow_off);
                    if (hmap(col, row) != ZERO_TOT) {
                        core_.add_hit(col, row, hmap(col, row));
                    }
                }
            }
        }
    }
    core_.evt_done();
}

void Encoder::encode(uint8_t tag, const std::vector<Hit> &hvec) {
    core_.evt_init(tag);
    std::vector<Hit> sorted_hvec = hvec;
    std::sort(sorted_hvec.begin(), sorted_hvec.end(), [](Hit &a, Hit &b) {
        return a.get_row() < b.get_row();
    });
    for (auto hit : sorted_hvec) {
        core_.add_hit(hit.get_col(), hit.get_row(), hit.get_tot());
    }
    core_.evt_done();
}

// virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

void Encoder::set_stream(std::vector<uint64_t>* stream) {
    stream_ = stream;
}

std::vector<uint64_t>* Encoder::get_stream() {
    return stream_;
}

// Implement output callback interface

void Encoder::out_init() {

}

void Encoder::out_done() {

}

void Encoder::out_data(uint64_t data) {
    if (stream_) {
        // std::cout << "DATA> " << data << std::endl;
        stream_->push_back(data);
    }
}

uint8_t Encoder::on_error(OutputError error) {
    return 0;
}

} 