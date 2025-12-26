#pragma once

#include <cassert>
#include <memory>

#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/PrintUtils.hpp"

namespace itksw::pix::endec {

/**
 * @brief A class for distributing event callbacks to multiple callbacks.
 */
class MultiEventCallback : public intf::EventCallback {
 public:
  /**
   * @brief Construct a new MultiEventCallback object
   * @param callbacks The callbacks to distribute events to
   */
  explicit MultiEventCallback(std::vector<std::shared_ptr<intf::EventCallback>> callbacks)
      : callbacks_(std::move(callbacks)) {}

  /**
   * @brief Destroy the MultiEventCallback object
   */
  ~MultiEventCallback() override = default;

  /**
   * @brief Add a callback to the list of callbacks
   * @param callback The callback to add
   */
  void add_callback(const std::shared_ptr<intf::EventCallback>& callback) {
    callbacks_.emplace_back(callback);
  }

  void evt_init(uint8_t tag) override {
    for (auto& callback : callbacks_) {
      callback->evt_init(tag);
    }
  }

  void evt_next(uint8_t tag) override {
    for (auto& callback : callbacks_) {
      callback->evt_next(tag);
    }
  }

  void evt_done() override {
    for (auto& callback : callbacks_) {
      callback->evt_done();
    }
  }

  void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
    for (auto& callback : callbacks_) {
      callback->add_hit(col, row, tot);
    }
  }

  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    for (auto& callback : callbacks_) {
      callback->add_hmap(qcol, qrow, hmap, tots);
    }
  }

  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    for (auto& callback : callbacks_) {
      callback->add_qcore(qcol, qrow, qtot);
    }
  }

  uint8_t on_error(intf::EventError error) override {
    uint8_t result = 0;
    for (auto& callback : callbacks_) {
      result |= callback->on_error(error);
    }
    return result;
  }

 private:
  /**
   * @brief The callbacks to distribute events to
   */
  std::vector<std::shared_ptr<intf::EventCallback>> callbacks_;
};

// TODO: Make like HitVecCallback
/**
 * @brief A callback that writes hits into HitMap(s).
 */
class HitMapCallback : public intf::EventCallback {
 public:
  /**
   * @brief Construct a new HitMapCallback object
   * @param map The HitMap to write hits to
   */
  explicit HitMapCallback(std::vector<HitMap>& maps_out) : maps_out_(maps_out), has_errors_(false) {}

  /**
   * @brief Destroy the HitMapCallback object
   */
  ~HitMapCallback() override = default;

  void evt_init(uint8_t tag) override {
    current_.clear();
  }

  void evt_next(uint8_t tag) override {
    current_.clear();
  }

  void evt_done() override {
    maps_out_.push_back(current_);
  }

  inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
    current_(col, row) = tot;
  }

  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    assert(false);  // Unimplemented
  }

  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    assert(false);  // Unimplemented
  }

  uint8_t on_error(intf::EventError error) override {
    has_errors_ = true;
    std::cerr << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
    return 0;
  }

  bool has_errors() {
    return has_errors_;
  }

 private:
  bool has_errors_;
  std::vector<HitMap>& maps_out_;
  HitMap current_;
};

class HitVecCallback : public intf::EventCallback {
 public:
  explicit HitVecCallback() {}
  ~HitVecCallback() override = default;

  void evt_init(uint8_t tag) override {
    current_.clear();
  }

  void evt_next(uint8_t tag) override {
    current_.clear();
  }

  void evt_done() override {
    vecs_.push_back(current_);
  }

  inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
    current_.set_hit(col, row, tot);
  }

  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    assert(false);  // Unimplemented
  }

  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    assert(false);  // Unimplemented
  }

  uint8_t on_error(intf::EventError error) override {
    errs_.push_back(error);
    return 0;
  }

  void clear() {
    vecs_.clear();
    errs_.clear();
  }

  const std::vector<HitVec>& get_hitvecs() {
    return vecs_;
  }

  const std::vector<intf::EventError>& get_errors() {
    return errs_;
  }

 private:
  std::vector<HitVec> vecs_;
  std::vector<intf::EventError> errs_;
  HitVec current_;
};

/**
 * @brief A callback that prints the events to the console.
 */
class PrintEventCallback : public intf::EventCallback {
 public:
  /**
   * @brief Destroy the PrintEventCallback object
   */
  ~PrintEventCallback() override = default;

  void evt_init(uint8_t tag) override {
    std::cout << "evt_init(" << static_cast<int>(tag) << ")" << std::endl;
  }

  void evt_next(uint8_t tag) override {
    std::cout << "evt_next(" << static_cast<int>(tag) << ")" << std::endl;
  }

  void evt_done() override {
    std::cout << "evt_done()" << std::endl;
  }

  void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
    std::cout << "add_hit(" << col << "," << row << "," << tot << ")" << std::endl;
  }

  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    std::cout << "add_hmap(qcol=" << static_cast<int>(qcol)
              << ",qrow=" << static_cast<int>(qrow)
              << ",hmap=" << HexFmt(hmap, 16)
              << ",tots=" << HexFmt(tots) << ")" << std::endl;
  }

  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    std::cout << "add_qcore(qcol=" << static_cast<int>(qcol)
              << ",qrow=" << static_cast<int>(qrow)
              << ",qtot=" << HexFmt(qtot) << ")" << std::endl;
  }

  uint8_t on_error(intf::EventError error) override {
    std::cout << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
    return 0;
  }
};

}  // namespace itksw::pix::endec
