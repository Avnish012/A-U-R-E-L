#include "aurel/codec/pcm_float_decoder.hpp"
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
bool near(float a, float b) { return std::fabs(a - b) < 0.00001F; }
}
int main() {
    using aurel::codec::decode_pcm_float;
    const std::vector<std::uint8_t> f32le{
        0x00,0x00,0x80,0xbf, 0x00,0x00,0x00,0x00,
        0x00,0x00,0x80,0x3f
    };
    auto a = decode_pcm_float(f32le, 1, 32, false);
    if (!a || a->size()!=3 || !near((*a)[0],-1.0F) ||
        !near((*a)[1],0.0F) || !near((*a)[2],1.0F)) {
        std::cerr << "PCM float32 LE failed\n"; return 1;
    }
    const std::vector<std::uint8_t> f32be{
        0xbf,0x80,0x00,0x00, 0x3f,0x80,0x00,0x00
    };
    auto b = decode_pcm_float(f32be, 1, 32, true);
    if (!b || b->size()!=2 || !near((*b)[0],-1.0F) || !near((*b)[1],1.0F)) {
        std::cerr << "PCM float32 BE failed\n"; return 1;
    }
    const std::vector<std::uint8_t> f64le{
        0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0xbf,
        0x00,0x00,0x00,0x00,0x00,0x00,0xf0,0x3f
    };
    auto c = decode_pcm_float(f64le, 1, 64, false);
    if (!c || c->size()!=2 || !near((*c)[0],-1.0F) || !near((*c)[1],1.0F)) {
        std::cerr << "PCM float64 LE failed\n"; return 1;
    }
    const std::vector<std::uint8_t> invalid{0x00,0x00,0xc0,0x7f};
    if (decode_pcm_float(invalid,1,32,false) ||
        decode_pcm_float(f32le,0,32,false) ||
        decode_pcm_float(f32le,1,16,false) ||
        decode_pcm_float(std::vector<std::uint8_t>{0},1,32,false)) {
        std::cerr << "Invalid PCM float input accepted\n"; return 1;
    }
    std::cout << "PCM float decoder tests passed\n";
    return 0;
}
