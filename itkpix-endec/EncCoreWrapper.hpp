#pragma once

#include <cstdint>
#include <cassert>

#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

// For use in Orion...
template<typename T>
class EncCoreWrapper : itk::itkpix::endec::intf::OutputCallback {
public:
    using OutputCallback = T;
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    EncCoreWrapper(Options opt, OutputCallback& cb)
        : core_(opt, *this), cb_(cb) {
    }

    ~EncCoreWrapper() = default;

    inline void initialize() {
        core_.initialize();
    }

    inline void finalize() {
        core_.finalize();
    }

    inline void evt_init(uint8_t tag) {
        core_.evt_init(tag);
    }

    inline void evt_next(uint8_t tag) {
        core_.evt_next(tag);
    }

    inline void evt_done() {
        core_.evt_done();
    }

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        core_.add_hit(col, row, tot);
    }

    inline void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
        core_.add_hmap(qcol, qrow, hmap, tots);
    }

    inline void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
        core_.add_qcore(qcol, qrow, qtot);
    }

private:
    void out_init() {
        cb_.out_init();
    }

    void out_done() {
        cb_.out_done();
    }

    void out_data(uint64_t data) {
        cb_.out_data(data);
    }

    uint8_t on_error(OutputError error) {
        return cb_.on_error(error);
    }

    EncCore core_;
    OutputCallback& cb_;
};


}
