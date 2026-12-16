#pragma once
#include "core.h"
namespace skell::os {
// Bounded shell, independent of hardware. Commands are a fixed allowlist.
struct ShellInfo {U free_frames; U runnable; bool verified; U usable_pages=0; bool map_valid=false; U candidate_pages=0; bool pool_ok=false; bool paging=false,interrupt=false,context=false; bool user_ok=false; bool app_ok=false; bool (*run_app)(U&)=nullptr;};
struct Shell {
    char line[64]{};U size=0;bool overflow=false,after_cr=false;
    static bool equal(const char* a,const char* b)noexcept{while(*a&&*a==*b){++a;++b;}return *a==*b;}
    template<class Sink> static void number(Sink& o,U v){char b[11];U n=0;do{b[n++]=char('0'+v%10);v/=10;}while(v);while(n)o.put(b[--n]);}
    template<class Sink> static void text(Sink& o,const char* s){while(*s)o.put(*s++);}
    template<class Sink> static void prompt(Sink& o){text(o,"skellos> ");}
    template<class Sink> static void banner(Sink& o,const ShellInfo& i){
        o.clear();text(o,"\n                         S I G N A L   D E T E C T E D\n\n");
        text(o,"                        [ S K E L L Y ]  /  SKELLOS R7\n");
        text(o,"                        ------------------------------\n\n");
        text(o,i.verified?"  [OK]   Multiboot handoff, frame and scheduler self-test\n":"  [FAIL] Boot qualification failed\n");
        if(i.map_valid){text(o,"  [OK]   Boot memory map: ");number(o,i.usable_pages);text(o," usable 4KiB pages below 4GiB\n");}
        else text(o,"  [WARN] Boot memory map unavailable or invalid\n");
        if(i.pool_ok){text(o,"  [OK]   Physical candidate inventory: ");number(o,i.candidate_pages);text(o," slots / ownership tested\n");}
        if(i.paging&&i.interrupt&&i.context)text(o,"  [OK]   Paging / software interrupt / cooperative context\n");
        if(i.user_ok)text(o,"  [OK]   Ring 3 application / supervisor read denied\n");
        if(i.app_ok)text(o,"  [OK]   SkellLang compiled SIGNAL application / ring 3\n");
        text(o,"  [INFO] Research shell / VGA + COM1 / demo scheduler\n\n");
        text(o,"  NEM VA RU  //  AWAKENING SHELL\n  Type help for commands.\n\n");
    }
    template<class Sink> bool execute(Sink& o,const ShellInfo& i){
        if(overflow){text(o,"ERR input too long\n");return true;}
        U first=0;while(first<size&&line[first]==' ')++first;while(size>first&&line[size-1]==' ')--size;line[size]=0;const char* c=line+first;
        if(!*c)return true;
        if(equal(c,"help"))text(o,"help status mem tasks devices clear signal halt reboot vm apps run\n");
        else if(equal(c,"status"))text(o,i.verified?"SKELLOS R7 / boot self-test PASS / research mode\n":"SKELLOS R7 / boot self-test FAIL\n");
        else if(equal(c,"mem")){if(i.map_valid){text(o,"boot map usable pages: ");number(o,i.usable_pages);text(o," (not allocatable yet)\n");}else text(o,"boot map unavailable\n");if(i.pool_ok){text(o,"physical candidate slots: ");number(o,i.candidate_pages);text(o," (no physical access)\n");}text(o,"frame-pool free slots: ");number(o,i.free_frames);text(o," (test pool, not physical RAM)\n");}
        else if(equal(c,"tasks")){text(o,"runnable demo slots: ");number(o,i.runnable);text(o," (no CPU context switching)\n");}
        else if(equal(c,"vm"))text(o,i.paging&&i.interrupt&&i.context?"paging alias verified; 64 interrupts; 64 cooperative context switches\n":"CPU foundation not qualified\n");
        else if(equal(c,"apps"))text(o,i.user_ok?"native user app returned 42; supervisor access rejected\n":"user app not qualified\n");
        else if(equal(c,"run signal")){U value=0;if(i.run_app&&i.run_app(value)){text(o,"SIGNAL returned ");number(o,value);text(o," / native ring 3\n");}else text(o,"ERR application unavailable\n");}
        else if(equal(c,"run"))text(o,"usage: run signal\n");
        else if(equal(c,"devices"))text(o,"console: VGA text, COM1, polled PS/2 (no device enumeration)\n");
        else if(equal(c,"clear"))o.clear();
        else if(equal(c,"signal"))banner(o,i);
        else if(equal(c,"reboot"))text(o,"reboot unavailable; research build. Use emulator controls.\n");
        else if(equal(c,"halt")){text(o,"SYSTEM HALTED\n");return false;}
        else text(o,"ERR unknown command; type help\n");
        return true;
    }
    template<class Sink> bool feed(char c,Sink& o,const ShellInfo& i){
        if(c=='\n'&&after_cr){after_cr=false;return true;}after_cr=c=='\r';
        if(c=='\r'||c=='\n'){o.put('\n');bool run=execute(o,i);size=0;overflow=false;if(run)prompt(o);return run;}
        if(c=='\b'||c==127){if(!overflow&&size){--size;o.put('\b');o.put(' ');o.put('\b');}return true;}
        if(c<32||c>126)return true;
        if(size==63){overflow=true;return true;}
        if(!overflow){line[size++]=c;o.put(c);}return true;
    }
};
}
