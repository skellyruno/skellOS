#pragma once
#include "core.h"
namespace skell::os {
using Wide=unsigned long long;
static_assert(sizeof(Wide)==8,"64-bit map fields required");
struct Region {Wide base,end;U type;};
struct MapSummary {U entries=0,usable_pages=0;bool valid=false;};
inline U le32(const unsigned char* b)noexcept{return U(b[0])|(U(b[1])<<8)|(U(b[2])<<16)|(U(b[3])<<24);}
inline Wide le64(const unsigned char* b)noexcept{return Wide(le32(b))|(Wide(le32(b+4))<<32);}
// Multiboot v1 record stream. Counts page-aligned available memory below 4GiB;
// does not make pages allocatable or claim to reserve kernel/boot structures.
inline MapSummary summarize_map(const unsigned char* p,U bytes)noexcept{
    if(!p||bytes<24||bytes>16384)return {};
    Region regions[128]{};U n=0,offset=0;Wide pages=0;
    while(offset<bytes){if(bytes-offset<24||n==128)return {};const U size=le32(p+offset);if(size<20||size>bytes-offset-4)return {};
        const Wide base=le64(p+offset+4),len=le64(p+offset+12);const U type=le32(p+offset+20);if(!type||len>~Wide(0)-base)return {};
        const Wide end=base+len;if(len){for(U j=0;j<n;++j)if(base<regions[j].end&&regions[j].base<end)return {};regions[n++]={base,end,type};
            if(type==1&&base<0x100000000ULL){Wide lo=(base+4095)&~Wide(4095),hi=end<0x100000000ULL?end:0x100000000ULL;hi&=~Wide(4095);if(hi>lo)pages+=(hi-lo)>>12;}}
        offset+=size+4;
    }
    return {n,static_cast<U>(pages),true};
}
}
