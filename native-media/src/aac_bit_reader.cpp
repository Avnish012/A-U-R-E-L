#include "aurel/codec/aac_bit_reader.hpp"
#include <limits>
namespace aurel::codec {
AacBitReader::AacBitReader(std::span<const std::uint8_t> bytes) noexcept : bytes_(bytes) {}
std::size_t AacBitReader::bits_remaining() const noexcept {
 if (bytes_.size() > std::numeric_limits<std::size_t>::max() / 8U) return 0U;
 const auto total=bytes_.size()*8U;
 return bit_position_<=total ? total-bit_position_ : 0U;
}
bool AacBitReader::peek_bits(unsigned count,std::uint32_t& value) const noexcept {
 if(count>32U||static_cast<std::size_t>(count)>bits_remaining())return false;
 std::uint32_t result=0U;
 for(unsigned i=0U;i<count;++i){
  const auto bit=bit_position_+static_cast<std::size_t>(i);
  result=static_cast<std::uint32_t>((result<<1U)|
   ((bytes_[bit/8U]>>(7U-static_cast<unsigned>(bit%8U)))&1U));
 }
 value=result;return true;
}
bool AacBitReader::read_bits(unsigned count,std::uint32_t& value) noexcept {
 std::uint32_t result{};if(!peek_bits(count,result))return false;
 bit_position_+=static_cast<std::size_t>(count);value=result;return true;
}
bool AacBitReader::read_signed(unsigned count,std::int32_t& value) noexcept {
 if(count==0U||count>32U)return false;
 std::uint32_t raw{};if(!peek_bits(count,raw))return false;
 const auto sign=std::uint32_t{1}<<(count-1U);
 const std::int64_t signed_value=(raw&sign)!=0U
  ? static_cast<std::int64_t>(raw)-(std::int64_t{1}<<count)
  : static_cast<std::int64_t>(raw);
 bit_position_+=static_cast<std::size_t>(count);
 value=static_cast<std::int32_t>(signed_value);return true;
}
bool AacBitReader::skip_bits(std::size_t count) noexcept {
 if(count>bits_remaining())return false;bit_position_+=count;return true;
}
bool AacBitReader::align_to_byte() noexcept {
 const auto remainder=bit_position_%8U;return remainder==0U||skip_bits(8U-remainder);
}
std::size_t AacBitReader::bit_position() const noexcept{return bit_position_;}
bool AacBitReader::byte_aligned() const noexcept{return bit_position_%8U==0U;}
}
