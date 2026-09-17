// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

// The objects in this file wrap HitMap types to be able to use
// run-time polymorphism on types implementing the HitMap concept,
// which would otherwise require compile-time polymorphism/templating
//
// In particular, this is relevant for using either a HitVec or a HitMap (2D)
// as the underlying representation of a HitMap

#include <memory>

#include "itksw/pix/ds/HitVec.hpp"

namespace itksw::pix::ds {

/**
 * @brief Interface for HitMap implementations
 *
 * This interface allows for run-time polymorphism on types implementing the HitMap concept.
 */
class HitMapInterface {
   public:
    virtual ~HitMapInterface() = default;
    virtual void clear() = 0;
    virtual void set_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;
    virtual uint16_t get_hit(uint16_t col, uint16_t row) = 0;
};

/**
 * @brief Adapter for HitMap implementations
 *
 * Adapter needed within the HitMapView, the actual wrapper
 *
 * @tparam T The type of the HitMap implementation
 */
template <typename T>
    requires concepts::HitContainer<T>
class HitMapAdapter : public HitMapInterface {
   public:
    explicit HitMapAdapter(T& ref) : ref_(ref) {
    }

    void clear() override {
        ref_.clear();
    }
    void set_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        ref_.set_hit(col, row, tot);
    }
    uint16_t get_hit(uint16_t col, uint16_t row) override {
        return ref_.get_hit(col, row);
    }

   private:
    T& ref_;
};

/**
 * @brief A view of a HitMap, allowing for run-time polymorphism on HitMap implementations
 *
 * This class allows for using either a HitVec or a HitMap (2D) as the underlying representation of a HitMap.
 */
class HitMapView {
   public:
    template <typename T>
        requires concepts::HitContainer<T>
    explicit HitMapView(T& ref) {
        adapter_ = std::make_unique<HitMapAdapter<T>>(ref);
    }

    void clear() {
        adapter_->clear();
    }
    void set_hit(uint16_t col, uint16_t row, uint16_t tot) {
        adapter_->set_hit(col, row, tot);
    }
    uint16_t get_hit(uint16_t col, uint16_t row) {
        return adapter_->get_hit(col, row);
    }

   private:
    std::unique_ptr<HitMapInterface> adapter_;
};

}  // namespace itksw::pix::ds
