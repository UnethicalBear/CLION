#pragma once

constexpr auto CLION_BEGIN_FILE = R"(
global _main
    extern printf
    extern scanf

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

constexpr auto CLION_BEGIN_MAIN = R"(
section .text

_main:
)";



/*
def PRINTVARIABLE(variableName:str, addNewLine:bool = True, isInt:bool = False) -> str:
    if isInt:
        msg = f"""
        push {variableName}
        {"push fmt_int_nl" if addNewLine else "push fmt_int"}
        call _printf
        add esp, 8
        """
    else:
        msg = f"""
        push {variableName}
        {"push fmt_str_nl" if addNewLine else "push fmt_str"}
        call _printf
        add esp, 4
        """
    return msg

def PRINTDATA(id:int, text:str):
    msg = f"\n__message{id}__: db '{text}', 0"
    return msg

def PRINTCALL(id:int, addNewLine:bool = True, isInt:bool = False) -> str:
    msg = f"""
    {"push fmt_str_nl" if addNewLine else "push fmt_str"} 
    push    __message{id}__
    call    _printf
    add     esp, 4
    """
    return msg

def INPUTDATA(id:int,size:int = 32):
    msg = f"""
    
    __input{id}__ resb {size}
    
    """
    return msg

def INPUTCALL(id:int,promptId:int):
    if promptId == -1:
        msg = f"""
        push __input{id}__
        push fmt_str
        call _scanf
        add esp, 8
        """
    else:
        msg = f"""
        push __message{promptId}__
        push __input{id}__
        push fmt_str
        call _scanf
        add esp, 8
        """
        # TODO: add prompts when optional arguments work
    return msg

def CONSTDATA(constName, value, newLine:bool = False):
    if not newLine:
        msg = f"""
        {constName} db "{value}", 0
        """
    else:
        msg = f"""
        {constName} db "{value}", 10, 0
        """
    return msg

def FORLOOPSTART(id:int, loopLength:int) -> str:
    msg = f"""
    mov esi, {loopLength}
    loop_data{id}:
    """
    return msg

def FORLOOPEND(id:int) -> str:
    msg = f"""
        dec esi
    jnz loop_data{id}
    """
    return msg

def FOREVERLOOPSTART(id:int) -> str:
    return f"""
    loop_data{id}:
    """

def FOREVERLOOPEND(id:int) -> str:
    return f"jmp loop_data{id}\n"*/