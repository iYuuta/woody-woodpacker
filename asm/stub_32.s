BITS 32
global _start

_start:
    push edx                ; save rtld_fini passed by ld.so in edx
    push ecx                ; (will be clobbered by write's buf arg)
    push ebx                ; (will be clobbered by write's fd arg)

    mov eax, 4              ; sys_write (i386)
    mov ebx, 1              ; fd 1 = stdout
    mov ecx, msg            ; address of the string
    mov edx, msg_len        ; length
    int 0x80                ; syscall

    pop ebx
    pop ecx
    pop edx                 ; restore rtld_fini

    mov eax, _start         ; eax = runtime stub base (load-bias adjusted)
    add eax, [delta]        ; delta = original_entry - stub_vaddr
    jmp eax

msg:     db "shit worked", 0xA
msg_len: equ $ - msg
delta:   dd 0               ; 4-byte delta on 32-bit