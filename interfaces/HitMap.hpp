#pragma once
#include <cstdlib>
#include <iostream>
#include <vector>
#include "interfaces/ItkChip.hpp"
#include "interfaces//Hit.hpp"
namespace itk::data {
namespace detail {
using ItkChip = itkpix::frontend::ItkChip;
/**
 * @class HitMap
 * @brief A class template for holdinga 2D hit map.
 *
 * This class provides a 2-dimensional hit map
 *
 * @tparam Cols Number of columns in the hit map.
 * @tparam Rows Number of rows in the hit map.
 * @tparam DataType Type of the data stored for each hit.
 */
template <size_t Cols = ItkChip::nCol,
    size_t Rows = ItkChip::nRow, typename DataType = uint16_t>
class HitMap {
class Event;
 public:
  HitMap() = default;
  ~HitMap() = default;
  /**
   * @brief Constructs a HitMap instance from Event.
   *
   * This constructor initializes a HitMap from an itk::data::Event object
   * by iterating over its hits and adding them to the HitMap.
   *
   * @param event An itk::data::Event object containing hit data.
   */
  explicit HitMap(const Event &event) {
    for (auto const &e : event.hits) this->add_hit(e.col, e.row, e.tot);
  }
  HitMap(const HitMap &other) : data_(other.data_) {}

  HitMap(HitMap &&other) noexcept : data_(std::move(other.data_)) {}

  HitMap &operator=(const HitMap &other) {
    if (this != &other) {
      data_ = other.data_;
    }
    return *this;
  }

  HitMap &operator=(HitMap &&other) noexcept {
    if (this != &other) {
      data_ = std::move(other.data_);
    }
    return *this;
  }

  const DataType &operator()(size_t col, size_t row) const { return data_[row * Cols + col]; };

  DataType &operator()(size_t col, size_t row) { return data_[row * Cols + col]; };

  bool operator==(const HitMap &other) const { return data_ == other.data_; }
  bool operator!=(const HitMap &other) const { return !(*this == other); }

  void add_hit(Hit hit) { this->operator()(hit.col, hit.row) = hit.tot; }
  void add_hits(Hit *data, size_t n) {
    for(int i = 0;i<n;i++) {
      this->operator()(data[i].col, data[i].row) = data[i].tot;
    }
  }
  void start_event(uint16_t  tag) {}
  void end_event() {}
  void fill_all(DataType value) { std::fill(data_.begin(), data_.end(), value); }
  void clear() { fill_all(DataType(0)); }
  size_t hits() {
    size_t counts = 0;
    for(const auto &d: data_) if(d>0) counts++;
    return counts;
  }
  double occupancy() {
    return (hits()*100) / static_cast<double>(data_.size());
  }

 private:
  std::vector<DataType> data_{std::vector<DataType>(Rows * Cols, 0)};
};
using HitMapQcore = HitMap<ItkChip::nCCol, ItkChip::nQRow, uint64_t>;

}  // namespace detail
using HitMap = detail::HitMap<>;
using HitMapQcore = detail::HitMapQcore;
}  // namespace itk::utils
