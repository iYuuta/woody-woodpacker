bits 64 

section .text
global encipher64
; ------------------------------------------------------------------------------
; void encipher(uint32_t num_rounds, uint32_t v[2], const uint32_t key[4])
;   edi = num_rounds
;   rsi = v
;   rdx = key
; ------------------------------------------------------------------------------
encipher64:
    test    edi, edi
    jz      .done

    imul    r11d, edi, 0x9E3779B9   ; r11d = limit = delta * num_rounds
    xor     ecx, ecx                ; ecx = sum = 0
    mov     r8d, [rsi]              ; r8d = v0
    mov     r9d, [rsi + 4]          ; r9d = v1

.loop:
    ; v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])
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
    add     r8d, eax

    ; sum += delta
    add     ecx, 0x9E3779B9

    ; v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3])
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
    add     r9d, eax

    cmp     ecx, r11d               ; loop until sum == delta * num_rounds
    jne     .loop

    mov     [rsi], r8d
    mov     [rsi + 4], r9d

.done:
    ret
