bits 64

section .text  
global decipher64
; ------------------------------------------------------------------------------
; void decipher(uint32_t num_rounds, uint32_t v[2], const uint32_t key[4])
;   edi = num_rounds
;   rsi = v
;   rdx = key
; ------------------------------------------------------------------------------
decipher64:
    test    edi, edi
    jz      .done

    imul    ecx, edi, 0x9E3779B9    ; ecx = sum = delta * num_rounds
    mov     r8d, [rsi]              ; r8d = v0
    mov     r9d, [rsi + 4]          ; r9d = v1

.loop:
    ; v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3])
    mov     eax, r8d
    mov     r10d, r8d
    shl     eax, 4
    shr     r10d, 5
    xor     eax, r10d
    add     eax, r8d

    mov     r10d, ecx
    shr     r10d, 11
    and     r10d, 3
    mov     r10d, [rdx + r10*4]
    add     r10d, ecx

    xor     eax, r10d
    sub     r9d, eax

    ; sum -= delta
    sub     ecx, 0x9E3779B9

    ; v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])
    mov     eax, r9d
    mov     r10d, r9d
    shl     eax, 4
    shr     r10d, 5
    xor     eax, r10d
    add     eax, r9d

    mov     r10d, ecx
    and     r10d, 3
    mov     r10d, [rdx + r10*4]
    add     r10d, ecx

    xor     eax, r10d
    sub     r8d, eax

    test    ecx, ecx                ; exit once sum wraps back to 0
    jnz     .loop

    mov     [rsi], r8d
    mov     [rsi + 4], r9d

.done:
    ret
