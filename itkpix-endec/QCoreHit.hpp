#pragma once

#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {
    struct QCoreHit {
        QCoreHit();
        ~QCoreHit() noexcept = default;
        QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot);
        explicit QCoreHit(Hit& hit); // create from single hit

        bool contains(uint16_t col, uint16_t row);
        bool contains(Hit& hit);
        // returns false if hit outside of qcol/qrow
        bool set_hit(uint16_t col, uint16_t row, uint8_t tot);
        bool set_hit(Hit& hit);

        bool operator==(const QCoreHit& other) const;

        void clear();
        bool is_empty() const;
        uint16_t get_qcol() const;
        uint16_t get_qrow() const;
        uint64_t get_qtot() const;
        void set_qcol(uint16_t qcol);
        void set_qrow(uint16_t qrow);
        void set_qtot(uint64_t qtot);

        uint16_t qcol{};
        uint16_t qrow{};
        uint64_t qtot{QCORE_ZERO_TOT};
    };
}
