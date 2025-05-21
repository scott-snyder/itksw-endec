#pragma once

// The objects in this file wrap HitMap types to be able to use
// run-time polymorphism on types implementing the HitMap concept,
// which would otherwise require compile-time polymorphism/templating
//
// In particular, this is relevant for using either a HitVec or a HitMap (2D)
// as the underlying representation of a HitMap

#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/HitVec.hpp"

#include <memory>

namespace itksw::itkpix::endec {

class HitMapInterface {
public:
  virtual ~HitMapInterface() = default;
  virtual void clear() = 0;
  virtual void set_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;
  virtual uint16_t get_hit(uint16_t col, uint16_t row) = 0;
};

// Adapter needed within the HitMapView, the actual wrapper
template <typename T>
requires itk::itkpix::endec::concepts::HitMap<T, HitVec, std::vector<QCoreHit>>
class HitMapAdapter : public HitMapInterface {
public:
  explicit HitMapAdapter(T& ref) : ref_(ref) {}

  void clear() override
    { ref_.clear(); }
  void set_hit(uint16_t col, uint16_t row, uint16_t tot) override
    { ref_.set_hit(col, row, tot); }
  uint16_t get_hit(uint16_t col, uint16_t row) override
    { return ref_.get_hit(col, row); }
private:
  T& ref_;
};

class HitMapView {
public:
  template <typename T>
  requires itk::itkpix::endec::concepts::HitMap<T, HitVec, std::vector<QCoreHit>>
  explicit HitMapView(T& ref) {
    adapter_ = std::make_unique<HitMapAdapter<T>>(ref);
  }

  void clear()
    { adapter_->clear(); }
  void set_hit(uint16_t col, uint16_t row, uint16_t tot)
    { adapter_->set_hit(col, row, tot); };
  uint16_t get_hit(uint16_t col, uint16_t row)
    { return adapter_->get_hit(col, row); };
private:
  std::unique_ptr<HitMapInterface> adapter_;
};

}
