MEMORY
{
  rom (rx) : ORIGIN = 0x08000000, LENGTH = 32M
  iw (rwx) : ORIGIN = 0x03000000, LENGTH = 31K
  ew (rw) : ORIGIN = 0x02000000, LENGTH = 256K
}
SECTIONS
{
  .text : { KEEP(*(.init)) *(.text*) *(.rodata*) . = ALIGN(4); } > rom
  .data : { __iw_s = .; *(.iwram*) *(.data*) . = ALIGN(4); __iw_e = .; } > iw AT > rom
  __iw_l = LOADADDR(.data);
  .bss (NOLOAD) : { __bss_s = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_e = .; } > iw
  .ew (NOLOAD) : { *(.ewram*) } > ew
  /DISCARD/ : { *(.ARM*) *(.comment) }
}
