#include "aurel/codec/flac_stream_info.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    // 48 kHz, stereo, 16-bit, 4096-sample block STREAMINFO.
    const std::vector<std::uint8_t> block{
        0x10,0x00, 0x10,0x00, 0,0,0, 0,0,0,
        0x0B,0xB8,0x89,0x00,0x00,0x00,0x10,0x00,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
    };
    auto s = aurel::codec::parse_flac_stream_info(block);
    if (!s || s->sample_rate != 48000U || s->channels != 2U ||
        s->bits_per_sample != 16U || s->total_samples != 4096U ||
        s->min_block_size != 4096U || s->max_block_size != 4096U) {
        std::cerr << "Raw FLAC STREAMINFO parse failed\n"; return 1;
    }
    std::vector<std::uint8_t> native{'f','L','a','C',0x80,0,0,34};
    native.insert(native.end(), block.begin(), block.end());
    auto n = aurel::codec::parse_flac_stream_info(native);
    if (!n || n->sample_rate != 48000U) {
        std::cerr << "Native FLAC metadata parse failed\n"; return 1;
    }
    std::vector<std::uint8_t> mp4{0,0,0,0,0x80,0,0,34};
    mp4.insert(mp4.end(), block.begin(), block.end());
    auto m = aurel::codec::parse_flac_stream_info(mp4);
    if (!m || m->channels != 2U) {
        std::cerr << "MP4 dfLa parse failed\n"; return 1;
    }
    auto bad = block; bad[10] = 0; bad[11] = 0; bad[12] = 0; bad[13] = 0; bad[14] = 0; bad[15] = 0; bad[16] = 0; bad[17] = 0;
    if (aurel::codec::parse_flac_stream_info(bad)) {
        std::cerr << "Invalid FLAC sample rate accepted\n"; return 1;
    }
    std::cout << "FLAC STREAMINFO tests passed\n";
    return 0;
}
