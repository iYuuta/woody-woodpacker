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

	mov eax, [ebp + p_entry]
	lea eax, [eax + ebp + _start]
	mov [esp + 32], eax

	popad
	ret

msg:            db "___OK,_SO?___", 0xa
msg_len:        equ $ - msg
p_entry:        dd 0         ; -28
c_segment:      dd 0         ; -24
c_segment_size: dd 0         ; -20
key:            dd 0, 0, 0, 0; -16
