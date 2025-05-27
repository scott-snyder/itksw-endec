#pragma once

#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {

struct QCoreHit {
    inline QCoreHit()
        : qcol(-1), qrow(-1), qtot(QCORE_ZERO_TOT) {}

    inline QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot)
        : qcol(qcol), qrow(qrow), qtot(qtot) {}

    inline  QCoreHit(Hit& hit) {
      int qcol, qrow, qcol_off, qrow_off;
      std::tie(qcol, qrow, qcol_off, qrow_off)
          = global_to_qcore(hit.get_col(), hit.get_row());
      this->qcol = qcol;
      this->qrow = qrow;
      this->qtot = qtot_set_hit(QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
    }

    inline bool contains(uint16_t col, uint16_t row) const {
      int qcol, qrow, qcol_off, qrow_off;
      std::tie(qcol, qrow, qcol_off, qrow_off)
          = global_to_qcore(col, row);
      return qcol == this->qcol && qrow == this->qrow;
    }

    inline bool contains(Hit& hit) const {
      return contains(hit.get_col(), hit.get_row());
    }

    inline bool set_hit(uint16_t col, uint16_t row, uint8_t tot) {
      if (contains(col, row)) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off)
            = global_to_qcore(col, row);
        this->qtot = qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
        return true;
      }
      else {
        return false;
      }
    }

    inline bool set_hit(Hit& hit) {
      return set_hit(hit.get_col(), hit.get_row(), hit.get_tot());
    }

    inline bool operator==(const QCoreHit& other) const {
      return this->qcol == other.qcol
             && this->qrow == other.qrow
             && this->qtot == other.qtot;
    }

    inline void clear() {
      qtot = QCORE_ZERO_TOT;
    }

    inline bool is_empty() const {
      return qtot == QCORE_ZERO_TOT;
    }

    inline uint16_t get_qcol() const {
      return qcol;
    }

    inline uint16_t get_qrow() const {
      return qrow;
    }

    inline uint64_t get_qtot() const {
      return qtot;
    }

    inline void set_qcol(uint16_t qcol) {
      this->qcol = qcol;
    }

    inline void set_qrow(uint16_t qrow) {
      this->qrow = qrow;
    }

    inline void set_qtot(uint64_t qtot) {
      this->qtot = qtot;
    }

    uint16_t qcol{};
    uint16_t qrow{};
    uint64_t qtot{QCORE_ZERO_TOT};
};
static_assert(itk::itkpix::endec::concepts::QCoreHit<QCoreHit>);
}
