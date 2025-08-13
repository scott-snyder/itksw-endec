#pragma once

#include <cstdlib>

#include "itksw/pix/endec/ChipArray.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief A struct that counts the sum of hits for each Pixel like a histogram.
 */
inline struct HitSum final {
  using sum_t = int;

  // Constructors

  /**
   * @brief Construct a new HitSum object
   */
  HitSum();
  /**
   * @brief Construct a new HitSum object from another
   *
   * @param other The source HitSum
   */
  HitSum(const HitSum& other);
  /**
   * @brief Construct a new HitSum object from another
   *
   * @param other The source HitSum
   */
  HitSum(HitSum&& other) noexcept = default;
  /**
   * @brief Destroy the HitSum object
   */
  ~HitSum() = default;

  // Standard operators

  /**
   * @brief Copy assignment operator
   * @param other The source HitSum
   * @return HitSum&
   */
  HitSum& operator=(const HitSum& other) = default;
  /**
   * @brief Move assignment operator
   * @param other The source HitSum
   * @return HitSum&
   */
  HitSum& operator=(HitSum&& other) noexcept = default;
  /**
   * @brief Check if two HitSum objects are equal
   * @param other The source HitSum
   * @return true if equal, false otherwise
   */
  bool operator==(const HitSum& other) const = default;
  /**
   * @brief Check if two HitSum objects are not equal
   * @param other The source HitSum
   * @return true if not equal, false otherwise
   */
  bool operator!=(const HitSum& other) const = default;

  /**
   * @brief Get the hit sum for a specific pixel
   *
   * @param col The column of the pixel
   * @param row The row of the pixel
   * @return const sum_t& The hit sum for the specified pixel
   */
  const sum_t& operator()(uint16_t col, uint16_t row) const;
  /**
   * @brief Get a reference to the hit sum for a specific pixel
   *
   * @param col The column of the pixel
   * @param row The row of the pixel
   * @return sum_t& A reference to the hit sum for the specified pixel
   */
  sum_t& operator()(uint16_t col, uint16_t row);

  // Interface concept functions

  /**
   * @brief Add a hit to the value of a specific pixel
   * @param col The column of the pixel
   * @param row The row of the pixel
   */
  void add_hit(uint16_t col, uint16_t row);
  /**
   * @brief Add the hits of a quarter core based on a hitmap
   * @param qcol The column of the quarter core
   * @param qrow The row of the quarter core
   * @param hitmap The hitmap to specify which pixels to add
   */
  void add_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap);
  /**
   * @brief Get the sum of hits for a specific pixel
   *
   * @param col The column of the pixel
   * @param row The row of the pixel
   * @return sum_t The sum of hits for the specified pixel
   */
  sum_t get_sum(uint16_t col, uint16_t row);
  /**
   * @brief Clear the HitSum
   */
  void clear();
  /**
   * @brief To be removed in the future...
   *
   * @return uint32_t The status
   */
  static uint32_t get_status();

  /**
   * @brief 2D array storing the sums of hits for each pixel
   */
  ChipArray<sum_t> sums;
};

}  // namespace itksw::itkpix::endec

#include "HitSum.ipp"
