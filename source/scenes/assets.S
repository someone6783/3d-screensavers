#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.global light_begin
.balign 16
light_begin:
.incbin "build/light.bin"
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
