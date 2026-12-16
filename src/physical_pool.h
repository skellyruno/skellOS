#pragma once
#include "memory_map.h"
namespace skell::os {
struct ReservedRange {Wide base,end;};
struct PhysicalHandle {U address,generation;};
// Bounded physical-address inventory, not page tables. Caller owns complete
// reservation coverage. No dereferencing or zeroing of returned addresses.
template<U Capacity> class PhysicalPool {
    U addresses_[Capacity]{},generation_[Capacity]{};unsigned char state_[Capacity]{};
    U count_=0,free_=0,cursor_=0;bool ready_=false;
public:
    bool initialize(const unsigned char* map,U bytes,const ReservedRange* ranges,U n)noexcept{
        if(ready_||n>32||(n&&!ranges)||!summarize_map(map,bytes).valid)return false;
        for(U i=0;i<n;++i)if(ranges[i].end<ranges[i].base)return false;
        for(U off=0;off<bytes&&count_<Capacity;off+=le32(map+off)+4){
            Wide lo=le64(map+off+4),hi=lo+le64(map+off+12);
            if(le32(map+off+20)!=1||lo>=0x100000000ULL)continue;
            if(hi>0x100000000ULL)hi=0x100000000ULL;
            if(lo<4096)lo=4096;
            lo=(lo+4095)&~Wide(4095);hi&=~Wide(4095);
            for(Wide p=lo;p<hi&&count_<Capacity;p+=4096){bool blocked=false;for(U i=0;i<n;++i)if(p<ranges[i].end&&ranges[i].base<p+4096){blocked=true;break;}if(!blocked)addresses_[count_++]=static_cast<U>(p);}
        }
        free_=count_;ready_=true;return true;
    }
    U available()const noexcept{return free_;} U capacity()const noexcept{return count_;}
    PhysicalHandle allocate()noexcept{
        for(U i=0;i<count_;++i){const U j=(cursor_+i)%count_;if(state_[j])continue;
            if(generation_[j]==invalid){state_[j]=2;--free_;continue;}
            state_[j]=1;--free_;cursor_=(j+1)%count_;return {addresses_[j],++generation_[j]};}
        return {0,0};
    }
    bool release(PhysicalHandle h)noexcept{
        for(U i=0;i<count_;++i)if(addresses_[i]==h.address){if(state_[i]!=1||generation_[i]!=h.generation)return false;state_[i]=0;++free_;return true;}
        return false;
    }
};
}
