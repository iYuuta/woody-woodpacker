BITS 64
global _start

_start:
    push rdx                ; save rtld_fini passed by ld.so in rdx
    push rcx
    push rdi
    push rsi

    mov rax, 1              ; syscall number for write
    mov rdi, 1              ; fd 1 = stdout
    lea rsi, [rel msg]      ; address of the string
    mov rdx, msg_len        ; length
    syscall

    pop rsi
    pop rdi
    pop rcx
    pop rdx                 ; restore rtld_fini

    lea rax, [rel _start]    ; rax = runtime stub base (load-bias adjusted)
    add rax, [rel delta]     ; delta = original_entry - stub_vaddr
    jmp rax

msg:     db "shit worked", 0xA
msg_len: equ $ - msg
delta:   dq 0
