#include "aurel/codec/flac_residual_decoder.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace aurel::codec {
namespace {
class BitReader {
public:
    explicit BitReader(std::span<const std::uint8_t> data) : data_(data) {}
    bool read(unsigned count, std::uint32_t& value) {
        if (count > 32U || count > remaining()) return false;
        value = 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto byte = data_[bit_pos_ / 8U];
            const unsigned shift = 7U - static_cast<unsigned>(bit_pos_ % 8U);
            value = static_cast<std::uint32_t>((value << 1U) | ((byte >> shift) & 1U));
            ++bit_pos_;
        }
        return true;
    }
    bool read_bit(bool& value) {
        std::uint32_t bit = 0;
        if (!read(1U, bit)) return false;
        value = bit != 0U;
        return true;
    }
private:
    std::size_t remaining() const { return data_.size() * 8U - bit_pos_; }
    std::span<const std::uint8_t> data_;
    std::size_t bit_pos_{};
};

bool decode_rice_value(BitReader& bits, unsigned parameter, std::int64_t& value) {
    std::uint64_t quotient = 0;
    bool bit = false;
    // FLAC residuals are bounded by the frame's sample depth. This guard also
    // prevents malformed unary codes from consuming unbounded CPU time.
    constexpr std::uint64_t max_quotient = (std::uint64_t{1} << 40U) - 1U;
    do {
        if (!bits.read_bit(bit)) return false;
        if (!bit && ++quotient > max_quotient) return false;
    } while (!bit);

    std::uint32_t remainder = 0;
    if (!bits.read(parameter, remainder)) return false;
    if (quotient > (std::numeric_limits<std::uint64_t>::max() >> parameter))
        return false;
    const std::uint64_t folded = (quotient << parameter) | remainder;
    const std::uint64_t magnitude = folded >> 1U;
    if (magnitude > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
        return false;
    value = (folded & 1U) != 0U
        ? -static_cast<std::int64_t>(magnitude) - 1
        : static_cast<std::int64_t>(magnitude);
    return true;
}

bool decode_partition(BitReader& bits, unsigned parameter_bits,
                      std::size_t sample_count, std::vector<std::int64_t>& output) {
    std::uint32_t parameter = 0;
    if (!bits.read(parameter_bits, parameter)) return false;
    const std::uint32_t escape = (std::uint32_t{1} << parameter_bits) - 1U;
    if (parameter == escape) {
        std::uint32_t raw_bits = 0;
        if (!bits.read(5U, raw_bits)) return false;
        if (raw_bits == 0U) {
            output.insert(output.end(), sample_count, 0);
            return true;
        }
        for (std::size_t i = 0; i < sample_count; ++i) {
            std::uint32_t raw = 0;
            if (!bits.read(raw_bits, raw)) return false;
            const std::uint64_t sign = std::uint64_t{1} << (raw_bits - 1U);
            const std::int64_t signed_value = (raw & sign) != 0U
                ? static_cast<std::int64_t>(raw) - static_cast<std::int64_t>(std::uint64_t{1} << raw_bits)
                : static_cast<std::int64_t>(raw);
            output.push_back(signed_value);
        }
        return true;
    }
    for (std::size_t i = 0; i < sample_count; ++i) {
        std::int64_t residual = 0;
        if (!decode_rice_value(bits, parameter, residual)) return false;
        output.push_back(residual);
    }
    return true;
}
}

std::optional<std::vector<std::int64_t>> decode_flac_residuals(
    std::span<const std::uint8_t> bitstream, std::uint32_t block_size,
    std::uint8_t predictor_order) {
    if (block_size == 0U || predictor_order > block_size) return std::nullopt;
    BitReader bits(bitstream);
    std::uint32_t method = 0, partition_order = 0;
    if (!bits.read(2U, method) || !bits.read(4U, partition_order) || method > 1U)
        return std::nullopt;

    const std::uint32_t partitions = std::uint32_t{1} << partition_order;
    if (block_size % partitions != 0U) return std::nullopt;
    const std::uint32_t samples_per_partition = block_size / partitions;
    if (samples_per_partition < predictor_order) return std::nullopt;
    const unsigned parameter_bits = method == 0U ? 4U : 5U;

    std::vector<std::int64_t> residuals;
    residuals.reserve(block_size - predictor_order);
    for (std::uint32_t partition = 0; partition < partitions; ++partition) {
        std::uint32_t count = samples_per_partition;
        if (partition == 0U) count -= predictor_order;
        if (!decode_partition(bits, parameter_bits, count, residuals))
            return std::nullopt;
    }
    return residuals;
}
}
