#include "aurel/codec/flac_residual_decoder.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
class BitWriter {
public:
    void put(std::uint32_t value, unsigned count) {
        for (unsigned i = 0; i < count; ++i) {
            const unsigned shift = count - i - 1U;
            if (bits_ % 8U == 0U) bytes_.push_back(0U);
            if (((value >> shift) & 1U) != 0U)
                bytes_.back() |= static_cast<std::uint8_t>(1U << (7U - bits_ % 8U));
            ++bits_;
        }
    }
    void rice(std::uint32_t folded, unsigned parameter) {
        const std::uint32_t quotient = folded >> parameter;
        for (std::uint32_t i = 0; i < quotient; ++i) put(0U, 1U);
        put(1U, 1U);
        put(folded & ((1U << parameter) - 1U), parameter);
    }
    std::vector<std::uint8_t> bytes() const { return bytes_; }
private:
    std::vector<std::uint8_t> bytes_;
    unsigned bits_{};
};
}

int main() {
    // Rice-4, one partition, k=2; folded values decode to -2, -1, 0, +1.
    BitWriter rice;
    rice.put(0U, 2U); rice.put(0U, 4U); rice.put(2U, 4U);
    rice.rice(3U, 2U); rice.rice(1U, 2U);
    rice.rice(0U, 2U); rice.rice(2U, 2U);
    const auto decoded = aurel::codec::decode_flac_residuals(rice.bytes(), 4U, 0U);
    if (!decoded || *decoded != std::vector<std::int64_t>{-2,-1,0,1}) {
        std::cerr << "Rice residual decoding failed\n"; return 1;
    }

    // Escape coding with signed 4-bit values: -3, 0, +5.
    BitWriter escape;
    escape.put(0U, 2U); escape.put(0U, 4U); escape.put(15U, 4U);
    escape.put(4U, 5U); escape.put(13U, 4U); escape.put(0U, 4U); escape.put(5U, 4U);
    const auto raw = aurel::codec::decode_flac_residuals(escape.bytes(), 3U, 0U);
    if (!raw || *raw != std::vector<std::int64_t>{-3,0,5}) {
        std::cerr << "Rice escape decoding failed\n"; return 1;
    }

    BitWriter invalid;
    invalid.put(2U, 2U); invalid.put(0U, 4U);
    if (aurel::codec::decode_flac_residuals(invalid.bytes(), 4U, 0U)) {
        std::cerr << "Reserved residual method accepted\n"; return 1;
    }
    if (aurel::codec::decode_flac_residuals(rice.bytes(), 4U, 5U)) {
        std::cerr << "Invalid predictor order accepted\n"; return 1;
    }
    std::cout << "FLAC residual decoder tests passed\n";
    return 0;
}
