#include "../src/memory_map.h"
#include <iostream>
#include <vector>
#include <random>
using namespace skell::os;
static void add(std::vector<unsigned char>& v,Wide x,U n){for(U j=0;j<n;++j)v.push_back(static_cast<unsigned char>(x>>(8*j)));}
static void region(std::vector<unsigned char>& v,Wide base,Wide len,U type){add(v,20,4);add(v,base,8);add(v,len,8);add(v,type,4);}
int main(){std::mt19937 rng(4403);U checked=0;for(U i=0;i<2048;++i){std::vector<unsigned char> v;U a=1+rng()%4096,b=1+rng()%4096;region(v,0,4096ULL*a,1);region(v,4096ULL*a,4096,2);region(v,4096ULL*(a+1),4096ULL*b,1);region(v,0x100000000ULL,4096,1);auto s=summarize_map(v.data(),static_cast<U>(v.size()));if(!s.valid||s.entries!=4||s.usable_pages!=a+b)return 1;++checked;
 for(U cut=1;cut<24;++cut){if(summarize_map(v.data(),static_cast<U>(v.size())-cut).valid)return 2;++checked;}auto bad=v;region(bad,0,1,2);if(summarize_map(bad.data(),static_cast<U>(bad.size())).valid)return 3;++checked;}
 std::vector<unsigned char> v;region(v,1,8192,1);if(summarize_map(v.data(),24).usable_pages!=1)return 4;v.clear();region(v,~Wide(0)-1,3,1);if(summarize_map(v.data(),24).valid)return 5;
 std::cout<<"PASS "<<checked<<" map summaries, truncations and overlap rejections; alignment and overflow\n";
}
