#include "aurel/container/inspector.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
void vint_size(std::vector<std::uint8_t>& out,std::size_t n){
 if(n<127){out.push_back(static_cast<std::uint8_t>(0x80U|n));return;}
 throw std::runtime_error("test element too large");
}
void ebml(std::vector<std::uint8_t>& out,std::initializer_list<std::uint8_t> id,const std::vector<std::uint8_t>& data){
 out.insert(out.end(),id.begin(),id.end());vint_size(out,data.size());out.insert(out.end(),data.begin(),data.end());
}
std::vector<std::uint8_t> mp4box(const std::string& type,const std::vector<std::uint8_t>& data){
 std::vector<std::uint8_t> out;const auto n=static_cast<std::uint32_t>(data.size()+8);
 out.push_back(static_cast<std::uint8_t>(n>>24U));out.push_back(static_cast<std::uint8_t>(n>>16U));out.push_back(static_cast<std::uint8_t>(n>>8U));out.push_back(static_cast<std::uint8_t>(n));
 out.insert(out.end(),type.begin(),type.end());out.insert(out.end(),data.begin(),data.end());return out;
}
std::vector<std::uint8_t> join(std::initializer_list<std::vector<std::uint8_t>> chunks){
 std::vector<std::uint8_t> out;for(const auto& c:chunks)out.insert(out.end(),c.begin(),c.end());return out;
}
bool write_file(const std::filesystem::path& p,const std::vector<std::uint8_t>& data){
 std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));return f.good();
}
}
int main(){
 int failed=0;const auto dir=std::filesystem::temp_directory_path();
 const auto mkv_path=dir/"aurel-track-parser-test.mkv";
 const auto mp4_path=dir/"aurel-track-parser-test.mp4";
 try{
  // A small Matroska Segment containing one AAC audio TrackEntry.
  std::vector<std::uint8_t> entry;
  ebml(entry,{0xD7},{0x01}); // TrackNumber
  ebml(entry,{0x83},{0x02}); // TrackType: audio
  ebml(entry,{0x86},{'A','_','A','A','C'}); // CodecID
  ebml(entry,{0x63,0xA2},{0x12,0x10}); // AAC-LC 44.1 kHz stereo AudioSpecificConfig
  ebml(entry,{0x22,0xB5,0x9D},{'e','n','g'}); // LanguageIETF
  std::vector<std::uint8_t> audio;ebml(audio,{0x9F},{0x02}); // Channels
  ebml(audio,{0xB5},{0x46,0x6A,0x60,0x00}); // 15000.0 Hz float32
  ebml(entry,{0xE1},audio);
  std::vector<std::uint8_t> video_entry;
  ebml(video_entry,{0xD7},{0x02}); // TrackNumber
  ebml(video_entry,{0x83},{0x01}); // TrackType: video
  ebml(video_entry,{0x86},{'V','_','M','P','E','G','4','/','I','S','O','/','A','V','C'});
  std::vector<std::uint8_t> video;ebml(video,{0xB0},{0x07,0x80});ebml(video,{0xBA},{0x04,0x38});
  ebml(video_entry,{0xE0},video);
  std::vector<std::uint8_t> tracks;ebml(tracks,{0xAE},entry);ebml(tracks,{0xAE},video_entry);
  std::vector<std::uint8_t> info;
  ebml(info,{0x2A,0xD7,0xB1},{0x0F,0x42,0x40}); // TimecodeScale: 1 ms
  ebml(info,{0x44,0x89},{0x47,0xEA,0x60,0x00}); // Duration: 120000 ticks
  std::vector<std::uint8_t> segment;
  ebml(segment,{0x15,0x49,0xA9,0x66},info);
  ebml(segment,{0x16,0x54,0xAE,0x6B},tracks);
  std::vector<std::uint8_t> mkv{0x1A,0x45,0xDF,0xA3,0x80};
  // Unknown-size Segment is valid Matroska; children extend to end of file.
  mkv.insert(mkv.end(),{0x18,0x53,0x80,0x67,0xFF});
  mkv.insert(mkv.end(),segment.begin(),segment.end());
  if(!write_file(mkv_path,mkv))++failed;
  else{
   aurel::io::FileReader f(mkv_path);const auto m=aurel::container::inspect_media(f);
   if(!m||m->tracks.size()!=2){std::cerr<<"MKV track count/container mismatch\\n";++failed;}
   else {const auto& x=m->tracks[0];const auto& y=m->tracks[1];
    if(x.kind!=aurel::container::TrackKind::audio||x.codec!="A_AAC"||x.number!=1||x.channels!=2||x.language!="eng"||x.sample_rate<44099.0||x.sample_rate>44101.0||x.codec_profile!="AAC-LC"||x.codec_private_data!=std::vector<std::uint8_t>{0x12,0x10}||
       y.kind!=aurel::container::TrackKind::video||y.codec!="V_MPEG4/ISO/AVC"||y.number!=2||y.width!=1920||y.height!=1080||m->duration_ms!=120000){std::cerr<<"MKV AAC config: codec="<<x.codec<<" profile="<<x.codec_profile<<" rate="<<x.sample_rate<<" channels="<<x.channels<<" private="<<x.codec_private_data.size()<<" bytes\\n";++failed;}}
  }

  // Minimal ISO-BMFF hierarchy with one AAC audio track.
  std::vector<std::uint8_t> tkhd(20,0);tkhd[15]=7;
  std::vector<std::uint8_t> mdhd(24,0);mdhd[14]=3;mdhd[15]=232;mdhd[18]=1;mdhd[19]=244; // timescale 1000, duration 500
  const std::uint16_t lang=static_cast<std::uint16_t>((5U<<10U)|(14U<<5U)|7U);mdhd[20]=static_cast<std::uint8_t>(lang>>8U);mdhd[21]=static_cast<std::uint8_t>(lang);
  std::vector<std::uint8_t> hdlr(12,0);hdlr[8]='s';hdlr[9]='o';hdlr[10]='u';hdlr[11]='n';
  std::vector<std::uint8_t> sample(28,0);sample[16]=0;sample[17]=2;const std::uint32_t rate=48000U<<16U;
  sample[24]=static_cast<std::uint8_t>(rate>>24U);sample[25]=static_cast<std::uint8_t>(rate>>16U);sample[26]=static_cast<std::uint8_t>(rate>>8U);sample[27]=static_cast<std::uint8_t>(rate);
  const auto esds=mp4box("esds",{0,0,0,0,3,22,0,1,0,4,17,64,21,0,0,0,0,0,0,0,0,0,0,0,5,2,18,16});
  auto stsd=mp4box("stsd",join({{0,0,0,0,0,0,0,1},mp4box("mp4a",join({sample,esds}))}));
  const auto stsz=mp4box("stsz",{0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,4,0,0,0,3});
  const auto stsc=mp4box("stsc",{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,2,0,0,0,1});
  const auto stts=mp4box("stts",{0,0,0,0,0,0,0,1,0,0,0,2,0,0,3,232});
  const auto stss=mp4box("stss",{0,0,0,0,0,0,0,1,0,0,0,1});
  auto ftyp=mp4box("ftyp",{'i','s','o','m',0,0,0,0});
  auto make_moov=[&](std::uint32_t chunk_offset){
   auto stco=mp4box("stco",{0,0,0,0,0,0,0,1,
    static_cast<std::uint8_t>(chunk_offset>>24U),static_cast<std::uint8_t>(chunk_offset>>16U),
    static_cast<std::uint8_t>(chunk_offset>>8U),static_cast<std::uint8_t>(chunk_offset)});
   auto stbl=mp4box("stbl",join({stsd,stsz,stco,stsc,stts,stss}));auto minf=mp4box("minf",stbl);
   auto mdia=mp4box("mdia",join({mp4box("mdhd",mdhd),mp4box("hdlr",hdlr),minf}));
   return mp4box("moov",mp4box("trak",join({mp4box("tkhd",tkhd),mdia})));
  };
  auto moov=make_moov(0);
  const auto mdat_payload_offset=static_cast<std::uint32_t>(ftyp.size()+moov.size()+8U);
  moov=make_moov(mdat_payload_offset);
  const auto mdat=mp4box("mdat",{11,22,33,44,55,66,77});
  auto mp4=join({ftyp,moov,mdat});
  if(!write_file(mp4_path,mp4))++failed;
  else{
   aurel::io::FileReader f(mp4_path);const auto m=aurel::container::inspect_media(f);
   if(!m||m->tracks.size()!=1){std::cerr<<"MP4 track count/container mismatch\\n";++failed;}
   else {const auto& x=m->tracks[0];
    const auto first=x.mp4_samples?x.mp4_samples->locate(0):std::nullopt;
    const auto second=x.mp4_samples?x.mp4_samples->locate(1):std::nullopt;
    if(x.kind!=aurel::container::TrackKind::audio||x.codec!="mp4a"||x.number!=7||x.channels!=2||x.duration_ms!=500||x.codec_private_data!=std::vector<std::uint8_t>{0x12,0x10}||x.codec_profile!="AAC-LC"||x.sample_rate<44099.0||x.sample_rate>44101.0||
       !x.mp4_samples||x.mp4_samples->sample_count!=2||!first||!second||
       first->offset!=mdat_payload_offset||first->size!=4||first->dts!=0||first->duration!=1000||!first->is_sync||
       second->offset!=mdat_payload_offset+4U||second->size!=3||second->dts!=1000||second->duration!=1000||second->is_sync){std::cerr<<"MP4 AAC config: codec="<<x.codec<<" profile="<<x.codec_profile<<" rate="<<x.sample_rate<<" channels="<<x.channels<<" private="<<x.codec_private_data.size()<<" bytes\\n";++failed;}}
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";++failed;}
 std::error_code ec;std::filesystem::remove(mkv_path,ec);std::filesystem::remove(mp4_path,ec);
 if(failed){std::cerr<<"Container parser tests failed: "<<failed<<"\n";return 1;}
 std::cout<<"MP4 and Matroska track metadata tests passed\n";return 0;
}
