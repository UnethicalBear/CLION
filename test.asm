global _main

extern _printf
extern _scanf
extern _strcmp

section .bss
	input resb 32

section .data
    fmt_str 	db "%s", 0		; print a string 
    fmt_str_nl 	db "%s", 10, 0	; print a string with a newline
    fmt_int    	db "%d", 0		; print an integer
    fmt_int_nl 	db "%d", 10, 0	; print an integer with a newline

	message 	db "hello", 0
	okmessage 	db "Your input was 2!", 0
	prompt 		db "Enter 'hello' to end the program", 0

section .text

CL_STATE_MY_STATE_2:
	; output that we are done

	push okmessage
	push fmt_str_nl
	add esp, 8

	jmp _end

CL_STATE_MY_STATE_1:

	push input
    push fmt_str
    call _scanf
    add esp, 8

	mov eax, input
	cmp eax, 50

	push message
    push input
    call _strcmp
    add esp, 8

    test eax, eax
	
	jne CL_STATE_MY_STATE_1 
	
	jmp CL_STATE_MY_STATE_2

_main:
	push prompt
    push fmt_str_nl
	call _printf
	add esp, 8

	jmp CL_STATE_MY_STATE_1

_end:
	xor eax, eax
	ret
