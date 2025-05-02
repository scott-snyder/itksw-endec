#pragma once

#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {
    // Like QCoreHit, but can also hold 0xf ToT as hit
    struct QCoreHitInclusive {
        QCoreHitInclusive();
        ~QCoreHitInclusive() noexcept = default;
        QCoreHitInclusive(uint16_t qcol, uint16_t qrow, uint64_t qtot);
        QCoreHitInclusive(uint16_t qcol, uint16_t qrow, uint64_t qtot, uint16_t hitmap);
        explicit QCoreHitInclusive(Hit& hit); // create from single hit

        bool contains(uint16_t col, uint16_t row) const;
        bool contains(Hit& hit) const;
        // returns false if hit outside of qcol/qrow
        bool set_hit(uint16_t col, uint16_t row, uint8_t tot);
        bool set_hit(Hit& hit);
        bool clear_hit(uint16_t col, uint16_t row);
        bool clear_hit(Hit& hit);

        uint8_t get_tot(uint16_t qcol_off, uint16_t qrow_off) const;
        bool has_hit(uint16_t qcol_off, uint16_t qrow_off) const;

        bool operator==(const QCoreHitInclusive& other) const;

        void clear();
        bool is_empty() const;
        uint16_t get_qcol() const;
        uint16_t get_qrow() const;
        uint64_t get_qtot() const;
        uint16_t get_hitmap() const;
        void set_qcol(uint16_t qcol);
        void set_qrow(uint16_t qrow);
        void set_qtot(uint64_t qtot);
        void set_hitmap(uint16_t hitmap);

        uint16_t qcol{};
        uint16_t qrow{};
        uint64_t qtot{QCORE_ZERO_TOT};
        uint16_t hitmap{};
    };
}
