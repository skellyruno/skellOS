#include "../src/physical_pool.h"
#include <array>
#include <iostream>
#include <random>
using namespace skell::os;
static void put(unsigned char* p,Wide n,U size){for(U i=0;i<size;++i)p[i]=static_cast<unsigned char>(n>>(8*i));}
int main(){unsigned char map[48]{};put(map,20,4);put(map+4,0,8);put(map+12,4096*64,8);put(map+20,1,4);put(map+24,20,4);put(map+28,4096*64,8);put(map+36,4096*8,8);put(map+44,2,4);
    ReservedRange r[]={{0,4096*4},{4096*20+1,4096*21+1}};PhysicalPool<80> pool;
    if(!pool.initialize(map,48,r,2)||pool.capacity()!=58||pool.initialize(map,48,r,2))return 1;
    std::array<PhysicalHandle,64> active{};std::mt19937 rng(4501);U checks=0;
    for(U i=0;i<50000;++i){U slot=rng()%64;if(active[slot].address){auto old=active[slot];if(!pool.release(old)||pool.release(old))return 2;active[slot]={};}else{auto h=pool.allocate();if(h.address){if(h.address%4096||h.address<4096*4||h.address>=4096*64||h.address==4096*20||h.address==4096*21)return 3;for(auto x:active)if(x.address==h.address)return 4;active[slot]=h;}}U used=0;for(auto h:active)used+=h.address!=0;if(pool.available()!=58-used)return 5;++checks;}
    PhysicalPool<8> invalid_pool;ReservedRange bad{100,1};if(invalid_pool.initialize(map,48,&bad,1)||invalid_pool.initialize(map,47,r,2))return 6;
    std::cout<<"PASS "<<checks<<" physical-address ownership/accounting checks; reserved pages, stale handles, malformed maps\n";
}
