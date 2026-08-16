BITS 64
global _start

_start:
    mov rax, 1              ; syscall number for write
    mov rdi, 1               ; fd 1 = stdout
    lea rsi, [rel msg]       ; address of the string
    mov rdx, msg_len          ; length
    syscall

    mov rax, 60               ; syscall number for exit
    xor rdi, rdi                ; exit code 0
    syscall

msg:     db "shit worked", 0xA
msg_len: equ $ - msg