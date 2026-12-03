BITS 64
global _start

_start:
    push rdx                ; save rtld_fini at process entry (glibc calls it at exit)
    push rcx
    push rdi
    push rsi

    ; ---- 2. banner ----------------------------------------------------------
    mov rax, 1              ; SYS_write
    mov rdi, 1              ; fd 1 = stdout
    lea rsi, [rel msg]      ; buffer (RIP-relative: works at any base)
    mov rdx, msg_len        ; length
    syscall                 ; clobbers rcx and r11 - both are dead here

    ; ---- 3. load bias --------------------------------------------------------
    lea rax, [rel _start]
    sub rax, [rel stub_vaddr]
    mov rbx, rax

    ; ---- 4. make the code region writable -----------------------------------
    mov rdi, rbx
    add rdi, [rel c_seg_vaddr]      ; rdi = runtime region start (maybe unaligned)
    mov rsi, [rel c_seg_size]
    mov r9, rdi
    and rdi, -4096                  ; rdi = start of the containing page
    sub r9, rdi                     ; r9  = bytes we rounded down (0..4095)
    add rsi, r9                     ; rsi = length still covering the whole region
    mov edx, 7                      ; PROT_READ|PROT_WRITE|PROT_EXEC
    mov rax, 10                     ; SYS_mprotect
    syscall

    ; ---- 5. decrypt the segment in place -------------------------------------
    mov rax, rbx
    add rax, [rel c_seg_vaddr]       ; rax = pointer to the first 8-byte block
    mov r11, [rel c_seg_size]
    add r11, 7
    and r11, -8                      ; round the length UP to a multiple of 8,
    lea rdx, [rel key]               ; exactly like the packer's encrypt loop

.decrypt_block:
    test r11, r11
    jz .decrypt_done

    mov r8d,  [rax]                  ; v0 = bytes [0..4) of this block
    mov r9d,  [rax + 4]              ; v1 = bytes [4..8) of this block
    mov ecx,  0x8DDE6E40             ; sum = 64 * 0x9E3779B9 (mod 2^32)

.decrypt_round:
    ; v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3])
    mov esi, r8d                     ; esi = v0
    shl esi, 4                       ; v0 << 4
    mov edi, r8d
    shr edi, 5                       ; v0 >> 5
    xor esi, edi                     ; (v0 << 4) ^ (v0 >> 5)
    add esi, r8d                     ; + v0          -> the "f(v0)" term

    mov edi, ecx
    shr edi, 11
    and edi, 3                       ; key index for the v1 half
    mov edi, [rdx + rdi*4]           ; key[index]
    add edi, ecx                     ; + sum         -> the other term

    xor esi, edi
    sub r9d, esi                     ; v1 -= whole expression

    sub ecx, 0x9E3779B9              ; sum -= delta  (encipher added it here)

    ; v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])
    mov esi, r9d
    shl esi, 4
    mov edi, r9d
    shr edi, 5
    xor esi, edi
    add esi, r9d                     ; f(v1)

    mov edi, ecx
    and edi, 3                       ; key index for the v0 half
    mov edi, [rdx + rdi*4]
    add edi, ecx                     ; + sum

    xor esi, edi
    sub r8d, esi                     ; v0 -= whole expression

    test ecx, ecx                    ; 64 rounds done -> sum wrapped back to 0
    jnz .decrypt_round

    mov [rax], r8d                   ; write the decrypted block back
    mov [rax + 4], r9d

    add rax, 8
    sub r11, 8
    jmp .decrypt_block

.decrypt_done:
    ; ---- give the pages back their R|X protection ----------------------------
    mov rdi, rbx
    add rdi, [rel c_seg_vaddr]
    mov rsi, [rel c_seg_size]
    mov r9, rdi
    and rdi, -4096
    sub r9, rdi
    add rsi, r9
    mov edx, 5
    mov rax, 10
    syscall

    ; ---- 7. restore registers and jump to the original entry ----------------

    pop rsi
    pop rdi
    pop rcx
    pop rdx                         ; rtld_fini back in place

    mov rax, rbx
    add rax, [rel original_entry]    ; runtime entry = bias + link-time entry
    jmp rax

; =============================================================================
;  data: the last 48 bytes of this file; the packer patches them by offset
;  from the end, so this section must stay last and key must stay last.
; =============================================================================
msg:            db "shit worked", 0xA
msg_len:        equ $ - msg
original_entry: dq 0 ; -48
stub_vaddr:     dq 0 ; -40
c_seg_vaddr:    dq 0 ; -32
c_seg_size:     dq 0 ; -24
key:            dd 0, 0, 0, 0 ;
