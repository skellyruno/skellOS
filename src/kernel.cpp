#include "shell.h"
#include "memory_map.h"
#include "physical_pool.h"
#include "user_foundation.h"
using namespace skell::os;
static inline void out(unsigned short port,unsigned char v){asm volatile("outb %0,%1"::"a"(v),"Nd"(port));}
static inline unsigned char in(unsigned short port){unsigned char v;asm volatile("inb %1,%0":"=a"(v):"Nd"(port));return v;}
struct Console {
    volatile unsigned short* screen=reinterpret_cast<volatile unsigned short*>(0xb8000);U row=1,col=0;
    static constexpr unsigned short color=0x0a00;
    static void serial(char c){unsigned n=100000;while(!(in(0x3fd)&0x20)&&--n){}if(n)out(0x3f8,static_cast<unsigned char>(c));}
    void cursor(){U pos=row*80+col;out(0x3d4,14);out(0x3d5,static_cast<unsigned char>(pos>>8));out(0x3d4,15);out(0x3d5,static_cast<unsigned char>(pos));}
    void clear(){for(U i=0;i<2000;++i)screen[i]=color|' ';row=1;col=0;const char* title=" SKELLOS / R8                                    NEM VA RU // CONSOLE ";for(U i=0;i<80;++i)screen[i]=0x2000|static_cast<unsigned char>(i<sizeof(" SKELLOS / R8                                    NEM VA RU // CONSOLE ")-1?title[i]:' ');cursor();for(const char* p="\x1b[2J\x1b[H";*p;++p)serial(*p);}
    void put(char c){
        if(c=='\n'){serial('\r');serial('\n');col=0;++row;}
        else if(c=='\r'){serial(c);col=0;}
        else if(c=='\b'){serial(c);if(col)--col;else if(row>1){--row;col=79;}}
        else {serial(c);screen[row*80+col]=color|static_cast<unsigned char>(c);if(++col==80){col=0;++row;}}
        if(row==25){for(U i=80;i<1920;++i)screen[i]=screen[i+80];for(U i=1920;i<2000;++i)screen[i]=color|' ';row=24;}cursor();
    }
};
static char keyboard(){
    const auto status=in(0x64);if(!(status&1))return 0;const auto sc=in(0x60);if((status&0x20)||(sc&0x80))return 0;
    // US set-1 unshifted subset, bounded to shell command characters.
    static const char keys[]="\0\0" "1234567890-=" "\b\t" "qwertyuiop[]" "\n\0" "asdfghjkl;'`" "\0\\" "zxcvbnm,./" "\0*\0 ";
    return sc<sizeof(keys)-1?keys[sc]:0;
}
// PIT channel 2 one-shot; bounded polling, no dependency on IRQ handling.
static void beat(){
    const auto saved=in(0x61);out(0x61,static_cast<unsigned char>(saved&~3u));
    out(0x43,0xb0);out(0x42,0xff);out(0x42,0xff);out(0x61,static_cast<unsigned char>((saved&~2u)|1u));
    for(U i=0;i<2000000u&&!(in(0x61)&0x20);++i)asm volatile("pause");
    out(0x61,saved);
}
static void reveal(Console& c){
    c.clear();Shell::text(c,"\n\n                         S I G N A L   D E T E C T E D\n\n");
    beat();Shell::text(c,"                      DECRYPTING IDENTITY / VISUAL ONLY\n\n");
    const char* name="SKELLY";
    for(U i=0;i<=6;++i){Shell::text(c,"\r                                 [ ");for(U j=0;j<6;++j){c.put(j<i?name[j]:'.');c.put(' ');}c.put(']');beat();}
    c.put('\n');beat();
}
extern "C" void kernel_main(U magic,U info_addr){
    out(0x3f9,0);out(0x3fb,0x80);out(0x3f8,3);out(0x3f9,0);out(0x3fb,3);out(0x3fa,0xc7);out(0x3fc,0x0b);
    Frames<16> f;Scheduler<4> s;bool ok=magic==0x2badb002&&f.reserve(0,2);auto h=f.allocate();ok=ok&&h.slot==2&&f.release(h)&&!f.release(h)&&f.available()==14;auto a=s.spawn();auto b=s.spawn();ok=ok&&s.next().slot==a.slot&&s.block(a)&&s.next().slot==b.slot&&s.wake(a);
    MapSummary map{};PhysicalPool<256> candidates;bool pool_ok=false;
    if(magic==0x2badb002&&info_addr&&info_addr<=0xffffffc0u){
        const auto* p=reinterpret_cast<const unsigned char*>(info_addr);
        if(le32(p)&(1u<<6)){const U len=le32(p+44),addr=le32(p+48);if(addr&&len<=16384&&addr<=~U(0)-len){
            const auto* bytes=reinterpret_cast<const unsigned char*>(addr);map=summarize_map(bytes,len);
            // Conservative research inventory only: never touch physical pages.
            const ReservedRange reserved[]={{0,0x1000000ULL},{info_addr,Wide(info_addr)+116},{addr,Wide(addr)+len}};
            if(map.valid&&candidates.initialize(bytes,len,reserved,3)&&candidates.capacity()){
                const auto h=candidates.allocate();pool_ok=h.address>=0x1000000u&&candidates.release(h)&&!candidates.release(h)&&candidates.available()==candidates.capacity();
            }
        }}
    }
    CpuResult cpu{};if(ok)cpu=qualify_cpu();ok=ok&&cpu.paging&&cpu.interrupt&&cpu.context;
    const bool user_ok=ok&&qualify_user();ok=ok&&user_ok;
    U app_value=0;const bool app_ok=ok&&run_signal(app_value);ok=ok&&app_ok;
    Console c;ShellInfo info{f.available(),2,ok,map.usable_pages,map.valid,candidates.capacity(),pool_ok,cpu.paging,cpu.interrupt,cpu.context,user_ok,app_ok,app_ok?run_signal:nullptr};if(magic==0x2badb002)reveal(c);Shell::banner(c,info);
    if(ok){Shell::text(c,"SKELLOS R8 BOOT PASS\n");Shell shell;Shell::prompt(c);for(;;){char ch=0;if(in(0x3fd)&1)ch=static_cast<char>(in(0x3f8));else ch=keyboard();if(ch&&!shell.feed(ch,c,info))break;asm volatile("pause");}}
    else Shell::text(c,"SKELLOS R8 BOOT FAIL\n");
    out(0xf4,ok?0x10:0x11);for(;;)asm volatile("hlt");
}
