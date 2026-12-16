#pragma once
#include "core.h"
// i386 research kernel only. All structures and test pages are kernel-owned.
extern "C" {
volatile unsigned skell_interrupt_count=0;
void skell_interrupt_entry();
void skell_switch(unsigned**,unsigned*);
}
asm(".text\n.global skell_interrupt_entry\nskell_interrupt_entry:\n pusha\n incl skell_interrupt_count\n popa\n iret\n"
    ".global skell_switch\nskell_switch:\n push %ebp\n push %ebx\n push %esi\n push %edi\n mov 20(%esp),%eax\n mov %esp,(%eax)\n mov 24(%esp),%esp\n pop %edi\n pop %esi\n pop %ebx\n pop %ebp\n ret\n");
namespace skell::os {
struct __attribute__((packed)) TablePointer {unsigned short limit;U base;};
struct __attribute__((packed)) Gate {unsigned short low,selector;unsigned char zero,flags;unsigned short high;};
static_assert(sizeof(TablePointer)==6&&sizeof(Gate)==8,"i386 descriptor layout");
alignas(8) static const unsigned long long gdt[]={0,0x00cf9a000000ffffULL,0x00cf92000000ffffULL};
alignas(8) static Gate idt[256]{};
alignas(4096) static U directory[1024]{},identity[1024]{},alias_table[1024]{},probe[1024]{};
alignas(16) static U fiber_stack[1024]{};
static U *host_stack=nullptr,*fiber_saved=nullptr;
static volatile U fiber_count=0;
static void fiber(){for(;;){++fiber_count;skell_switch(&fiber_saved,host_stack);}}
struct CpuResult {bool paging,interrupt,context;};
inline CpuResult qualify_cpu(){
    CpuResult result{};U cr0=0,cr4=0;asm volatile("mov %%cr0,%0; mov %%cr4,%1":"=r"(cr0),"=r"(cr4));
    if((cr0&0x80000000u)||(cr4&0x20u))return result;
    const TablePointer gp{static_cast<unsigned short>(sizeof(gdt)-1),reinterpret_cast<U>(gdt)};
    asm volatile("lgdt %0; ljmp $0x08,$1f; 1: mov $0x10,%%ax; mov %%ax,%%ds; mov %%ax,%%es; mov %%ax,%%fs; mov %%ax,%%gs; mov %%ax,%%ss"::"m"(gp):"ax","memory");
    const U handler=reinterpret_cast<U>(&skell_interrupt_entry);
    idt[0x30]={static_cast<unsigned short>(handler),8,0,0x8e,static_cast<unsigned short>(handler>>16)};
    const TablePointer ip{static_cast<unsigned short>(sizeof(idt)-1),reinterpret_cast<U>(idt)};
    asm volatile("lidt %0"::"m"(ip):"memory");
    // Identity-map the first 4 MiB except page zero. Alias one reserved BSS page.
    for(U i=1;i<1024;++i)identity[i]=(i<<12)|3u;
    directory[0]=reinterpret_cast<U>(identity)|3u;directory[1]=reinterpret_cast<U>(alias_table)|3u;
    alias_table[0]=reinterpret_cast<U>(probe)|3u;
    asm volatile("mov %0,%%cr3; mov %1,%%cr0"::"r"(reinterpret_cast<U>(directory)),"r"(cr0|0x80010000u):"memory");
    asm volatile("mov %%cr0,%0":"=r"(cr0));
    volatile U* mapped=reinterpret_cast<volatile U*>(0x400000u);volatile U* original=probe;
    original[0]=0x534b454cu;result.paging=(cr0&0x80010000u)==0x80010000u&&mapped[0]==original[0];
    mapped[1023]=0x4c4f5321u;result.paging=result.paging&&original[1023]==0x4c4f5321u;
    skell_interrupt_count=0;for(U i=0;i<64;++i)asm volatile("int $0x30":::"memory");result.interrupt=skell_interrupt_count==64;
    // Callee-saved registers and two stacks; cooperative kernel context only.
    fiber_saved=fiber_stack+1024-6;for(U i=0;i<6;++i)fiber_saved[i]=0;fiber_saved[4]=reinterpret_cast<U>(&fiber);
    fiber_count=0;result.context=true;for(U i=1;i<=64;++i){skell_switch(&host_stack,fiber_saved);if(fiber_count!=i)result.context=false;}
    return result;
}
}
