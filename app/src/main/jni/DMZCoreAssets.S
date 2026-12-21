/* The creator PNG is embedded once, in libDMZCore.so. */
#ifndef DMZ_LOGO_PNG_PATH
#error "DMZ_LOGO_PNG_PATH must be supplied by Android.mk"
#endif
    .section .rodata.dmz_core,"a",%progbits
    .balign 4
    .global dmz_core_logo_start
    .global dmz_core_logo_end
    .hidden dmz_core_logo_start
    .hidden dmz_core_logo_end
dmz_core_logo_start:
    .incbin DMZ_LOGO_PNG_PATH
dmz_core_logo_end:
    .section .note.GNU-stack,"",%progbits
