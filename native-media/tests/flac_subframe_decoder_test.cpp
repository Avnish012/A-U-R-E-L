#include "aurel/codec/flac_subframe_decoder.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
class Writer {
public:
 void put(std::uint32_t v,unsigned n) {
  for(unsigned i=0;i<n;++i) {
   if(bit_count_%8U==0U) data_.push_back(0U);
   const unsigned bit=(v>>(n-i-1U))&1U;
   data_.back()|=static_cast<std::uint8_t>(bit<<(7U-bit_count_%8U));
   ++bit_count_;
  }
 }
 void rice(std::uint32_t folded,unsigned parameter) {
  const std::uint32_t quotient=folded>>parameter;
  for(std::uint32_t i=0;i<quotient;++i) put(0U,1U);
  put(1U,1U);
  if(parameter!=0U) put(folded&((1U<<parameter)-1U),parameter);
 }
 std::vector<std::uint8_t> bytes() const { return data_; }
private:
 std::vector<std::uint8_t> data_; unsigned bit_count_{};
};
}
int main() {
 // Constant subframe: three samples, all -5 in signed 8-bit.
 Writer constant; constant.put(0U,1U); constant.put(0U,6U); constant.put(0U,1U); constant.put(0xFBU,8U);
 auto c=aurel::codec::decode_flac_subframe(constant.bytes(),0U,3U,8U);
 if(!c||c->samples!=std::vector<std::int64_t>{-5,-5,-5}) {
  std::cerr<<"Constant subframe failed\n"; return 1;
 }
 // Verbatim subframe: 1, -1, 5.
 Writer verbatim; verbatim.put(0U,1U); verbatim.put(1U,6U); verbatim.put(0U,1U);
 verbatim.put(1U,8U); verbatim.put(0xFFU,8U); verbatim.put(5U,8U);
 auto v=aurel::codec::decode_flac_subframe(verbatim.bytes(),0U,3U,8U);
 if(!v||v->samples!=std::vector<std::int64_t>{1,-1,5}) {
  std::cerr<<"Verbatim subframe failed\n"; return 1;
 }
 // Fixed predictor order 1: warm-up 2, then two Rice-coded +1 residuals.
 Writer fixed; fixed.put(0U,1U); fixed.put(9U,6U); fixed.put(0U,1U); fixed.put(2U,8U);
 fixed.put(0U,2U); fixed.put(0U,4U); fixed.put(0U,4U); fixed.rice(2U,0U); fixed.rice(2U,0U);
 auto f=aurel::codec::decode_flac_subframe(fixed.bytes(),0U,3U,8U);
 if(!f||f->samples!=std::vector<std::int64_t>{2,3,4}) {
  std::cerr<<"Fixed predictor subframe failed\n"; return 1;
 }
 // LPC order 1: coefficient 1, shift 0, warm-up 2, residual +1.
 Writer lpc; lpc.put(0U,1U); lpc.put(32U,6U); lpc.put(0U,1U); lpc.put(2U,8U);
 lpc.put(1U,4U); lpc.put(0U,5U); lpc.put(1U,2U);
 lpc.put(0U,2U); lpc.put(0U,4U); lpc.put(0U,4U); lpc.rice(2U,0U);
 auto p=aurel::codec::decode_flac_subframe(lpc.bytes(),0U,2U,8U);
 if(!p||p->samples!=std::vector<std::int64_t>{2,3}) {
  std::cerr<<"LPC subframe failed\n"; return 1;
 }
 // A subframe may begin at a non-byte-aligned bit offset.
 Writer offset; offset.put(5U,3U); offset.put(0U,1U); offset.put(0U,6U); offset.put(0U,1U); offset.put(7U,8U);
 auto o=aurel::codec::decode_flac_subframe(offset.bytes(),3U,2U,8U);
 if(!o||o->samples!=std::vector<std::int64_t>{7,7}) {
  std::cerr<<"Bit-offset subframe failed\n"; return 1;
 }
 std::cout<<"FLAC subframe decoder tests passed\n";
 return 0;
}
