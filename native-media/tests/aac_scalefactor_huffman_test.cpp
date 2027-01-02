#include "aurel/codec/aac_scalefactor_huffman.hpp"
#include <array>
#include <cstdint>
int main(){
 using namespace aurel::codec;
 const std::array<std::uint8_t,1> z{0x00U}; AacBitReader zr(z);
 auto a=decode_aac_scalefactor_huffman(zr);
 if(a.status!=AacScalefactorHuffmanStatus::success||a.delta!=0||zr.bit_position()!=1U)return 1;
 const std::array<std::uint8_t,1> m{0x80U}; AacBitReader mr(m);
 auto b=decode_aac_scalefactor_huffman(mr);
 if(b.status!=AacScalefactorHuffmanStatus::success||b.delta!=-1||mr.bit_position()!=3U)return 2;
 const std::array<std::uint8_t,1> p{0xA0U}; AacBitReader pr(p);
 auto c=decode_aac_scalefactor_huffman(pr);
 if(c.status!=AacScalefactorHuffmanStatus::success||c.delta!=1||pr.bit_position()!=4U)return 3;
 const std::array<std::uint8_t,0> empty{}; AacBitReader tr(empty);
 if(decode_aac_scalefactor_huffman(tr).status!=AacScalefactorHuffmanStatus::truncated)return 4;
 return 0;
}
