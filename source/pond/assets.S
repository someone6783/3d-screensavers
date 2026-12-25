#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.global reef_begin, reef_end, fish_begin, fish_end, light_begin, lily_begin, lily_end, art_end
.balign 4096
reef_begin:
.incbin "art/pond.png"
reef_end:
fish_begin:
.incbin "art/koi.png"
fish_end:
lily_begin:
.incbin "art/lilies.png"
lily_end:
.balign 16
light_begin:
.incbin "build/light.bin"
.balign 4096
art_end:
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
