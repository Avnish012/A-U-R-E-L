#include "aurel/codec/flac_frame_header.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    // Fixed-block frame, block-size code 6 (16 samples), 44.1 kHz,
    // stereo, 16-bit. CRC-8 byte is calculated by the fixture builder below.
    std::vector<std::uint8_t> h{0xFF,0xF8,0x69,0x08,0x00,0x0F,0x00};
    std::uint8_t crc = 0;
    for (std::size_t i = 0; i + 1U < h.size(); ++i) {
        crc ^= h[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x80U) ? static_cast<std::uint8_t>((crc << 1U) ^ 0x07U)
                                : static_cast<std::uint8_t>(crc << 1U);
    }
    h.back() = crc;
    auto parsed = aurel::codec::parse_flac_frame_header(h);
    if (!parsed || parsed->block_size != 16U || parsed->sample_rate != 44100U ||
        parsed->channels != 2U || parsed->bits_per_sample != 16U ||
        parsed->header_size != h.size()) {
        std::cerr << "Valid FLAC frame header rejected\n"; return 1;
    }
    auto corrupt = h; corrupt.back() ^= 1U;
    if (aurel::codec::parse_flac_frame_header(corrupt)) {
        std::cerr << "Bad FLAC header CRC accepted\n"; return 1;
    }
    if (aurel::codec::parse_flac_frame_header(std::span<const std::uint8_t>(h.data(), 5U))) {
        std::cerr << "Truncated FLAC frame header accepted\n"; return 1;
    }
    std::cout << "FLAC frame header tests passed\n";
    return 0;
}
