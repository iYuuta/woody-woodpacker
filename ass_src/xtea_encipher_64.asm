bits 64

section .text
global encipher64

;;; rdi=u32[2], rsi=u32[4]
encipher64:

	push rbx
	push rbp
	push rdx
	push rcx
	;;; ebx=sum
	;;; ebp=v0
	;;; edx=v1
	;;; rcx=i

	mov ebp, [rdi]
	mov edx, [rdi + 0x4]

	mov ebx, 0
	mov rcx, 0
	.round_loop:
		; step1
		;      	r8d==(
		;		((v1 << 4) ^ (v1 >> 5)) + v1
		;	)
		mov r8d, edx
		shl r8d, 0x4
		mov eax, edx
		shr eax, 0x5
		xor r8d, eax
		add r8d, edx
		;
		;       r9d==(
		;		sum + key[sum & 3]
		;	)		
		and rbx, 0x00000000ffffffff
		mov rax, rbx
		and rax, 0x3
		mov r9d, [rsi + rax * 0x4]
		add r9d, ebx
		;
		;       v0 += r8d ^ r9d
		xor r8d, r9d
		add ebp, r8d

		; step2
		; sum += delta
		add ebx, 0x9e3779b9

		; step3
		;	r8d==(
		;		((v0 << 4) ^ (v0 >> 5)) + v0
		;	)
		mov r8d, ebp
		shl r8d, 0x4
		mov eax, ebp
		shr eax, 0x5
		xor r8d, eax
		add r8d, ebp
		;
		;       r9d==(
		;		sum + key[(sum>>11) & 3]
		;	)
		and rbx, 0x00000000ffffffff
		mov rax, rbx
		shr rax, 0xb
		and rax, 0x3
		mov r9d, [rsi + rax * 0x4]
		add r9d, ebx
		;
		;	v1 += r8d ^ r9d
		xor r8d, r9d
		add edx, r8d
			
		inc rcx
		cmp rcx, 0x40
		jne .round_loop
	
	mov [rdi], ebp
	mov [rdi + 0x4], edx
	pop rcx
	pop rdx
	pop rbp
	pop rbx
	ret

	.exit:
		mov rax, 0x3c ; exit
		mov rdi, 1 
		syscall
