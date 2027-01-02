#include "aurel/codec/aac_raw_data_block.hpp"
#include <cstdint>
#include <iostream>
#include <vector>
namespace {
void put(std::vector<std::uint8_t>& out, std::uint32_t value, unsigned width) {
    for (unsigned i=0;i<width;++i) {
        const auto bit=(value>>(width-i-1U))&1U;
        const auto pos=out.size()*8U;
        if (pos%8U==0U) out.push_back(0U);
        out.back()=static_cast<std::uint8_t>(out.back()|(bit<<(7U-static_cast<unsigned>(pos%8U))));
    }
}
}
int main() {
    using namespace aurel::codec;
    std::vector<std::uint8_t> data;
    put(data,4U,3U); put(data,3U,4U); put(data,0U,1U); put(data,2U,8U);
    put(data,0xAAU,8U); put(data,0x55U,8U);
    put(data,6U,3U); put(data,2U,4U); put(data,0x11U,8U); put(data,0x22U,8U);
    put(data,7U,3U);
    const auto parsed=parse_aac_raw_data_block(data);
    if(parsed.status!=AacRawDataBlockStatus::success||parsed.element_count!=2U||
       parsed.data_stream_elements!=1U||parsed.fill_elements!=1U)return 1;

    std::vector<std::uint8_t> unaligned;\n    put(unaligned,6U,3U); put(unaligned,1U,4U); put(unaligned,0xA5U,8U);\n    put(unaligned,4U,3U); put(unaligned,1U,4U); put(unaligned,0U,1U); put(unaligned,1U,8U);\n    put(unaligned,0x5AU,8U); put(unaligned,7U,3U);\n    if(parse_aac_raw_data_block(unaligned).status!=AacRawDataBlockStatus::success)return 6;\n\n    const std::vector<std::uint8_t> unsupported{0x00U}; // ID_SCE
    if(parse_aac_raw_data_block(unsupported).status!=AacRawDataBlockStatus::unsupported_element)return 2;
    const std::vector<std::uint8_t> truncated_dse{0x80U}; // ID_DSE, incomplete header
    if(parse_aac_raw_data_block(truncated_dse).status!=AacRawDataBlockStatus::truncated)return 3;
    const std::vector<std::uint8_t> no_end{0xDEU}; // ID_FIL with truncated escaped count
    if(parse_aac_raw_data_block(no_end).status!=AacRawDataBlockStatus::truncated)return 4;
    const std::vector<std::uint8_t> empty{};
    if(parse_aac_raw_data_block(empty).status!=AacRawDataBlockStatus::missing_end)return 5;
    std::cout<<"AAC raw data block parser tests passed\n";
    return 0;
}
