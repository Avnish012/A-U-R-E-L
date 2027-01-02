#include "aurel/codec/aac_channel_element.hpp"
#include <cstdint>
#include <vector>

namespace {
class Bits {
public:
 void put(std::uint32_t value,unsigned width){for(unsigned i=0;i<width;++i){const auto bit=(value>>(width-i-1U))&1U;if(count_%8U==0U)data_.push_back(0U);data_.back()=static_cast<std::uint8_t>(data_.back()|(bit<<(7U-static_cast<unsigned>(count_%8U))));++count_;}}
 const std::vector<std::uint8_t>& data()const{return data_;}
private: std::vector<std::uint8_t> data_; std::size_t count_{};
};
}
int main(){
 using namespace aurel::codec;
 Bits valid; valid.put(9U,4U); valid.put(117U,8U); valid.put(0U,1U); valid.put(0U,2U); valid.put(1U,1U); valid.put(32U,6U); valid.put(0U,1U);
 const auto parsed=parse_aac_lc_sce_header(valid.data());
 if(parsed.status!=AacChannelElementStatus::success || parsed.header.element_instance_tag!=9U || parsed.header.global_gain!=117U || parsed.header.ics_info.max_sfb!=32U || parsed.header.ics_info.window_shape!=1U)return 1;
 const std::vector<std::uint8_t> empty{};
 if(parse_aac_lc_sce_header(empty).status!=AacChannelElementStatus::truncated)return 2;
 Bits short_header; short_header.put(2U,4U); short_header.put(80U,8U); short_header.put(0U,1U); short_header.put(2U,2U);
 if(parse_aac_lc_sce_header(short_header.data()).status!=AacChannelElementStatus::truncated)return 3;
 Bits prediction; prediction.put(1U,4U); prediction.put(80U,8U); prediction.put(0U,1U); prediction.put(0U,2U); prediction.put(0U,1U); prediction.put(12U,6U); prediction.put(1U,1U);
 if(parse_aac_lc_sce_header(prediction.data()).status!=AacChannelElementStatus::unsupported_ics_feature)return 4;
 return 0;
}
