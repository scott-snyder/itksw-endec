#include "ItkpixQCoreEncodingLUT.h"
#include "BinaryTree.hpp"
#include <iostream>
#include <bitset>


int main() {
  using namespace itkpix::codec;
  for(int i = 0; i < (1<<16); i++) {
    uint32_t hitmap1 = 0;
    uint32_t len1 = BinaryTreeLUT::encode(i , hitmap1);
    uint32_t hitmap2 = ItkpixEncoding::Itkpixv2QCoreEncodingLUT_Tree[i];
    uint32_t len2 = ItkpixEncoding::Itkpixv2QCoreEncodingLUT_Length[i];

    std::cout << i << " " << len1 << " " << len2 << " " << std::bitset<30>(hitmap1) << " " << std::bitset<30>(hitmap2) << "\n";
  }
  return 0;
}