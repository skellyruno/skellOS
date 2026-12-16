#pragma once
#include "cpu_foundation.h"
#include "generated_skx.h"
#include "skx.h"
extern "C" {
unsigned skell_user_host=0;
volatile unsigned skell_user_value=0,skell_user_fault=0,skell_user_cr2=0;
void skell_enter_user();void skell_user_exit();void skell_user_pf();
}
asm(".text\n.global skell_enter_user\nskell_enter_user:\n push %ebp\n push %ebx\n push %esi\n push %edi\n mov %esp,skell_user_host\n mov $0x23,%ax\n mov %ax,%ds\n mov %ax,%es\n push $0x23\n push $0x403000\n push $2\n push $0x1b\n push $0x401000\n iret\n"
    ".global skell_user_exit\nskell_user_exit:\n mov %eax,%edx\n mov $0x10,%ax\n mov %ax,%ds\n mov %ax,%es\n mov %edx,skell_user_value\n jmp skell_user_return\n"
    ".global skell_user_pf\nskell_user_pf:\n mov $0x10,%ax\n mov %ax,%ds\n mov %ax,%es\n mov (%esp),%eax\n mov %eax,skell_user_fault\n mov %cr2,%eax\n mov %eax,skell_user_cr2\n"
    "skell_user_return:\n mov skell_user_host,%esp\n pop %edi\n pop %esi\n pop %ebx\n pop %ebp\n ret\n");
namespace skell::os {
alignas(8) static unsigned long long user_gdt[]={0,0x00cf9a000000ffffULL,0x00cf92000000ffffULL,0x00cffa000000ffffULL,0x00cff2000000ffffULL,0};
alignas(16) static unsigned char tss[104]{};
alignas(16) static U trap_stack[1024]{};
alignas(4096) static unsigned char user_code[4096]{},user_stack[4096]{};
static void put32(unsigned char* p,U n){for(U i=0;i<4;++i)p[i]=static_cast<unsigned char>(n>>(8*i));}
inline bool qualify_user(){
    const U base=reinterpret_cast<U>(tss);user_gdt[5]=103ULL|(static_cast<unsigned long long>(base&0xffffffu)<<16)|(0x89ULL<<40)|(static_cast<unsigned long long>(base>>24)<<56);
    put32(tss+4,reinterpret_cast<U>(trap_stack+1024));put32(tss+8,0x10);tss[102]=104;
    const TablePointer gp{static_cast<unsigned short>(sizeof(user_gdt)-1),reinterpret_cast<U>(user_gdt)};
    asm volatile("lgdt %0; mov $0x28,%%ax; ltr %%ax"::"m"(gp):"ax","memory");
    const auto gate=[](U addr,unsigned char flags){return Gate{static_cast<unsigned short>(addr),8,0,flags,static_cast<unsigned short>(addr>>16)};};
    idt[0x80]=gate(reinterpret_cast<U>(&skell_user_exit),0xee);idt[14]=gate(reinterpret_cast<U>(&skell_user_pf),0x8e);
    directory[1]|=4u;alias_table[1]=reinterpret_cast<U>(user_code)|5u;alias_table[2]=reinterpret_cast<U>(user_stack)|7u;
    asm volatile("mov %%cr3,%%eax; mov %%eax,%%cr3":::"eax","memory");
    // Fixed native application: EAX=7*6, then exit syscall. No external code.
    const unsigned char app[]={0xb8,7,0,0,0,0x6b,0xc0,6,0xcd,0x80,0x0f,0x0b};
    for(U i=0;i<sizeof(app);++i)user_code[i]=app[i];
    skell_user_value=0;skell_user_fault=0;skell_enter_user();
    const bool ran=skell_user_value==42&&!skell_user_fault;
    // Attempt a read of a supervisor-only page from ring 3. Expected #PF.
    const unsigned char denied[]={0xa1,0,0,0x10,0,0xcd,0x80,0x0f,0x0b};
    for(U i=0;i<sizeof(denied);++i)user_code[i]=denied[i];
    skell_user_fault=0;skell_user_cr2=0;skell_enter_user();
    const bool blocked=(skell_user_fault&7u)==5u&&skell_user_cr2==0x100000u;
    alias_table[1]=alias_table[2]=0;directory[1]&=~4u;
    asm volatile("mov %%cr3,%%eax; mov %%eax,%%cr3":::"eax","memory");
    return ran&&blocked;
}
// Only the checked-in, reproducibly generated application is executable.
// Clear user state before and after each invocation; no arbitrary loader.
inline bool run_signal(U& result){
    skell::skx::Image app;
    if(!skell::skx::inspect(skell_signal_skx,sizeof(skell_signal_skx),app))return false;
    for(U i=0;i<4096;++i){user_code[i]=0;user_stack[i]=0;}
    for(U i=0;i<app.size;++i)user_code[i]=app.code[i];
    directory[1]|=4u;alias_table[1]=reinterpret_cast<U>(user_code)|5u;alias_table[2]=reinterpret_cast<U>(user_stack)|7u;
    asm volatile("mov %%cr3,%%eax; mov %%eax,%%cr3":::"eax","memory");
    skell_user_value=0;skell_user_fault=0;skell_user_cr2=0;skell_enter_user();
    result=skell_user_value;const bool ok=!skell_user_fault&&result==app.expected;
    alias_table[1]=alias_table[2]=0;directory[1]&=~4u;
    asm volatile("mov %%cr3,%%eax; mov %%eax,%%cr3":::"eax","memory");
    for(U i=0;i<4096;++i){user_code[i]=0;user_stack[i]=0;}
    return ok;
}

}
