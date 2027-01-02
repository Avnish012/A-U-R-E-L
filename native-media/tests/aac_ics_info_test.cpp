#include "aurel/codec/aac_ics_info.hpp"
#include <cstdint>
#include <vector>

namespace {
class BitWriter {
public:
    void put(std::uint32_t value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) {
            const auto bit = (value >> (width - i - 1U)) & 1U;
            if (bit_count_ % 8U == 0U) bytes_.push_back(0U);
            bytes_.back() = static_cast<std::uint8_t>(bytes_.back() |
                (bit << (7U - static_cast<unsigned>(bit_count_ % 8U))));
            ++bit_count_;
        }
    }
    const std::vector<std::uint8_t>& bytes() const { return bytes_; }
private:
    std::vector<std::uint8_t> bytes_;
    std::size_t bit_count_{};
};
}

int main() {
    using namespace aurel::codec;
    BitWriter long_window;
    long_window.put(0U, 1U); // reserved
    long_window.put(0U, 2U); // ONLY_LONG_SEQUENCE
    long_window.put(1U, 1U); // window shape
    long_window.put(42U, 6U); // max_sfb
    long_window.put(0U, 1U); // no predictor
    AacBitReader long_bits(long_window.bytes());
    const auto long_result = parse_aac_lc_ics_info(long_bits);
    if (long_result.status != AacIcsInfoStatus::success ||
        long_result.info.max_sfb != 42U ||
        long_result.info.window_group_count != 1U ||
        long_result.info.window_shape != 1U) return 1;

    BitWriter short_window;
    short_window.put(0U, 1U);
    short_window.put(2U, 2U); // EIGHT_SHORT_SEQUENCE
    short_window.put(0U, 1U);
    short_window.put(9U, 4U);
    short_window.put(1U, 1U); // merge windows 0-1
    short_window.put(0U, 1U); // new group
    short_window.put(1U, 1U); // merge
    short_window.put(0U, 1U);
    short_window.put(0U, 1U);
    short_window.put(1U, 1U);
    short_window.put(0U, 1U);
    short_window.put(1U, 1U);
    AacBitReader short_bits(short_window.bytes());
    const auto short_result = parse_aac_lc_ics_info(short_bits);
    if (short_result.status != AacIcsInfoStatus::success ||
        short_result.info.max_sfb != 9U ||
        short_result.info.window_group_count != 5U ||
        short_result.info.window_group_lengths[0] != 2U ||
        short_result.info.window_group_lengths[1] != 2U) return 2;

    const std::vector<std::uint8_t> invalid_reserved{0x80U};
    AacBitReader invalid_bits(invalid_reserved);
    if (parse_aac_lc_ics_info(invalid_bits).status !=
        AacIcsInfoStatus::invalid_reserved_bit) return 3;

    const std::vector<std::uint8_t> predictor{0x10U}; // truncated long ICS header
    AacBitReader truncated_bits(std::span<const std::uint8_t>(predictor.data(), 0U));
    if (parse_aac_lc_ics_info(truncated_bits).status != AacIcsInfoStatus::truncated) return 4;

    BitWriter prediction;
    prediction.put(0U, 1U); prediction.put(0U, 2U); prediction.put(0U, 1U);
    prediction.put(1U, 6U); prediction.put(1U, 1U);
    AacBitReader prediction_bits(prediction.bytes());
    if (parse_aac_lc_ics_info(prediction_bits).status !=
        AacIcsInfoStatus::unsupported_prediction) return 5;
    return 0;
}
