#pragma once

#include <cstdint>

namespace itk::itkpix::endec {
    struct QCoreHit {
        QCoreHit() = default;
        ~QCoreHit() noexcept = default;
        QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot);

        bool operator==(const QCoreHit& other) const;

        void clear();
        uint16_t get_qcol();
        uint16_t get_qrow();
        uint64_t get_qtot();
        void set_qcol(uint16_t qcol);
        void set_qrow(uint16_t qrow);
        void set_qtot(uint64_t qtot);

        uint16_t qcol{};
        uint16_t qrow{};
        uint64_t qtot{};
    };
}