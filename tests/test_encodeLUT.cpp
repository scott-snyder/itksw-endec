#define CATCH_CONFIG_MAIN

#include "BinaryTree.hpp"
#include "ItkpixQCoreEncodingLUT.h"
#include "catch2/catch_test_macros.hpp"

TEST_CASE("Compare to YARR encoding LUT", "[YARR LUT]") {
  using namespace itkpix::codec;
  for (int i = 0; i < (1 << 16); i++) {
    uint32_t hitmap1 = 0;
    uint32_t len1 = BinaryTreeLUT::encode(i, hitmap1);
    uint32_t hitmap2 = ItkpixEncoding::Itkpixv2QCoreEncodingLUT_Tree[i];
    uint32_t len2 = ItkpixEncoding::Itkpixv2QCoreEncodingLUT_Length[i];
    hitmap1 = hitmap1 >> (30 - len1);
    REQUIRE(len1 == len2);
    REQUIRE(hitmap1 == hitmap2);
  }
}
