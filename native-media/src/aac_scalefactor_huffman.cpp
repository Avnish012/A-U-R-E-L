#include "aurel/codec/aac_scalefactor_huffman.hpp"
#include <array>
namespace aurel::codec {
namespace {
struct Entry { std::uint32_t code; std::uint8_t length; std::int8_t delta; };
constexpr std::array<Entry,121> kEntries{{
{0x0,1,0},{0x4,3,-1},{0xA,4,1},{0xB,4,-2},{0xC,4,2},{0x1A,5,-3},{0x1B,5,3},{0x38,6,-4},{0x39,6,4},{0x3A,6,-5},{0x3B,6,5},{0x78,7,6},{0x79,7,-6},{0x7A,7,7},{0xF6,8,-7},{0xF7,8,8},{0xF8,8,-8},{0xF9,8,9},{0xFA,8,-9},{0x1F6,9,10},{0x1F7,9,-10},{0x1F8,9,-11},{0x1F9,9,11},{0x3F4,10,12},{0x3F5,10,-12},{0x3F6,10,13},{0x3F7,10,-13},{0x3F8,10,14},{0x3F9,10,-14},{0x7F4,11,16},{0x7F5,11,15},{0x7F6,11,17},{0x7F7,11,18},{0x7F8,11,-15},{0x7F9,11,-17},{0xFF4,12,-16},{0xFF5,12,19},{0xFF6,12,-18},{0xFF7,12,-19},{0xFF8,12,20},{0xFF9,12,-20},{0x1FF4,13,21},{0x1FF5,13,-21},{0x1FF6,13,22},{0x1FF7,13,-22},{0x1FF8,13,23},{0x3FF2,14,-23},{0x3FF3,14,-25},{0x3FF4,14,25},{0x3FF5,14,-27},{0x3FF6,14,-24},{0x3FF7,14,-26},{0x3FF8,14,24},{0x3FF9,14,-28},{0x7FF4,15,27},{0x7FF5,15,29},{0x7FF6,15,-30},{0x7FF7,15,-29},{0xFFF0,16,26},{0xFFF1,16,-31},{0xFFF2,16,-34},{0xFFF3,16,-33},{0xFFF4,16,-32},{0xFFF5,16,-36},{0xFFF6,16,28},{0x1FFEE,17,-35},{0x1FFEF,17,-38},{0x1FFF0,17,-37},{0x3FFE2,18,30},{0x3FFE3,18,-39},{0x3FFE4,18,-41},{0x3FFE5,18,-57},{0x3FFE6,18,-59},{0x3FFE7,18,-58},{0x3FFE8,18,-60},{0x7FFD2,19,38},{0x7FFD3,19,39},{0x7FFD4,19,40},{0x7FFD5,19,41},{0x7FFD6,19,42},{0x7FFD7,19,57},{0x7FFD8,19,37},{0x7FFD9,19,31},{0x7FFDA,19,32},{0x7FFDB,19,33},{0x7FFDC,19,34},{0x7FFDD,19,35},{0x7FFDE,19,36},{0x7FFDF,19,44},{0x7FFE0,19,51},{0x7FFE1,19,52},{0x7FFE2,19,53},{0x7FFE3,19,54},{0x7FFE4,19,55},{0x7FFE5,19,56},{0x7FFE6,19,50},{0x7FFE7,19,45},{0x7FFE8,19,46},{0x7FFE9,19,47},{0x7FFEA,19,48},{0x7FFEB,19,49},{0x7FFEC,19,58},{0x7FFED,19,-54},{0x7FFEE,19,-52},{0x7FFEF,19,-51},{0x7FFF0,19,-50},{0x7FFF1,19,-55},{0x7FFF2,19,43},{0x7FFF3,19,60},{0x7FFF4,19,59},{0x7FFF5,19,-56},{0x7FFF6,19,-53},{0x7FFF7,19,-45},{0x7FFF8,19,-44},{0x7FFF9,19,-42},{0x7FFFA,19,-40},{0x7FFFB,19,-43},{0x7FFFC,19,-49},{0x7FFFD,19,-48},{0x7FFFE,19,-46},{0x7FFFF,19,-47}
}};
constexpr bool scalefactor_table_is_valid() noexcept {
    std::uint32_t kraft_sum = 0U;
    for (std::size_t i = 0; i < kEntries.size(); ++i) {
        const auto& entry = kEntries[i];
        if (entry.length == 0U || entry.length > 19U ||
            entry.code >= (1U << entry.length) ||
            entry.delta < -60 || entry.delta > 60) return false;
        kraft_sum += 1U << (19U - entry.length);
        for (std::size_t j = i + 1U; j < kEntries.size(); ++j) {
            const auto& other = kEntries[j];
            if (entry.delta == other.delta) return false;
            if (entry.length <= other.length &&
                (other.code >> (other.length - entry.length)) == entry.code) return false;
            if (other.length < entry.length &&
                (entry.code >> (entry.length - other.length)) == other.code) return false;
        }
    }
    return kraft_sum == (1U << 19U);
}
static_assert(scalefactor_table_is_valid(), "AAC scalefactor Huffman table must be complete and prefix-free");

}
AacScalefactorHuffmanResult decode_aac_scalefactor_huffman(AacBitReader& bits) noexcept {
 std::uint32_t code=0U;
 for(std::uint8_t length=1U;length<=19U;++length){
  std::uint32_t bit{};
  if(!bits.read_bits(1U,bit)) return {AacScalefactorHuffmanStatus::truncated,0};
  code=static_cast<std::uint32_t>((code<<1U)|bit);
  for(const auto& entry:kEntries) if(entry.length==length&&entry.code==code)
   return {AacScalefactorHuffmanStatus::success,entry.delta};
 }
 return {AacScalefactorHuffmanStatus::invalid_codeword,0};
}
}
