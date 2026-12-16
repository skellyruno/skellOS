#include "../src/core.h"
#include <array>
#include <iostream>
#include <random>
using namespace skell::os;
int main(){
    Frames<64> f;if(!f.reserve(0,4)||f.reserve(3,2)||f.reserve(63,2)||f.available()!=60)return 1;
    std::array<Handle,64> live{};for(auto& h:live)h={invalid,0};std::mt19937 rng(4291);unsigned checked=0;
    for(unsigned step=0;step<100000;++step){unsigned i=rng()%64;if(live[i].slot==invalid){auto h=f.allocate();if(h.slot!=invalid){if(h.slot<4||live[h.slot].slot!=invalid)return 2;live[h.slot]=h;}}else{auto h=live[i];if(!f.release(h)||f.release(h))return 3;live[i]={invalid,0};}unsigned n=0;for(auto h:live)n+=h.slot!=invalid;if(f.available()!=60-n)return 4;++checked;}
    Scheduler<8> s;std::array<Handle,8> tasks;for(auto& h:tasks)h=s.spawn();if(s.spawn().slot!=invalid)return 5;
    for(unsigned i=0;i<4096;++i){auto h=s.next();if(h.slot!=i%8)return 6;++checked;}
    if(!s.block(tasks[0])||s.block(tasks[0])||s.next().slot!=1||!s.wake(tasks[0])||!s.terminate(tasks[0]))return 7;
    auto replacement=s.spawn();if(replacement.slot!=0||replacement.generation==tasks[0].generation||s.terminate(tasks[0]))return 8;
    for(auto h:tasks)if(h.slot!=0&&!s.terminate(h))return 9;
    if(!s.terminate(replacement)||s.next().slot!=invalid)return 10;
    std::cout<<"PASS "<<checked<<" randomized ownership/accounting and scheduling comparisons; stale handles rejected\n";
}
