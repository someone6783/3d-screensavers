#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.global reef_begin, reef_end, fish_begin, fish_end, light_begin, art_end
#ifndef REEF_3D
// Only the first, flat version of the reef has a painted background.
.balign 4096
reef_begin:
.incbin "art/reef.png"
reef_end:
#endif
.balign 4096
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
