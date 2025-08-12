// Data Formats for ITkPix
// as taken from https://gitlab.cern.ch/orion/interfaces/itk-daq

/*!
 * @file enccore.hpp
 * @brief Templates for ITkPix Encoder Core.
 */
#pragma once

#include <functional>

#include "options.hpp"
#include "outcallback.hpp"

namespace itksw::pix::endec {

namespace intf {

class EncCore {
public:
  /// @brief Destructor.
  virtual ~EncCore() = default;

  /// @brief Initialise encoder core.
  virtual void initialize() = 0;

  /// @brief Finalise encoder core.
  virtual void finalize() = 0;

  /// @brief Init a new event.
  /// @param tag - trigger tag
  virtual void evt_init(uint8_t tag) = 0;

  /// @brief Complete the event and start the next one.
  /// @param tag - trigger tag
  virtual void evt_next(uint8_t tag) = 0;

  /// @brief Done event.
  virtual void evt_done() = 0;

  /// @brief Add hit.
  /// @param col - column
  /// @param row - row
  /// @param tot - tot
  virtual void add_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;

  /// @brief Add hitmap: hitmap is decoded, tots are not decoded.
  /// @param qcol - hitmap column
  /// @param qrow - hitmap row
  /// @param hmap - decoded 16 bit hitmap
  /// @param tots - undecoded ToT bits
  virtual void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) = 0;

  /// @brief Add qcore: tots are decoded to 64 bit qtot, no-hit marked as 0xF.
  /// @param qcol - hitmap column
  /// @param qrow - hitmap row
  /// @param qtot - decoded 16x4 bits of ToT according to hitmap, no-hit marked as 0xF
  virtual void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) = 0;

};

} // intf


namespace concepts {

template<typename T>
concept EncCore =
  std::constructible_from<T, intf::Options, typename T::OutputCallback&> and // (opt, cb_out)
  std::destructible<T> and
  requires(T self) {
    { self.initialize() } -> std::same_as<void>;
    { self.finalize() } -> std::same_as<void>;
  } and
  requires(T self, uint8_t tag) {
    { self.evt_init(tag) } -> std::same_as<void>;
  } and
  requires(T self) {
    { self.evt_done() } -> std::same_as<void>;
  } and
  requires(T self, uint16_t col, uint16_t row, uint16_t tot) {
    { self.add_hit(col, row, tot) } -> std::same_as<void>;
  } and
  requires(T self, uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    { self.add_hmap(qcol, qrow, hmap, tots) } -> std::same_as<void>;
  } and
  requires(T self, uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    { self.add_qcore(qcol, qrow, qtot) } -> std::same_as<void>;
  };

} // concepts


namespace factory {

  /// @struct EncCore
  /// @brief Constructor for EncCore.
  struct EncCore {
  
    /// @brief Constructor.
    /// @param opt - options for encoder
    /// @param cb_out - reference to output callback
    /// @result - pointer to EncCore
    inline auto operator()(intf::Options opt, intf::OutputCallback& cb_out) { return func(opt, cb_out); }
  
    /// @brief Create EncCore maker.
    /// @tparam Implementation of EncCore ubterface.
    template<typename T>
    static inline EncCore make() {
      EncCore maker;
      maker.func = [](intf::Options opt, intf::OutputCallback& cb_out) -> auto { return new T(opt, cb_out); };
      return maker;
    }
  
    std::function<intf::EncCore* (intf::Options opt, intf::OutputCallback& cb_out)> func;
  };
  
} // factory
  

namespace wrap {

template<typename T>
class EncCore : public intf::EncCore {
public:
  using OutputCallback = T::OutputCallback;

  EncCore(intf::Options opt, OutputCallback& cb_out) : impl(opt, cb_out) {}

  void initialize() override { impl.initialize(); }
  void finalize() override { impl.finalize(); }
  void evt_init(uint8_t tag) override { impl.evt_init(tag); }
  void evt_next(uint8_t tag) override { impl.evt_next(tag); }
  void evt_done() override { impl.evt_done(); }
  void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
    impl.add_hit(col, row, tot);
  }
  void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    impl.add_hmap(qcol, qrow, hmap, tots);
  }
  void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    impl.add_qcore(qcol, qrow, qtot);
  }

  T impl;
};

} // wrap


} // itksw::pix::encoder
