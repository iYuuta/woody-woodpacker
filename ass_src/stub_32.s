bits 32
global _start

_start:
	sub esp, 4
	pushad
	call .delta

.delta:
	pop ebp
	sub ebp, .delta

	mov eax, 4
	mov ebx, 1
	lea ecx, [ebp + msg]
	mov edx, msg_len
	int 0x80

	; calculate code segment
	mov esi, _start
	add esi, [ebp + c_segment]
	mov ebx, key

	push ebp
	push dword [ebp + c_segment_size]

.loop:
	cmp dword [esp], 0
	jmp .done
	
	mov ecx, 0xc6ef3720
	mov ebp, [esi]     ; v0
	mov edi, [esi + 4] ; v1

.round:
; v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3])
	mov eax, ebp
    	mov edx, ebp
	shl eax, 4
	shr edx, 5
	xor eax, edx
	add eax, ebp

	mov edx, ecx
	shr edx, 11
	and edx, 3
	mov edx, [ebx + edx*4]
	add edx, ecx

	xor eax, edx
	sub edi, eax

; sum -= delta
	sub ecx, 0x9E3779B9

; v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3])
 	mov eax, edi
	mov edx, edi
	shl eax, 4
	shr edx, 5
	xor eax, edx
	add eax, edi

	mov edx, ecx
	and edx, 3
	mov edx, [ebx + edx*4]
	add edx, ecx

	xor eax, edx
	sub ebp, eax

	test ecx, ecx
	jnz .round

	mov [esi], ebp
	mov [esi + 4], edi

	add esi, 8 
	sub dword [esp], 8
	jmp .loop
.done:
	add esp, 4 ;remove counter
	pop ebp
	
	; calculate e_entry
	mov eax, _start
	add eax, [ebp + p_entry]
	mov [esp + 32], eax

	popad
	call [p_entry]
msg:            db "___OK,_SO?___", 0xa
msg_len:        equ $ - msg
p_entry:        dd 0         ; -28
c_segment:      dd 0         ; -24
c_segment_size: dd 0         ; -20
key:            dd 0, 0, 0, 0; -16

