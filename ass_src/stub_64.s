BITS 64
global _start

_start:
    push rdx                ; save rtld_fini at process entry (glibc calls it at exit)

    mov rax, 1          ; syscall for write
    mov rdi, 1
    lea rsi, [rel msg]
    mov rdx, msg_len
    syscall

    lea rax, [rel _start]       ; _start vadd + load bias
    sub rax, [rel stub_vaddr]   ; load bias
    mov rbx, rax                ; save load bias

    mov rdi, rbx
    add rdi, [rel c_seg_vaddr]      ; rdi = runtime region start (maybe unaligned)
    mov rsi, [rel c_seg_size]
    mov r9, rdi
    mov r8, rdi                     ; save encrypted code address before adding mem page allignement
    and rdi, -4096                  ; start of the containing page
    sub r9, rdi                     ; bytes we rounded down (0..4095)
    add rsi, r9                     ; length still covering the whole region
    mov edx, 7                      ; PROT_READ|PROT_WRITE|PROT_EXEC
    mov rax, 10                     ; syscall for mprotect
    syscall
    test rax, rax                   ; check if mrpotect failed
    js   .mprotect_fail

    lea  rbp, [rel key]             ; &key
    mov  r11, [rel c_seg_size]
    shr  r11, 3                     ; block count
    jz   .decrypt_done              ; nothing to decrypt


.decrypt_start:
    mov eax, [r8]       ; v[0]
    mov edx, [r8 + 4]   ; v[1]
    add r8, 8           ; go to the next block
    mov r10d, 0x40      ; num of rounds
    mov r9d, 0x9e3779b9 ; delta
    imul r9d, r10d      ; sum = delta * num of rounds

.decrypt_block:
    mov edi, eax        ; temp v0
    shl edi, 4          ; (v0 << 4)
    mov esi, eax        ; temp v0
    shr esi, 5          ; (v0 >> 5)
    xor edi, esi        ; ((v0 << 4) ^ (v0 >> 5))
    add edi, eax        ; result of (((v0 << 4) ^ (v0 >> 5)) + v0)
    mov esi, r9d        ; sum
    mov ecx, r9d        ; temp sum
    shr ecx, 11         ; sum>>11
    and ecx, 3          ; (sum>>11) & 3
    add esi, [rbp + rcx*4]  ; result of (sum + key[(sum>>11) & 3])
    xor edi, esi        ; result of (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3])
    sub edx, edi        ; v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3])

    sub r9d, 0x9e3779b9 ; sum -= delta

    mov edi, edx        ; temp v1
    shl edi, 4          ; (v1 << 4)
    mov esi, edx        ; temp v1
    shr esi, 5          ; (v1 >> 5)
    xor edi, esi        ; ((v1 << 4) ^ (v1 >> 5))
    add edi, edx        ; result of (((v1 << 4) ^ (v1 >> 5)) + v1)
    mov esi, r9d        ; sum
    mov ecx, r9d        ; temp sum
    and ecx, 3          ; (sum & 3)
    add esi, [rbp + rcx*4]  ; result of (sum + key[sum & 3])
    xor edi, esi        ; result of (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])
    sub eax, edi        ; v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])

    dec r10d            ; decrement the round counter
    jnz .decrypt_block  ; if rounds > 0 repeat

    mov [r8 - 8], eax   ; v[0] = v0
    mov [r8 - 4], edx   ; v[1] = v1
    dec r11             ; decrement block counter
    jnz .decrypt_start  ; if block counter > 0 go to the next block

.decrypt_done:
    mov rdi, rbx        ; load bias
    add rdi, [rel c_seg_vaddr] ; add code seg vaddress to the load bias
    mov rsi, [rel c_seg_size]  ; code seg size
    mov r9, rdi         ; temp save of code seg vaddress
    and rdi, -4096      ; calc start of the containing mem page
    sub r9, rdi         ; bytes we need to round down
    add rsi, r9         ; calc the length covering the whole code seg with page allignement
    mov edx, 5          ; PROT_READ|PROT_EXEC
    mov rax, 10         ; mprotect syscall
    syscall

    test rax, rax       ; check if mrprotect failed
    js   .mprotect_fail

    pop rdx                         ; rtld_fini back in place

    mov rax, rbx                    ; load bias
    add rax, [rel original_entry]   ; add original entry point vaddr to the load bias
    jmp rax                         ; resume the program's execution

.mprotect_fail:
    mov  rax, 1                     ; syscall for write
    mov  rdi, 2
    lea  rsi, [rel errmsg]
    mov  rdx, errmsg_len
    syscall

    mov  eax, 60                    ; syscall for exit
    mov  edi, 1
    syscall

msg:            db "....WOODY....", 0xA
msg_len:        equ $ - msg
errmsg:         db "mprotect failed", 0xA
errmsg_len:     equ $ - errmsg
original_entry: dq 0 ; -48
stub_vaddr:     dq 0 ; -40
c_seg_vaddr:    dq 0 ; -32
c_seg_size:     dq 0 ; -24
key:            dd 0, 0, 0, 0 ; -16
