#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static std::uint64_t read_be(const std::vector<unsigned char>& b, std::size_t p, std::size_t n) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < n; ++i) v = (v << 8U) | b[p + i];
    return v;
}

static bool inspect_mp4(const std::vector<unsigned char>& b) {
    if (b.size() < 8 || std::string(b.begin() + 4, b.begin() + 8) != "ftyp") return false;
    std::cout << "Container: ISO Base Media / MP4\nTop-level boxes:\n";
    std::size_t p = 0;
    while (p + 8 <= b.size()) {
        std::uint64_t size = read_be(b, p, 4);
        const std::string type(b.begin() + static_cast<std::ptrdiff_t>(p + 4),
                               b.begin() + static_cast<std::ptrdiff_t>(p + 8));
        std::size_t header = 8;
        if (size == 1) {
            if (p + 16 > b.size()) { std::cerr << "Invalid extended box header\n"; return true; }
            size = read_be(b, p + 8, 8);
            header = 16;
        } else if (size == 0) {
            size = static_cast<std::uint64_t>(b.size() - p);
        }
        if (size < header || size > static_cast<std::uint64_t>(b.size() - p)) {
            std::cerr << "Invalid box size for " << type << "\n";
            return true;
        }
        std::cout << "  " << type << " (" << size << " bytes)\n";
        p += static_cast<std::size_t>(size);
    }
    if (p != b.size()) std::cout << "  Note: " << (b.size() - p) << " trailing byte(s)\n";
    return true;
}

static bool read_ebml_vint(const std::vector<unsigned char>& b, std::size_t& p,
                           std::uint64_t& value, std::size_t& length, bool keep_marker) {
    if (p >= b.size() || b[p] == 0) return false;
    unsigned char mask = 0x80;
    length = 1;
    while ((b[p] & mask) == 0 && length <= 8) { mask >>= 1U; ++length; }
    if (length > 8 || p + length > b.size()) return false;
    value = keep_marker ? b[p] : static_cast<std::uint64_t>(b[p] & static_cast<unsigned char>(mask - 1U));
    for (std::size_t i = 1; i < length; ++i) value = (value << 8U) | b[p + i];
    p += length;
    return true;
}

static bool inspect_mkv(const std::vector<unsigned char>& b) {
    static constexpr unsigned char signature[] = {0x1A, 0x45, 0xDF, 0xA3};
    if (b.size() < 4) return false;
    for (std::size_t i = 0; i < 4; ++i) if (b[i] != signature[i]) return false;
    std::cout << "Container: Matroska / WebM (EBML)\nTop-level elements:\n";
    std::size_t p = 0;
    while (p < b.size()) {
        const std::size_t start = p;
        std::uint64_t id = 0, size = 0;
        std::size_t id_len = 0, size_len = 0;
        if (!read_ebml_vint(b, p, id, id_len, true) ||
            !read_ebml_vint(b, p, size, size_len, false)) {
            std::cerr << "Invalid EBML element header at byte " << start << "\n";
            return true;
        }
        const std::uint64_t unknown = (std::uint64_t{1} << (7U * size_len)) - 1U;
        if (size == unknown) {
            std::cout << "  Element 0x" << std::hex << id << std::dec << " (unknown size)\n";
            break;
        }
        if (size > static_cast<std::uint64_t>(b.size() - p)) {
            std::cerr << "Invalid EBML element size at byte " << start << "\n";
            return true;
        }
        std::cout << "  Element 0x" << std::hex << id << std::dec << " (" << size << " bytes)\n";
        p += static_cast<std::size_t>(size);
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: aurel-media-inspect <media-file>\n";
        return 2;
    }
    const fs::path file(argv[1]);
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec || size > static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
        std::cerr << "Cannot read file or file is too large for this build.\n";
        return 2;
    }
    std::ifstream input(file, std::ios::binary);
    if (!input) { std::cerr << "Cannot open media file.\n"; return 2; }
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    if (!bytes.empty() && !input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
        std::cerr << "Failed to read media file.\n";
        return 2;
    }
    if (inspect_mp4(bytes) || inspect_mkv(bytes)) return 0;
    std::cerr << "Unsupported container: this prototype recognizes MP4 and Matroska signatures only.\n";
    return 1;
}
