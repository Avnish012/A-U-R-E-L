#include "aurel/codec/flac_subframe_decoder.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace aurel::codec {
namespace {
class Bits {
public:
    Bits(std::span<const std::uint8_t> bytes, std::size_t start) : bytes_(bytes), pos_(start) {}
    bool read(unsigned n, std::uint32_t& out) {
        if (n > 32U || pos_ > bytes_.size()*8U || n > bytes_.size()*8U-pos_) return false;
        out=0;
        for(unsigned i=0;i<n;++i,++pos_) {
            const auto byte=bytes_[pos_/8U];
            out=(out<<1U)|((byte>>(7U-static_cast<unsigned>(pos_%8U)))&1U);
        }
        return true;
    }
    bool bit(bool& out) { std::uint32_t v=0; if(!read(1U,v)) return false; out=v!=0U; return true; }
    std::size_t position() const { return pos_; }
private:
    std::span<const std::uint8_t> bytes_;
    std::size_t pos_;
};
bool signed_bits(Bits& bits,unsigned width,std::int64_t& value) {
    if(width==0U||width>32U) return false;
    std::uint32_t raw=0; if(!bits.read(width,raw)) return false;
    const std::uint64_t sign=std::uint64_t{1}<<(width-1U);
    value=(raw&sign)!=0U ? static_cast<std::int64_t>(raw)-static_cast<std::int64_t>(std::uint64_t{1}<<width)
                         : static_cast<std::int64_t>(raw);
    return true;
}
bool add_checked(std::int64_t a,std::int64_t b,std::int64_t& out) {
    if((b>0&&a>std::numeric_limits<std::int64_t>::max()-b)||
       (b<0&&a<std::numeric_limits<std::int64_t>::min()-b)) return false;
    out=a+b; return true;
}
bool multiply_checked(std::int64_t a,std::int64_t b,std::int64_t& out) {
    if(a==0||b==0) { out=0; return true; }
    if(a==-1) { if(b==std::numeric_limits<std::int64_t>::min()) return false; out=-b; return true; }
    if(b==-1) { if(a==std::numeric_limits<std::int64_t>::min()) return false; out=-a; return true; }
    if(a>0) {
        if(b>0 ? a>std::numeric_limits<std::int64_t>::max()/b
               : b<std::numeric_limits<std::int64_t>::min()/a) return false;
    } else {
        if(b>0 ? a<std::numeric_limits<std::int64_t>::min()/b
               : a<std::numeric_limits<std::int64_t>::max()/b) return false;
    }
    out=a*b; return true;
}
bool rice_value(Bits& bits,unsigned parameter,std::int64_t& value) {
    std::uint64_t quotient=0; bool one=false;
    do { if(!bits.bit(one)) return false; if(!one&&++quotient>(std::uint64_t{1}<<32U)) return false; } while(!one);
    std::uint32_t remainder=0; if(!bits.read(parameter,remainder)) return false;
    const std::uint64_t folded=(quotient<<parameter)|remainder;
    const std::uint64_t magnitude=folded>>1U;
    if(magnitude>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) return false;
    value=(folded&1U)!=0U ? -static_cast<std::int64_t>(magnitude)-1 : static_cast<std::int64_t>(magnitude);
    return true;
}
bool decode_residuals(Bits& bits,std::uint32_t block,std::uint32_t order,
                      std::vector<std::int64_t>& out) {
    std::uint32_t method=0,partition_order=0;
    if(!bits.read(2U,method)||!bits.read(4U,partition_order)||method>1U) return false;
    const std::uint32_t partitions=1U<<partition_order;
    if(block%partitions!=0U) return false;
    const std::uint32_t per=block/partitions;
    if(per<order) return false;
    const unsigned parameter_bits=method==0U?4U:5U;
    const std::uint32_t escape=(1U<<parameter_bits)-1U;
    for(std::uint32_t p=0;p<partitions;++p) {
        std::uint32_t parameter=0; if(!bits.read(parameter_bits,parameter)) return false;
        const std::uint32_t count=per-(p==0U?order:0U);
        if(parameter==escape) {
            std::uint32_t width=0; if(!bits.read(5U,width)) return false;
            for(std::uint32_t i=0;i<count;++i) {
                std::int64_t v=0;
                if(width!=0U&&!signed_bits(bits,width,v)) return false;
                out.push_back(v);
            }
        } else {
            for(std::uint32_t i=0;i<count;++i) {
                std::int64_t v=0; if(!rice_value(bits,parameter,v)) return false; out.push_back(v);
            }
        }
    }
    return true;
}
bool restore_wasted(std::vector<std::int64_t>& samples,unsigned wasted) {
    if(wasted>=63U) return false;
    const auto factor=std::int64_t{1}<<wasted;
    for(auto& sample:samples) {
        if(sample>std::numeric_limits<std::int64_t>::max()/factor||
           sample<std::numeric_limits<std::int64_t>::min()/factor) return false;
        sample*=factor;
    }
    return true;
}
}
std::optional<FlacSubframeResult> decode_flac_subframe(
    std::span<const std::uint8_t> bytes,std::size_t bit_offset,
    std::uint32_t block_size,std::uint8_t channel_bits) {
    if(block_size==0U||block_size>65535U||channel_bits<1U||channel_bits>32U||
       bytes.size()>std::numeric_limits<std::size_t>::max()/8U||
       bit_offset>bytes.size()*8U) return std::nullopt;
    Bits bits(bytes,bit_offset);
    bool padding=false,wasted_flag=false; std::uint32_t type=0;
    if(!bits.bit(padding)||padding||!bits.read(6U,type)||!bits.bit(wasted_flag)) return std::nullopt;
    unsigned wasted=0;
    if(wasted_flag) {
        bool one=false;
        do {
            if(!bits.bit(one)) return std::nullopt;
            if(!one&&++wasted>channel_bits-1U) return std::nullopt;
        } while(!one);
        ++wasted;
    }
    if(wasted>=channel_bits) return std::nullopt;
    const unsigned depth=channel_bits-wasted;
    std::vector<std::int64_t> samples; samples.reserve(block_size);
    if(type==0U) {
        std::int64_t value=0; if(!signed_bits(bits,depth,value)) return std::nullopt;
        samples.assign(block_size,value);
    } else if(type==1U) {
        for(std::uint32_t i=0;i<block_size;++i) {
            std::int64_t value=0; if(!signed_bits(bits,depth,value)) return std::nullopt;
            samples.push_back(value);
        }
    } else {
        const bool fixed=type>=8U&&type<=12U;
        const bool lpc=type>=32U&&type<=63U;
        if(!fixed&&!lpc) return std::nullopt;
        const std::uint32_t order=fixed?type-8U:(type&31U)+1U;
        if(order>block_size) return std::nullopt;
        for(std::uint32_t i=0;i<order;++i) {
            std::int64_t value=0; if(!signed_bits(bits,depth,value)) return std::nullopt;
            samples.push_back(value);
        }
        std::int64_t lpc_shift=0;
        std::vector<std::int64_t> coefficients;
        if(lpc) {
            std::uint32_t precision=0;
            if(!bits.read(4U,precision)||precision==15U) return std::nullopt;
            ++precision;
            if(!signed_bits(bits,5U,lpc_shift)) return std::nullopt;
            coefficients.reserve(order);
            for(std::uint32_t i=0;i<order;++i) {
                std::int64_t coefficient=0;
                if(!signed_bits(bits,precision,coefficient)) return std::nullopt;
                coefficients.push_back(coefficient);
            }
        }
        std::vector<std::int64_t> residual; residual.reserve(block_size-order);
        if(!decode_residuals(bits,block_size,order,residual)) return std::nullopt;
        for(std::uint32_t i=order;i<block_size;++i) {
            std::int64_t prediction=0;
            if(fixed) {
                const auto s1=samples[i-1U];
                std::int64_t term=0;
                switch(order) {
                case 0: prediction=0; break;
                case 1: prediction=s1; break;
                case 2:
                    if(!multiply_checked(2,s1,term)||!add_checked(term,-samples[i-2U],prediction)) return std::nullopt;
                    break;
                case 3:
                    if(!multiply_checked(3,s1,term)||!add_checked(term,-3*samples[i-2U],prediction)||
                       !add_checked(prediction,samples[i-3U],prediction)) return std::nullopt;
                    break;
                case 4:
                    if(!multiply_checked(4,s1,term)||!add_checked(term,-6*samples[i-2U],prediction)||
                       !add_checked(prediction,4*samples[i-3U],prediction)||
                       !add_checked(prediction,-samples[i-4U],prediction)) return std::nullopt;
                    break;
                default: return std::nullopt;
                }
            } else {
                for(std::uint32_t j=0;j<order;++j) {
                    std::int64_t product=0;
                    if(!multiply_checked(coefficients[j],samples[i-1U-j],product)||
                       !add_checked(prediction,product,prediction)) return std::nullopt;
                }
                if(lpc_shift>0) prediction >>= static_cast<unsigned>(lpc_shift);
                else if(lpc_shift<0) {
                    const unsigned left=static_cast<unsigned>(-lpc_shift);
                    if(left>=63U||!multiply_checked(prediction,std::int64_t{1}<<left,prediction)) return std::nullopt;
                }
            }
            std::int64_t reconstructed=0;
            if(!add_checked(prediction,residual[i-order],reconstructed)) return std::nullopt;
            samples.push_back(reconstructed);
        }
    }
    if(samples.size()!=block_size||!restore_wasted(samples,wasted)) return std::nullopt;
    return FlacSubframeResult{std::move(samples),bits.position()-bit_offset};
}
}
