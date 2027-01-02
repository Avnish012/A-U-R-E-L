#include "aurel/codec/aac_raw_data_block.hpp"
#include <cstdint>
#include <iostream>
#include <vector>
namespace {
class BitWriter {
public:
    void put(std::uint32_t value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) {
            const auto bit = (value >> (width - i - 1U)) & 1U;
            if (bit_count_ % 8U == 0U) bytes_.push_back(0U);
            const auto shift = 7U - static_cast<unsigned>(bit_count_ % 8U);
            bytes_.back() = static_cast<std::uint8_t>(bytes_.back() | (bit << shift));
            ++bit_count_;
        }
    }
    [[nodiscard]] const std::vector<std::uint8_t>& bytes() const noexcept { return bytes_; }
private:
    std::vector<std::uint8_t> bytes_;
    std::size_t bit_count_{};
};
}
int main() {
    using namespace aurel::codec;
    BitWriter data;
    data.put(4U, 3U); data.put(3U, 4U); data.put(0U, 1U); data.put(2U, 8U);
    data.put(0xAAU, 8U); data.put(0x55U, 8U);
    data.put(6U, 3U); data.put(2U, 4U); data.put(0x11U, 8U); data.put(0x22U, 8U);
    data.put(7U, 3U);
    const auto parsed = parse_aac_raw_data_block(data.bytes());
    if (parsed.status != AacRawDataBlockStatus::success || parsed.element_count != 2U ||
        parsed.data_stream_elements != 1U || parsed.fill_elements != 1U) return 1;

    BitWriter unaligned;
    unaligned.put(6U, 3U); unaligned.put(1U, 4U); unaligned.put(0xA5U, 8U);
    unaligned.put(4U, 3U); unaligned.put(1U, 4U); unaligned.put(0U, 1U); unaligned.put(1U, 8U);
    unaligned.put(0x5AU, 8U); unaligned.put(7U, 3U);
    if (parse_aac_raw_data_block(unaligned.bytes()).status != AacRawDataBlockStatus::success) return 6;

    const std::vector<std::uint8_t> unsupported{0x00U}; // ID_SCE
    if (parse_aac_raw_data_block(unsupported).status != AacRawDataBlockStatus::unsupported_element) return 2;
    const std::vector<std::uint8_t> truncated_dse{0x80U}; // ID_DSE, incomplete header
    if (parse_aac_raw_data_block(truncated_dse).status != AacRawDataBlockStatus::truncated) return 3;
    const std::vector<std::uint8_t> no_end{0xDEU}; // ID_FIL with truncated escaped count
    if (parse_aac_raw_data_block(no_end).status != AacRawDataBlockStatus::truncated) return 4;
    const std::vector<std::uint8_t> empty{};
    if (parse_aac_raw_data_block(empty).status != AacRawDataBlockStatus::missing_end) return 5;
    std::cout << "AAC raw data block parser tests passed\\n";
    return 0;
}
