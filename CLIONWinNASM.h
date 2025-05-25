#pragma once

constexpr auto win32filebegin = R"(
global _main
global _clsf_str_realloc

extern _printf
extern _scanf

)";

constexpr auto CLION_BEGIN_DATA = R"(
section .data
    fmt_str db "%s", 0
    fmt_str_nl db "%s", 10, 0
    fmt_int    db "%d", 0
    fmt_int_nl db "%d", 10, 0
)";

constexpr auto CLION_BEGIN_VARIABLES = R"(
section .bss
)";

constexpr auto win32textbegin = R"(
section .text
_clsf_str_realloc:
    push ebp
    mov ebp, esp
    mov esi, [ebp + 8]
    mov edi, [ebp + 12]
    mov eax, [esi]
    test eax, eax
    jz .skip_free
    push eax
    call _free
    add esp, 4
.skip_free:
    push edi
    call _strlen
    add esp, 4
    mov ecx, eax
    inc ecx
    push ecx
    call _malloc
    add esp, 4
    mov [esi], eax
    mov edx, [esi]
    push edi
    push edx
    call _strcpy
    add esp, 8
    pop ebp
    ret
_main:
)";
