#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.global reef_begin, reef_end, fish_begin, fish_end, light_begin, art_end
.balign 4096
reef_begin:
#ifdef FISH_TANK
.incbin "art/planted.png"
#else
.incbin "art/reef.png"
#endif
reef_end:
fish_begin:
#ifdef FISH_TANK
.incbin "art/freshwater.png"
#else
.incbin "art/fish.png"
#endif
fish_end:
.balign 16
light_begin:
.incbin "build/light.bin"
.balign 4096
art_end:
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
