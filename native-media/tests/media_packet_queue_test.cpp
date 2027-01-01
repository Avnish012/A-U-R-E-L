#include "aurel/container/media_packet_queue.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
int main(){
 using namespace aurel::container;
 MediaPacketQueue queue(2,10);
 MediaPacket a;a.track_id=1;a.size=6;
 MediaPacket b;b.track_id=2;b.size=4;
 if(!queue.push(a)||!queue.push(b)){std::cerr<<"initial queue push failed\n";return 1;}
 const auto full=queue.stats();
 if(full.packet_count!=2||full.queued_bytes!=10||full.closed){std::cerr<<"queue accounting failed\n";return 1;}
 std::atomic<bool> producer_done=false;
 MediaPacket c;c.track_id=3;c.size=3;
 std::thread producer([&]{producer_done=!queue.push(c);});
 std::this_thread::sleep_for(std::chrono::milliseconds(30));
 if(producer_done){queue.close();producer.join();std::cerr<<"producer did not block at capacity\n";return 1;}
 auto first=queue.pop();
 if(!first||first->track_id!=1){queue.close();producer.join();std::cerr<<"FIFO pop failed\n";return 1;}
 producer.join();
 if(producer_done){std::cerr<<"producer failed after capacity became available\n";return 1;}
 const auto after=queue.stats();
 if(after.packet_count!=2||after.queued_bytes!=7){std::cerr<<"byte accounting after pop failed\n";return 1;}
 auto second=queue.pop();auto third=queue.pop();
 if(!second||!third||second->track_id!=2||third->track_id!=3){std::cerr<<"FIFO order failed\n";return 1;}
 queue.close();if(queue.pop()){std::cerr<<"closed empty queue should return no packet\n";return 1;}
 MediaPacket oversized;oversized.size=11;
 MediaPacketQueue small(2,10);
 if(small.push(oversized)){std::cerr<<"oversized packet should be rejected\n";return 1;}
 MediaPacketQueue cancelled(1,10);
 MediaPacket waiting;waiting.size=1;cancelled.push(waiting);
 std::atomic<bool> rejected=false;
 std::thread blocked([&]{MediaPacket next;next.size=1;rejected=!cancelled.push(next);});
 std::this_thread::sleep_for(std::chrono::milliseconds(20));cancelled.close();blocked.join();
 if(!rejected){std::cerr<<"close did not release blocked producer\n";return 1;}
 std::cout<<"Bounded media packet queue tests passed\n";return 0;
}
