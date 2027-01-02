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
 Bits pair; pair.put(3U,4U); pair.put(1U,1U); // tag, common_window
 pair.put(0U,1U); pair.put(0U,2U); pair.put(0U,1U); pair.put(4U,6U); pair.put(0U,1U); // long ICS
 pair.put(1U,2U); // explicit ms mask
 for(unsigned i=0;i<4U;++i) pair.put(i%2U,1U);
 const auto pair_result=parse_aac_lc_cpe_header(pair.data());
 if(pair_result.status!=AacChannelElementStatus::success || pair_result.header.element_instance_tag!=3U || !pair_result.header.common_window || pair_result.header.ms_mask_present!=1U || pair_result.header.ms_used_count!=4U || pair_result.header.ms_used[1]!=1U)return 5;
 Bits pair_no_window; pair_no_window.put(7U,4U); pair_no_window.put(0U,1U);
 const auto pair_no_window_result=parse_aac_lc_cpe_header(pair_no_window.data());
 if(pair_no_window_result.status!=AacChannelElementStatus::success || pair_no_window_result.header.common_window)return 6;
 Bits invalid_mask; invalid_mask.put(1U,4U); invalid_mask.put(1U,1U);
 invalid_mask.put(0U,1U); invalid_mask.put(0U,2U); invalid_mask.put(0U,1U); invalid_mask.put(1U,6U); invalid_mask.put(0U,1U); invalid_mask.put(3U,2U);
 if(parse_aac_lc_cpe_header(invalid_mask.data()).status!=AacChannelElementStatus::invalid_ics)return 7;
 const std::vector<std::uint8_t> empty{};
 if(parse_aac_lc_sce_header(empty).status!=AacChannelElementStatus::truncated)return 2;
 Bits short_header; short_header.put(2U,4U); short_header.put(80U,8U); short_header.put(0U,1U); short_header.put(2U,2U);
 if(parse_aac_lc_sce_header(short_header.data()).status!=AacChannelElementStatus::truncated)return 3;
 Bits prediction; prediction.put(1U,4U); prediction.put(80U,8U); prediction.put(0U,1U); prediction.put(0U,2U); prediction.put(0U,1U); prediction.put(12U,6U); prediction.put(1U,1U);
 if(parse_aac_lc_sce_header(prediction.data()).status!=AacChannelElementStatus::unsupported_ics_feature)return 4;
 return 0;
}
