#include "core.h"
using namespace skell::os;
static inline void out(unsigned short port,unsigned char v){asm volatile("outb %0,%1"::"a"(v),"Nd"(port));}
static inline unsigned char in(unsigned short port){unsigned char v;asm volatile("inb %1,%0":"=a"(v):"Nd"(port));return v;}
static void serial(const char* s){while(*s){unsigned n=100000;while(!(in(0x3fd)&0x20)&&--n){}if(!n)return;out(0x3f8,static_cast<unsigned char>(*s++));}}
extern "C" void kernel_main(U magic){
    out(0x3f9,0);out(0x3fb,0x80);out(0x3f8,3);out(0x3f9,0);out(0x3fb,3);out(0x3fa,0xc7);out(0x3fc,0x0b);
    Frames<16> f;Scheduler<4> s;bool ok=magic==0x2badb002&&f.reserve(0,2);auto h=f.allocate();ok=ok&&h.slot==2&&f.release(h)&&!f.release(h)&&f.available()==14;auto a=s.spawn();auto b=s.spawn();ok=ok&&s.next().slot==a.slot&&s.block(a)&&s.next().slot==b.slot&&s.wake(a);
    serial(ok?"SKELLOS R1 BOOT PASS\r\n":"SKELLOS R1 BOOT FAIL\r\n");out(0xf4,ok?0x10:0x11);
    for(;;)asm volatile("hlt");
}
