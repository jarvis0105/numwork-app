/* Regroupe un jeu en une section de code, une .data et une .bss (tools/games.sh remplace @G@). */
SECTIONS {
  /DISCARD/ : {
    *(.rodata.eadk_app_name) *(.rodata.eadk_app_icon) *(.rodata.eadk_api_level)
    *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*) *(.debug*) *(.init_array*) *(.fini_array*) *(.preinit_array*)
  }
  .text : { *(.text .text.* .rodata .rodata.* .glue_7 .glue_7t .vfp11_veneer .v4_bx .eh_frame .eh_frame.*) }
  .data : { rn_@G@_data = .; *(.data .data.*) rn_@G@_data_end = .; }
  .bss : { rn_@G@_bss = .; *(.bss .bss.* COMMON) rn_@G@_bss_end = .; }
}
