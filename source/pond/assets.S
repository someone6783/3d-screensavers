#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.global fish_begin, fish_end, light_begin, art_end
.balign 4096
fish_begin:
.incbin "art/koi.png"
fish_end:
.balign 16
light_begin:
.incbin "build/light.bin"
.balign 4096
art_end:
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
