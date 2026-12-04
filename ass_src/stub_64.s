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
    mov r8, rdi                     ; save encrypted code address before adding mem page allignement
    and rdi, -4096                  ; rdi = start of the containing page
    sub r9, rdi                     ; r9  = bytes we rounded down (0..4095)
    add rsi, r9                     ; rsi = length still covering the whole region
    mov edx, 7                      ; PROT_READ|PROT_WRITE|PROT_EXEC
    mov rax, 10                     ; SYS_mprotect
    syscall
    lea  rbp, [rel key]
    mov  r11, [rel c_seg_size]
    shr  r11, 3                    ; r11 = block count = size/8
    jz   .decrypt_done             ; nothing to decrypt


;   rbx = load bias
;   rdi = start of the region's alligned page
;   r8 = start of the encrypted code
;   r9 = page-allign offset
;   rsi = c_seg_size + r9
;   rbp = &key
;   r11 = number of blocks

.decrypt_start:
    mov eax, [r8]
    mov edx, [r8 + 4]
    add r8, 8
    mov r10d, 0x40      ; num of rounds
    mov r9d, 0x9e3779b9 ; delta
    imul r9d, r10d      ; sum = delta * num of rounds\

;   eax = v0            persistent. written only by `sub eax, edi` (v0 half)
;   edx = v1            persistent. written only by `sub edx, edi` (v1 half)
;   edi, esi, ecx       scratch (RHS acc, 2nd-shift / key, index)
;   r9d = sum           reset per block in .decrypt_start, then only `sub r9d, delta`
;   r10d = i            round counter, reset per block
;   r11  = blocks       see above; decremented once per block
;   r8   = block ptr    advanced by 8 in .decrypt_start
;   never write: rbp, rbx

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

    dec r10d
    jnz .decrypt_block

    mov [r8 - 8], eax
    mov [r8 - 4], edx
    dec r11
    jnz .decrypt_start

.decrypt_done:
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
key:            dd 0, 0, 0, 0 ; -16
