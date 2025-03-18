#include "endec/BinaryTree.hpp"

namespace itk::itkpix::endec::codec {

// Definitions of the static members using your constexpr functions:
const BinaryTreeLUT::HitLutType BinaryTreeLUT::hit_lut = []{
  return BinaryTreeLUT::create_hit_lut_();
}();
  
const std::array<uint8_t, (1 << 16)> BinaryTreeLUT::hit_lut_length = []{
  return BinaryTreeLUT::create_hit_lut_length_();
}();

const BinaryTreeLUT::LUT1_type BinaryTreeLUT::lut_top = BinaryTreeLUT::create_lut_top_();
const BinaryTreeLUT::LUT2_type BinaryTreeLUT::lut_bottom = BinaryTreeLUT::create_lut_bottom_();
const BinaryTreeLUT::LUT_ENCODE_type BinaryTreeLUT::lut_encode = BinaryTreeLUT::create_lut_encode_();

}  // namespace itkpix::codec