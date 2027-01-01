#include "aurel/codec/pcm_s16le_decoder.hpp"
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using aurel::codec::decode_pcm_s16le;
    const std::vector<std::uint8_t> pcm{
        0x00,0x00, 0x00,0x80, 0xff,0x7f, 0x00,0x40
    };
    const auto decoded = decode_pcm_s16le(pcm, 2);
    if (!decoded || decoded->size() != 4 ||
        std::fabs((*decoded)[0]) > 0.000001F ||
        std::fabs((*decoded)[1] + 1.0F) > 0.000001F ||
        std::fabs((*decoded)[2] - (32767.0F / 32768.0F)) > 0.000001F ||
        std::fabs((*decoded)[3] - 0.5F) > 0.000001F) {
        std::cerr << "PCM S16LE conversion test failed\n"; return 1;
    }
    const std::vector<std::uint8_t> misaligned{0x00,0x00,0x01};
    if (decode_pcm_s16le(misaligned, 1) || decode_pcm_s16le(pcm, 0)) {
        std::cerr << "PCM S16LE validation test failed\n"; return 1;
    }
    const std::vector<std::uint8_t> empty;
    const auto silence = decode_pcm_s16le(empty, 2);
    if (!silence || !silence->empty()) {
        std::cerr << "PCM S16LE empty input test failed\n"; return 1;
    }
    std::cout << "PCM S16LE decoder tests passed\n";
    return 0;
}
