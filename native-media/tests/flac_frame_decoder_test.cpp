#include "aurel/codec/flac_frame_decoder.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
std::uint8_t crc8(const std::vector<std::uint8_t>& b) {
    std::uint8_t crc=0;
    for(auto v:b) { crc^=v; for(int i=0;i<8;++i) crc=(crc&0x80U)?static_cast<std::uint8_t>((crc<<1U)^7U):static_cast<std::uint8_t>(crc<<1U); }
    return crc;
}
std::uint16_t crc16(const std::vector<std::uint8_t>& b) {
    std::uint16_t crc=0;
    for(auto v:b) { crc^=static_cast<std::uint16_t>(std::uint16_t(v)<<8U); for(int i=0;i<8;++i) crc=(crc&0x8000U)?static_cast<std::uint16_t>((crc<<1U)^0x8005U):static_cast<std::uint16_t>(crc<<1U); }
    return crc;
}
void append_crc(std::vector<std::uint8_t>& frame) {
    const auto c=crc16(frame); frame.push_back(static_cast<std::uint8_t>(c>>8U)); frame.push_back(static_cast<std::uint8_t>(c));
}
}
int main() {
    // Fixed-block mono frame: two constant samples with value +5, 44.1 kHz, 8-bit.
    std::vector<std::uint8_t> frame{0xFF,0xF8,0x60,0x00,0x00,0x01,0x00};
    frame.back()=crc8(std::vector<std::uint8_t>(frame.begin(),frame.end()-1));
    frame.push_back(0x00); // constant subframe, no wasted bits
    frame.push_back(0x05);
    append_crc(frame);
    auto decoded=aurel::codec::decode_flac_frame(frame,44100U,1U,8U);
    if(!decoded || decoded->header.block_size!=2U ||
       decoded->interleaved_samples!=std::vector<std::int64_t>{5,5} ||
       decoded->bytes_consumed!=frame.size()) {
        std::cerr<<"Complete FLAC frame decode failed\n"; return 1;
    }
    auto corrupt=frame; corrupt.back()^=1U;
    if(aurel::codec::decode_flac_frame(corrupt,44100U,1U,8U)) {
        std::cerr<<"Invalid frame CRC-16 accepted\n"; return 1;
    }
    auto truncated=frame; truncated.pop_back();
    if(aurel::codec::decode_flac_frame(truncated,44100U,1U,8U)) {
        std::cerr<<"Truncated frame accepted\n"; return 1;
    }
    std::cout<<"FLAC complete frame decoder tests passed\n";
    return 0;
}
