bits 32
global _start

section .text

_start:
	sub esp, 4 ; space for p_entry
	pushad
	call .deciph ; push label addr
	
.deciph:
	pop ebp ; pop addr
	sub ebp, .deciph ; calc _start addr

	mov eax, 4 ; write
	mov ebx, 1
	lea ecx, [ebp + msg]
	mov edx, msg_len
	int 0x80

	;;; ebp=rel_off
	;;; ecx=main_indx,rnd_indx
	;;; ebx=sum
	;;; edi=v0
	;;; edx=v1
	mov edx, 0x7 ; rwx
	call .set_mprotect

	mov ecx, 0
	.txt_loop:

		;
		; sum=delta*rounds
		mov esi, 0x40
		mov eax, 0x9e3779b9
		mul dword esi
		mov ebx, eax

		call .calc_seg_addr
		mov edi, dword [eax + ecx] ; v0
		mov edx, dword [eax + ecx + 0x4] ; v1
		
		push dword ecx ; store main counter
		mov ecx, 0x40
		.round_loop:
			push dword ecx
			; step1
			;       ecx==(
			;           ((v0 << 4) ^ (v0 >> 5)) + v0
			;       )
			mov ecx, edi
			shl ecx, 0x4
			mov eax, edi
			shr eax, 0x5
			xor ecx, eax
			add ecx, edi
			;
			;       esi==(
			;           sum + key[ (sum>>11) & 3 ]
                        ;       )
			mov eax, ebx
			shr eax, 0xb
			and eax, 0x3
			mov esi, [ebp + key + eax*4]
			add esi, ebx
			;
			;       v1 -= ecx ^ esi
			xor ecx, esi
			sub edx, ecx
			; step2
			; sum -= delta
			; 
			sub ebx, 0x9e3779b9
			; step3
			;        ecx==(
			;            ((v1 << 4) ^ (v1 >> 5)) + v1
			;        )
			mov ecx, edx
			shl ecx, 0x4
			mov eax, edx
			shr eax, 0x5
			xor ecx, eax
			add ecx, edx
			;
			;        esi==(
			;            sum + key[ sum & 3 ]
			;        )
			mov eax, ebx
			and eax, 0x3
			mov esi, [ebp + key + eax*4]
			add esi, ebx
			;
			;      v0 -= ecx ^ esi
			xor ecx, esi
			sub edi, ecx

			pop dword ecx
			dec ecx
			jnz .round_loop
		

		pop dword ecx ; restore main counter

		; write result

		call .calc_seg_addr	
		mov dword [eax + ecx], edi ;v0
		mov dword [eax + ecx + 0x4], edx ;v1

		add ecx, 0x8
		cmp ecx, dword [ebp + c_segment_size]
		jl .txt_loop
	
	jmp .exit_done

	.set_mprotect
		call .calc_seg_addr	
		mov ebx, eax ; arg1
		and ebx, 0xfffff000 ;round to vpage
		sub eax, ebx ;rounded bytes

		mov ecx, [ebp + c_segment_size]; arg2
		add ecx, eax ; adjust size

		mov eax, 0x7d ; mprotect(125)

		int 0x80
		cmp eax, 0
		jne .exit_err
		ret

	.calc_seg_addr:
		mov eax, ebp
		sub eax, [ebp + stub_vaddr]
		add eax, [ebp + c_segment]
		ret

	.calc_entry_addr:
		mov eax, ebp
		sub eax, [ebp + stub_vaddr]
		add eax, [ebp + p_entry]
		ret

	.exit_done:
		call .calc_entry_addr
		mov [esp + 32], eax ; fill space

		mov edx, 0x5 ; rx
		call .set_mprotect

		popad ; freeing 32
		ret ; jmp to esp

	.exit_err:
		mov eax, 1
		mov ebx, 1 
		int 0x80

section .data

	msg:            db "____PACKER____", 0xa
	msg_len:        equ $ - msg
	stub_vaddr:     dd 0 ; -32
	p_entry:        dd 0 ; -28
	c_segment:      dd 0 ; -24
	c_segment_size: dd 0 ; -20
	key:            dd 0, 0, 0, 0 ; -16
