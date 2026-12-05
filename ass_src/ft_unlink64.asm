bits 64

section .text
global ft_unlink
 
ft_unlink:
	mov rax, 0x57 ; unlink(87)
	syscall
	cmp rax, 0
	jne .exit_err

	.exit_err:
		mov rax, 0x3c
		mov rdi, 1
		syscall
