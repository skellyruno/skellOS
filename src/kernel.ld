ENTRY(_start)
PHDRS { text PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); stack PT_GNU_STACK FLAGS(6); }
SECTIONS {
  . = 1M;
  .multiboot : { KEEP(*(.multiboot)) } :text
  .text : { *(.text*) *(.rodata*) } :text
  . = ALIGN(4096);
  .data : { *(.data*) } :data
  .bss : { *(.bss*) *(COMMON) } :data
  ASSERT(. < 4M, "kernel exceeds identity map")
  /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
