#include "aurel/container/matroska_segment.hpp"
#include <cstdint>
#include <span>
#include <utility>
#include <vector>
namespace aurel::container {
namespace {
bool vint(const aurel::io::FileReader& f,std::uint64_t& p,std::uint64_t end,std::uint64_t& value,std::size_t& length,bool marker){if(p>=end)return false;std::uint8_t first{};if(!f.read_at(p,std::span<std::uint8_t>(&first,1))||first==0)return false;std::uint8_t mask=0x80;length=1;while((first&mask)==0&&length<=8){mask>>=1U;++length;}if(length>8||length>end-p)return false;std::vector<std::uint8_t> bytes(length);if(!f.read_at(p,bytes))return false;value=marker?bytes[0]:std::uint64_t(bytes[0]&static_cast<std::uint8_t>(mask-1U));for(std::size_t i=1;i<length;++i)value=(value<<8U)|bytes[i];p+=length;return true;}
bool level_one(std::uint64_t id){switch(id){case 0x114D9B74:case 0x1549A966:case 0x1654AE6B:case 0x1F43B675:case 0x1C53BB6B:case 0x1941A469:case 0x1043A770:case 0x1254C367:return true;default:return false;}}
bool next_element(const aurel::io::FileReader& f,std::uint64_t& p,std::uint64_t end,std::uint64_t& id,std::uint64_t& size,std::size_t& size_len){std::size_t id_len=0;return vint(f,p,end,id,id_len,true)&&vint(f,p,end,size,size_len,false);}
}
bool visit_matroska_clusters(const aurel::io::FileReader& file,const std::function<bool(const MatroskaClusterInfo&)>& visitor){
 if(!visitor||file.size()<4)return false;std::uint64_t p=0,segment_start=0,segment_end=0;bool found_segment=false;
 while(p<file.size()){std::uint64_t id=0,size=0;std::size_t size_len=0;if(!next_element(file,p,file.size(),id,size,size_len))return false;const auto unknown=(std::uint64_t{1}<<(7U*size_len))-1U;if(id==0x18538067ULL){segment_start=p;segment_end=size==unknown?file.size():(size<=file.size()-p?p+size:0);if(segment_end==0)return false;found_segment=true;break;}if(size==unknown||size>file.size()-p)return false;p+=size;}
 if(!found_segment)return false;p=segment_start;
 while(p<segment_end){const auto element_start=p;std::uint64_t id=0,size=0;std::size_t size_len=0;if(!next_element(file,p,segment_end,id,size,size_len))return false;const auto unknown=(std::uint64_t{1}<<(7U*size_len))-1U;
  if(id==0x1F43B675ULL){const auto payload=p;std::uint64_t cluster_end=0;if(size!=unknown){if(size>segment_end-p)return false;cluster_end=p+size;}else{auto q=payload;cluster_end=segment_end;while(q<segment_end){const auto child_start=q;std::uint64_t child_id=0,child_size=0;std::size_t child_size_len=0;if(!next_element(file,q,segment_end,child_id,child_size,child_size_len))return false;const auto child_unknown=(std::uint64_t{1}<<(7U*child_size_len))-1U;if(child_start>payload&&level_one(child_id)){cluster_end=child_start;break;}if(child_size==child_unknown||child_size>segment_end-q)return false;q+=child_size;}}
   auto cluster=parse_matroska_cluster(file,payload,cluster_end-payload);if(!cluster||!visitor(*cluster))return false;p=cluster_end;
  }else{if(size==unknown||size>segment_end-p)return false;p+=size;}if(p<=element_start)return false;
 }
 return true;
}
std::optional<std::vector<MatroskaClusterInfo>> scan_matroska_clusters(const aurel::io::FileReader& file){std::vector<MatroskaClusterInfo> clusters;if(!visit_matroska_clusters(file,[&clusters](const MatroskaClusterInfo& c){clusters.push_back(c);return true;}))return std::nullopt;return clusters;}
}
