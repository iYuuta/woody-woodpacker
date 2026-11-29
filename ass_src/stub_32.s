bits 32
global _start

section .text

_start:
	sub esp, 4 ; space for p_entry
	pushad
	call .deciph ; push label addr
	
.deciph:
	pop ebp ; pop addr
	sub ebp, .deciph ; calc rel_off

	mov eax, 4 ; write
	mov ebx, 1 ; stdout
	lea ecx, [ebp + msg]
	mov edx, msg_len
	int 0x80
	
	mov ecx, 0x40 ; 60 rounds
	mov eax, 0x9e3779b9 ; delta
	mul dword ecx
	mov ebx, eax ; sum=delta*rounds

		;;; ebp=rel_off
		;;; ecx=main_indx,rnd_indx
		;;; ebx=sum
		;;; edi=v0
		;;; edx=v1

	mov ecx, 0
	.txt_loop: ; byte by byte
		mov eax, [ebp + c_segment]
		lea eax, [eax + ebp + _start]
		mov edi, dword [eax + ecx] ; v0
		mov edx, dword [eax + ecx + 0x4] ; v1
		;mov edi, dword [ebp + c_test + ecx] ; v0
		;mov edx, dword [ebp + c_test + ecx + 0x4]; v1
		
		push dword ecx ; store main counter
		mov ecx, 0x40
		.round_loop: ; each round
			push dword ecx ; store second counter
			; step1
			;       ecx==(
			;           ((v0 << 4) ^ (v0 >> 5)) + v0
			;       )
			mov ecx, edx
			shl ecx, 0x4
			mov eax, edx
			shr eax, 0x5
			xor ecx, eax
			add ecx, edx
			;
			;       esi==(
			;           sum + key[ (sum>>11) & 3 ]
                        ;       )
			mov eax, ebx
			shr eax, 0xb
			and eax, 0x3
			mov esi, [ebp + key + eax*0x4]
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
			mov ecx, edi
			shl ecx, 0x4
			mov eax, edi
			shr eax, 0x5
			xor ecx, eax
			add ecx, edi
			;
			;        esi==(
			;            sum + key[ sum & 3 ]
			;        )
			mov eax, ebx
			and eax, 0x3
			mov esi, [ebp + key + eax*0x4]
			add esi, ebx
			;
			;      v0 -= ecx ^ esi
			xor ecx, esi
			sub edi, ecx

			; decrmnt and terminate
			pop dword ecx
			dec ecx
			jnz .round_loop
		
		pop dword ecx ; restore main counter
		; write restul
		;mov dword [ebp + c_test + ecx], edi ;v0
		;mov dword [ebp + c_test + ecx + 0x4], edx ;v1
		mov eax, [ebp + c_segment]
		lea eax, [eax + ebp + _start]
		mov dword [eax + ecx], edi ;v0
		mov dword [eax + ecx + 0x4], edx ;v1

		; incrmnet andd terminate if
		add ecx, 0x8
		cmp ecx, dword [ebp + c_segment_size]
		;cmp ecx, c_test_size
		jl .txt_loop
	
	;mov eax, 4
	;mov ebx, 1
	;lea ecx, [ebp + c_test]
	;mov edx, c_test_size
	;int 0x80
	;mov eax, 1
	;mov ebx, 0 
	;int 0x80

	mov eax, [ebp + p_entry]
	lea eax, [eax + ebp + _start]
	mov [esp + 32], eax ; fill space

	popad ; freeing 32
	ret ; jmp to esp, previously esp + 32

section .data

msg:            db "____PACKER____", 0xa
msg_len:        equ $ - msg

;c_test:         db "2713cf76db17319f13712c8b6224a11a"
;c_test_size:    equ $ - c_test

p_entry:        dd 0 ; -28
c_segment:      dd 0 ; -24
c_segment_size: dd 0 ; -20
;key:		dd 0x4d071c0b, 0xccffd700, 0x6c10bda3, 0x9b46c47d
key:            dd 0, 0, 0, 0 ; -16
