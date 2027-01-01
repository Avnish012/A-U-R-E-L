#include "aurel/io/file_reader.hpp"
#include <array>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>
#include <vector>

namespace {
using aurel::io::FileReader;
std::uint32_t be32(const std::vector<std::uint8_t>& b, std::size_t p) {
 return (std::uint32_t(b[p])<<24U)|(std::uint32_t(b[p+1])<<16U)|(std::uint32_t(b[p+2])<<8U)|std::uint32_t(b[p+3]);
}
std::uint64_t be64(const std::vector<std::uint8_t>& b, std::size_t p) { return (std::uint64_t(be32(b,p))<<32U)|be32(b,p+4); }
std::string fourcc(const std::vector<std::uint8_t>& b,std::size_t p) {
 return std::string(b.begin()+static_cast<std::ptrdiff_t>(p),b.begin()+static_cast<std::ptrdiff_t>(p+4));
}
bool inspect_mp4(const FileReader& f) {
 if(f.size()<8) return false;
 std::vector<std::uint8_t> first(8); if(!f.read_at(0,first)||fourcc(first,4)!="ftyp") return false;
 std::cout<<"Container: ISO Base Media / MP4\nFile size: "<<f.size()<<" bytes\nTop-level boxes:\n";
 std::uint64_t p=0;
 while(p<=f.size()&&f.size()-p>=8) {
  std::vector<std::uint8_t> h(16); if(!f.read_at(p,std::span<std::uint8_t>(h.data(),8))) break;
  std::uint64_t n=be32(h,0), head=8; const auto type=fourcc(h,4);
  if(n==1) { if(f.size()-p<16||!f.read_at(p,h)){std::cerr<<"Invalid extended box header\n";return true;} n=be64(h,8);head=16; }
  else if(n==0) n=f.size()-p;
  if(n<head||n>f.size()-p){std::cerr<<"Invalid MP4 box size: "<<type<<"\n";return true;}
  std::cout<<"  "<<type<<" ("<<n<<" bytes)\n";
  if(type=="moov"||type=="trak"||type=="mdia"||type=="minf"||type=="stbl"||type=="edts"||type=="dinf") {
   std::uint64_t c=p+head,end=p+n;
   while(c<=end&&end-c>=8) {
    std::vector<std::uint8_t> ch(16);if(!f.read_at(c,std::span<std::uint8_t>(ch.data(),8)))break;
    std::uint64_t cn=be32(ch,0),chd=8;const auto ct=fourcc(ch,4);
    if(cn==1){if(end-c<16||!f.read_at(c,ch))break;cn=be64(ch,8);chd=16;}else if(cn==0)cn=end-c;
    if(cn<chd||cn>end-c){std::cerr<<"  Invalid nested box "<<ct<<"\n";break;}
    std::cout<<"    "<<ct<<" ("<<cn<<" bytes)\n";
    if(ct=="trak"||ct=="mdia"||ct=="minf"||ct=="stbl"||ct=="edts"||ct=="dinf"){
     std::uint64_t g=c+chd,ge=c+cn;
     while(g<=ge&&ge-g>=8){
      std::vector<std::uint8_t> gh(16);if(!f.read_at(g,std::span<std::uint8_t>(gh.data(),8)))break;
      std::uint64_t gn=be32(gh,0),gd=8;const auto gt=fourcc(gh,4);
      if(gn==1){if(ge-g<16||!f.read_at(g,gh))break;gn=be64(gh,8);gd=16;}else if(gn==0)gn=ge-g;
      if(gn<gd||gn>ge-g){std::cerr<<"      Invalid box "<<gt<<"\n";break;}
      std::cout<<"      "<<gt<<" ("<<gn<<" bytes)\n";g+=gn;
     }
    }
    c+=cn;
   }
  }
  p+=n;
 }
 return true;
}
bool vint(const FileReader& f,std::uint64_t& p,std::uint64_t& v,std::size_t& len,bool marker) {
 std::uint8_t b{};if(p>=f.size()||!f.read_at(p,std::span<std::uint8_t>(&b,1))||b==0)return false;
 std::uint8_t mask=0x80;len=1;while((b&mask)==0&&len<=8){mask>>=1U;++len;}if(len>8||len>f.size()-p)return false;
 std::vector<std::uint8_t> a(len);if(!f.read_at(p,a))return false;
 v=marker?a[0]:std::uint64_t(a[0]&static_cast<std::uint8_t>(mask-1U));for(std::size_t i=1;i<len;++i)v=(v<<8U)|a[i];p+=len;return true;
}
bool inspect_mkv(const FileReader& f) {
 if(f.size()<4)return false;std::array<std::uint8_t,4>s{};if(!f.read_at(0,s)||s!=std::array<std::uint8_t,4>{0x1A,0x45,0xDF,0xA3})return false;
 std::cout<<"Container: Matroska / EBML\nFile size: "<<f.size()<<" bytes\n";
 std::uint64_t p=0;
 while(p<f.size()){
  auto start=p;std::uint64_t id=0,n=0;std::size_t il=0,nl=0;
  if(!vint(f,p,id,il,true)||!vint(f,p,n,nl,false)){std::cerr<<"Invalid EBML header at "<<start<<"\n";return true;}
  auto unknown=(std::uint64_t{1}<<(7U*nl))-1U;
  if(n==unknown && id==0x18538067ULL) n=f.size()-p;
  else if(n==unknown){std::cout<<"Element 0x"<<std::hex<<id<<std::dec<<" (unknown size)\n";break;}
  if(n>f.size()-p){std::cerr<<"Invalid EBML element size\n";return true;}
  std::cout<<"Element 0x"<<std::hex<<id<<std::dec<<" ("<<n<<" bytes)\n";
  if(id==0x18538067ULL){
   auto end=p+n;
   while(p<end){
    auto cs=p;std::uint64_t cid=0,cn=0;std::size_t cil=0,cnl=0;
    if(!vint(f,p,cid,cil,true)||!vint(f,p,cn,cnl,false)){std::cerr<<"Invalid Segment child\n";break;}
    auto cu=(std::uint64_t{1}<<(7U*cnl))-1U;if(cn==cu){std::cout<<"  Element 0x"<<std::hex<<cid<<std::dec<<" (unknown size)\n";break;}
    if(cn>end-p){std::cerr<<"  Child exceeds Segment bounds\n";break;}
    std::cout<<"  Element 0x"<<std::hex<<cid<<std::dec<<" ("<<cn<<" bytes)\n";
    if(cid==0x1654AE6BULL){
     const auto tracks_end=p+cn;
     while(p<tracks_end){
      std::uint64_t tid=0,tn=0;std::size_t til=0,tnl=0;
      if(!vint(f,p,tid,til,true)||!vint(f,p,tn,tnl,false)||tn>tracks_end-p)break;
      const auto entry_end=p+tn;std::cout<<"    Element 0x"<<std::hex<<tid<<std::dec<<" ("<<tn<<" bytes)\n";
      if(tid==0xAEULL){
       while(p<entry_end){
        std::uint64_t fid=0,fn=0;std::size_t fil=0,fnl=0;
        if(!vint(f,p,fid,fil,true)||!vint(f,p,fn,fnl,false)||fn>entry_end-p)break;
        std::cout<<"      Track field 0x"<<std::hex<<fid<<std::dec<<" ("<<fn<<" bytes)";
        if(fn>0&&fn<=8&&(fid==0xD7||fid==0x83||fid==0x86||fid==0x22B59C||fid==0x88)){
         std::vector<std::uint8_t> val(static_cast<std::size_t>(fn));if(f.read_at(p,val)){
          std::uint64_t num=0;for(auto x:val)num=(num<<8U)|x;
          if(fid==0x86)std::cout<<" = "<<std::string(val.begin(),val.end());else std::cout<<" = "<<num;
         }
        }
        std::cout<<"\n";p+=fn;
       }
      }
      p=entry_end;
     }
     p=tracks_end;
    } else {
     p+=cn;
    }
    if(p<=cs)break;
   }
   return true;
  }
  p+=n;
 }
 return true;
}
}
int main(int argc,char**argv){
 if(argc!=2){std::cerr<<"Usage: aurel-media-inspect <media-file>\n";return 2;}
 try{FileReader f(argv[1]);if(inspect_mp4(f)||inspect_mkv(f))return 0;std::cerr<<"Unsupported container: MP4 or Matroska expected.\n";return 1;}
 catch(const std::exception&e){std::cerr<<"Media inspection failed: "<<e.what()<<"\n";return 2;}
}
