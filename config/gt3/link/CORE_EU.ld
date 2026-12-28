OUTPUT_FORMAT("elf32-littlemips")
ENTRY(_start)
SECTIONS
{
  .text 0x00100000 : {
    *(.text .text.startup);
  }
  .text.sceGsGetGParam ALIGN(8) : {
    *(.text.sceGsGetGParam);
  }
  .text.sceGsResetGraph ALIGN(8) : {
    *(.text.sceGsResetGraph);
  }
  . = . + 24;
  .data ALIGN(128) : {
    *(.data);
    *(.eh_frame);
    *(.ctors);
    *(.dtors);
  }
  .rodata ALIGN(128) : {
    *(.rodata .rodata.*);
  }
  .rdata ALIGN(128) : {
    *(.rdata);
  }
  .gcc_except_table ALIGN(128) : {
    *(.gcc_except_table);
  }
  .lit4 ALIGN(128) : {
    *(.lit4);
  }
  .sdata ALIGN(128) : {
    *(.sdata);
  }
  .sbss ALIGN(128) : {
    *(.sbss) *(.sbss.commons.*) *(.scommon);
  }
  .bss ALIGN(128) : {
    *(.bss) *(.bss.commons.*) *(COMMON);
  }
  _end = ADDR(.bss) + SIZEOF(.bss);
  _fbss = ADDR(.sbss);
  _gp = ADDR(.lit4) +32752;
  end = ADDR(.bss) + SIZEOF(.bss);
}
