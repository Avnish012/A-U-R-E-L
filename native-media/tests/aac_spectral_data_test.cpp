#include "aurel/codec/aac_spectral_data.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
namespace { int fail(int n) { std::fprintf(stderr,"AAC spectral data test failed at check %d\n",n); return n; } }
int main() {
    using namespace aurel::codec;
    const std::array<std::uint16_t,2> long_offsets{0U,4U};
    AacIcsInfo long_ics{};
    long_ics.window_sequence=0U;
    long_ics.max_sfb=1U;
    long_ics.window_group_count=1U;
    long_ics.window_group_lengths={1U,0U,0U,0U,0U,0U,0U,0U};
    AacSectionData long_sections{};
    long_sections.window_group_count=1U;
    long_sections.max_sfb=1U;
    long_sections.codebooks[0][0]=1U;
    const std::array<std::uint8_t,1> zero{0U};
    AacBitReader long_reader(zero);
    const auto decoded=decode_aac_lc_spectral_data(long_reader,long_ics,long_sections,long_offsets);
    if(decoded.status!=AacSpectralDataStatus::success ||
       decoded.data.coefficients[0]!=0 || decoded.data.coefficients[3]!=0 ||
       long_reader.bit_position()!=1U) return fail(1);

    AacIcsInfo short_ics{};
    short_ics.window_sequence=2U;
    short_ics.max_sfb=1U;
    short_ics.window_group_count=1U;
    short_ics.window_group_lengths={8U,0U,0U,0U,0U,0U,0U,0U};
    AacSectionData short_sections{};
    short_sections.window_group_count=1U;
    short_sections.max_sfb=1U;
    short_sections.codebooks[0][0]=1U;
    AacBitReader short_reader(zero);
    const auto short_decoded=decode_aac_lc_spectral_data(short_reader,short_ics,short_sections,long_offsets);
    if(short_decoded.status!=AacSpectralDataStatus::success ||
       short_reader.bit_position()!=8U ||
       short_decoded.data.coefficients[0]!=0 ||
       short_decoded.data.coefficients[128]!=0 ||
       short_decoded.data.coefficients[7U*128U+3U]!=0) return fail(2);

    const std::array<std::uint8_t,0> empty{};
    AacBitReader truncated_reader(empty);
    const auto truncated=decode_aac_lc_spectral_data(truncated_reader,long_ics,long_sections,long_offsets);
    if(truncated.status!=AacSpectralDataStatus::truncated ||
       truncated_reader.bit_position()!=0U) return fail(3);

    const std::array<std::uint16_t,2> invalid_offsets{0U,3U};
    AacBitReader invalid_reader(zero);
    if(decode_aac_lc_spectral_data(invalid_reader,long_ics,long_sections,invalid_offsets).status!=
       AacSpectralDataStatus::invalid_layout || invalid_reader.bit_position()!=0U) return fail(4);

    long_sections.codebooks[0][0]=12U;
    AacBitReader reserved_reader(zero);
    if(decode_aac_lc_spectral_data(reserved_reader,long_ics,long_sections,long_offsets).status!=
       AacSpectralDataStatus::invalid_codebook || reserved_reader.bit_position()!=0U) return fail(5);

    return 0;
}
