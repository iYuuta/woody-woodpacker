BITS 64
global _start

_start:
    push rdx                ; save rtld_fini passed by ld.so in rdx
    push rcx
    push rdi
    push rsi

    mov rax, 1
    mov rdi, 1
    lea rsi, [rel msg]
    mov rdx, msg_len
    syscall

    pop rsi
    pop rdi
    pop rcx
    pop rdx                 ; restore rtld_fini

    lea rax, [rel _start]
    sub rax, [rel stub_vaddr]
    mov rbx, rax
    add rax, [rel original_entry]
    jmp rax

msg:     db "shit worked again", 0xA
msg_len: equ $ - msg
original_entry: dq 0 ; -48
stub_vaddr: dq 0; -40
c_seg_vaddr: dq 0; -32
c_seg_size: dq 0 ; -24
key: dd 0, 0, 0, 0 ; -16