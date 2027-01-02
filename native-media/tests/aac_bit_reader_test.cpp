#include "aurel/codec/aac_bit_reader.hpp"
#include <array>
#include <cstdint>
#include <iostream>
int main(){
 using aurel::codec::AacBitReader;
 const std::array<std::uint8_t,4> data{0xB2,0x7F,0x80,0x01};
 AacBitReader bits(data);std::uint32_t value{};
 if(!bits.peek_bits(4U,value)||value!=0xBU||bits.bit_position()!=0U)return 1;
 if(!bits.read_bits(4U,value)||value!=0xBU||!bits.read_bits(4U,value)||value!=2U||
    bits.bit_position()!=8U||!bits.byte_aligned())return 2;
 std::int32_t signed_value{};
 if(!bits.read_signed(8U,signed_value)||signed_value!=127)return 3;
 if(!bits.read_signed(8U,signed_value)||signed_value!=-128)return 4;
 if(!bits.skip_bits(3U)||bits.byte_aligned()||!bits.align_to_byte()||!bits.byte_aligned())return 5;
 const auto before=bits.bit_position();
 if(bits.read_bits(32U,value)||bits.bit_position()!=before)return 6;
 if(bits.read_signed(0U,signed_value)||bits.read_signed(33U,signed_value))return 7;
 const std::array<std::uint8_t,4> ones{0xFF,0xFF,0xFF,0xFF};
 AacBitReader full(ones);
 if(!full.read_signed(32U,signed_value)||signed_value!=-1)return 8;
 if(full.read_bits(1U,value)||full.bit_position()!=32U)return 9;
 std::cout<<"AAC bit reader tests passed\n";return 0;
}
