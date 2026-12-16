#pragma once
namespace skell::os {
using U=unsigned int;
static_assert(sizeof(U)==4,"32-bit unsigned required");
struct Handle {U slot,generation;};
constexpr U invalid=~U(0);
template<U N> class Frames {
    U generation_[N]{};unsigned char state_[N]{};U free_=N;
public:
    U available()const noexcept{return free_;}
    bool reserve(U start,U count)noexcept{
        if(start>N||count>N-start)return false;
        for(U i=start;i<start+count;++i)if(state_[i])return false;
        for(U i=start;i<start+count;++i){state_[i]=2;--free_;}return true;
    }
    Handle allocate()noexcept{
        for(U i=0;i<N;++i)if(!state_[i]){
            if(generation_[i]==invalid){state_[i]=2;--free_;continue;}
            ++generation_[i];state_[i]=1;--free_;return {i,generation_[i]};
        }
        return {invalid,0};
    }
    bool release(Handle h)noexcept{
        if(h.slot>=N||state_[h.slot]!=1||generation_[h.slot]!=h.generation)return false;
        state_[h.slot]=0;++free_;return true;
    }
};
// Cooperative scheduling state machine only; no CPU context switching.
template<U N> class Scheduler {
    U generation_[N]{};unsigned char state_[N]{};U cursor_=N-1;
    bool valid(Handle h)const noexcept{return h.slot<N&&state_[h.slot]&&generation_[h.slot]==h.generation;}
public:
    Handle spawn()noexcept{for(U i=0;i<N;++i)if(!state_[i]&&generation_[i]!=invalid){state_[i]=1;return {i,++generation_[i]};}return {invalid,0};}
    bool block(Handle h)noexcept{if(!valid(h)||state_[h.slot]!=1)return false;state_[h.slot]=2;return true;}
    bool wake(Handle h)noexcept{if(!valid(h)||state_[h.slot]!=2)return false;state_[h.slot]=1;return true;}
    bool terminate(Handle h)noexcept{if(!valid(h))return false;state_[h.slot]=0;return true;}
    Handle next()noexcept{for(U i=0;i<N;++i){cursor_=(cursor_+1)%N;if(state_[cursor_]==1)return {cursor_,generation_[cursor_]};}return {invalid,0};}
};
}
