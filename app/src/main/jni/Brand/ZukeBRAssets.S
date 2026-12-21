/*
 * ZukeBRAssets.S
 *
 * Logo et fond ZUKE BR inclus octet pour octet dans le .so (.incbin).
 * Indispensable en build injecte : les assets de l'APK appartiennent au jeu
 * hote, pas a ce projet. Les chemins sont fournis par Android.mk.
 */

#ifndef ZUKE_LOGO_PNG_PATH
#error "ZUKE_LOGO_PNG_PATH must be set by Android.mk"
#endif

#ifndef ZUKE_BG_PNG_PATH
#error "ZUKE_BG_PNG_PATH must be set by Android.mk"
#endif


    .section .rodata.zuke_br_assets,"a",%progbits
    .balign 4

    .global zuke_logo_png_start
    .global zuke_logo_png_end
    .hidden zuke_logo_png_start
    .hidden zuke_logo_png_end
zuke_logo_png_start:
    .incbin ZUKE_LOGO_PNG_PATH
zuke_logo_png_end:

    .balign 4
    .global zuke_bg_png_start
    .global zuke_bg_png_end
    .hidden zuke_bg_png_start
    .hidden zuke_bg_png_end
zuke_bg_png_start:
    .incbin ZUKE_BG_PNG_PATH
zuke_bg_png_end:

