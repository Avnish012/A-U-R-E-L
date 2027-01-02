#include "aurel/codec/pcm_integer_decoder.hpp"
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
bool near(float a,float b){return std::fabs(a-b)<0.00001F;}
}
int main(){
 using aurel::codec::decode_pcm_integer;
 const std::vector<std::uint8_t> s8{0x80,0x00,0x7f};
 auto a=decode_pcm_integer(s8,1,8,false);
 if(!a||a->size()!=3||!near((*a)[0],-1.0F)||!near((*a)[1],0.0F)||!near((*a)[2],127.0F/128.0F)){std::cerr<<"PCM S8 failed\n";return 1;}
 const std::vector<std::uint8_t> s16le{0x00,0x80,0xff,0x7f};
 auto b=decode_pcm_integer(s16le,1,16,false);
 if(!b||b->size()!=2||!near((*b)[0],-1.0F)||!near((*b)[1],32767.0F/32768.0F)){std::cerr<<"PCM S16LE failed\n";return 1;}
 const std::vector<std::uint8_t> s16be{0x80,0x00,0x7f,0xff};
 auto c=decode_pcm_integer(s16be,1,16,true);
 if(!c||c->size()!=2||!near((*c)[0],-1.0F)||!near((*c)[1],32767.0F/32768.0F)){std::cerr<<"PCM S16BE failed\n";return 1;}
 const std::vector<std::uint8_t> s24le{0x00,0x00,0x80,0xff,0xff,0x7f};
 auto d=decode_pcm_integer(s24le,1,24,false);
 if(!d||d->size()!=2||!near((*d)[0],-1.0F)||!near((*d)[1],8388607.0F/8388608.0F)){std::cerr<<"PCM S24LE failed\n";return 1;}
 const std::vector<std::uint8_t> s24be{0x80,0x00,0x00,0x7f,0xff,0xff};
 auto e=decode_pcm_integer(s24be,1,24,true);
 if(!e||e->size()!=2||!near((*e)[0],-1.0F)||!near((*e)[1],8388607.0F/8388608.0F)){std::cerr<<"PCM S24BE failed\n";return 1;}
 const std::vector<std::uint8_t> s32le{0x00,0x00,0x00,0x80,0xff,0xff,0xff,0x7f};
 auto f=decode_pcm_integer(s32le,1,32,false);
 if(!f||f->size()!=2||!near((*f)[0],-1.0F)||!near((*f)[1],2147483647.0F/2147483648.0F)){std::cerr<<"PCM S32LE failed\n";return 1;}
 if(decode_pcm_integer(s16le,0,16,false)||decode_pcm_integer(s16le,1,20,false)||decode_pcm_integer(std::vector<std::uint8_t>{0},1,16,false)){std::cerr<<"PCM invalid input accepted\n";return 1;}
 std::cout<<"PCM integer decoder tests passed\n";return 0;
}
