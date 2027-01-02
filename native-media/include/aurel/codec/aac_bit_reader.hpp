#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
namespace aurel::codec {
// Bounded MSB-first reader for AAC raw_data_block syntax parsing.
// Failed reads leave the cursor unchanged.
class AacBitReader {
public:
 explicit AacBitReader(std::span<const std::uint8_t> bytes) noexcept;
 [[nodiscard]] bool read_bits(unsigned count, std::uint32_t& value) noexcept;
 [[nodiscard]] bool peek_bits(unsigned count, std::uint32_t& value) const noexcept;
 [[nodiscard]] bool read_signed(unsigned count, std::int32_t& value) noexcept;
 [[nodiscard]] bool skip_bits(std::size_t count) noexcept;
 [[nodiscard]] bool align_to_byte() noexcept;
 [[nodiscard]] std::size_t bit_position() const noexcept;
 [[nodiscard]] std::size_t bits_remaining() const noexcept;
 [[nodiscard]] bool byte_aligned() const noexcept;
private:
 std::span<const std::uint8_t> bytes_;
 std::size_t bit_position_{};
};
}
