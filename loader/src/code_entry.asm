; Where the game lands when one of its functions is hooked, and how the SDK calls a function with any arguments.
; Both work with one Frame (code.cpp): every register the caller may have filled, 32 slots of arguments, and the result.
; The game was compiled as one piece: where a function leaves rcx or xmm2 alone, its callers may know that and go on using them. So
; whoever calls a hooked function finds every register but the answer as it was, whatever the mods and a replacement did in between.
; The unwind data (.pushreg, .allocstack) lets a crash further down be caught by whoever stands further up.

FRAME_XMM    equ 0        ; 6 x 16
FRAME_INT    equ 96       ; rcx rdx r8 r9
FRAME_RAX    equ 128
FRAME_STACK  equ 136      ; the caller's stack at entry
FRAME_NUMBER equ 144
FRAME_RESULT equ 152
FRAME_XMM0   equ 160      ; 16
FRAME_ARGS   equ 176      ; 32 x 8
FRAME_WATCH  equ 432      ; for code.cpp
FRAME_TARGET equ 440      ; the function to call
FRAME_R10    equ 448
FRAME_R11    equ 456
FRAME_KEEP   equ 464      ; xmm1 to xmm5 as they were: the mods may change those above
FRAME_SIZE   equ 560
SLOTS_OUT    equ 256      ; the arguments of the function we call: home space and 28 slots
BELOW        equ SLOTS_OUT + FRAME_SIZE + 8 ; + 8: rsp ends in 8 at the door, and two pushes
ROOM         equ BELOW + 16                 ; from our rsp to the caller's

extern mxb_code_before:proc
extern mxb_code_after:proc

.code

copy_slots macro
    x = 4
    repeat 14
        movups xmm4, xmmword ptr [rbx + FRAME_ARGS + x * 8]
        movups xmmword ptr [rsp + x * 8], xmm4
        x = x + 2
    endm
endm
load_registers macro
    movups xmm0, xmmword ptr [rbx + FRAME_XMM]
    movups xmm1, xmmword ptr [rbx + FRAME_XMM + 16]
    movups xmm2, xmmword ptr [rbx + FRAME_XMM + 32]
    movups xmm3, xmmword ptr [rbx + FRAME_XMM + 48]
    movups xmm4, xmmword ptr [rbx + FRAME_XMM + 64]
    movups xmm5, xmmword ptr [rbx + FRAME_XMM + 80]
    mov rcx, [rbx + FRAME_ARGS]
    mov rdx, [rbx + FRAME_ARGS + 8]
    mov r8, [rbx + FRAME_ARGS + 16]
    mov r9, [rbx + FRAME_ARGS + 24]
endm

; The door has pushed the number of the hook
entry proc frame
    .allocstack 8
    push rbx
    .pushreg rbx
    sub rsp, BELOW
    .allocstack BELOW
    .endprolog
    lea rbx, [rsp + SLOTS_OUT]
    movups xmmword ptr [rbx + FRAME_XMM], xmm0
    movups xmmword ptr [rbx + FRAME_XMM + 16], xmm1
    movups xmmword ptr [rbx + FRAME_XMM + 32], xmm2
    movups xmmword ptr [rbx + FRAME_XMM + 48], xmm3
    movups xmmword ptr [rbx + FRAME_XMM + 64], xmm4
    movups xmmword ptr [rbx + FRAME_XMM + 80], xmm5
    mov [rbx + FRAME_INT], rcx
    mov [rbx + FRAME_INT + 8], rdx
    mov [rbx + FRAME_INT + 16], r8
    mov [rbx + FRAME_INT + 24], r9
    mov [rbx + FRAME_RAX], rax
    mov [rbx + FRAME_R10], r10
    mov [rbx + FRAME_R11], r11
    movups xmmword ptr [rbx + FRAME_KEEP], xmm1
    movups xmmword ptr [rbx + FRAME_KEEP + 16], xmm2
    movups xmmword ptr [rbx + FRAME_KEEP + 32], xmm3
    movups xmmword ptr [rbx + FRAME_KEEP + 48], xmm4
    movups xmmword ptr [rbx + FRAME_KEEP + 64], xmm5
    lea rax, [rsp + ROOM]
    mov [rbx + FRAME_STACK], rax
    mov rax, [rsp + ROOM - 8]
    mov [rbx + FRAME_NUMBER], rax
    mov rcx, rbx
    call mxb_code_before        ; the function to call, or 0
    test rax, rax
    jz answered
    cmp qword ptr [rbx + FRAME_WATCH], 0
    je straight_on
    mov [rbx + FRAME_TARGET], rax
    copy_slots
    load_registers
    mov r10, [rbx + FRAME_R10]
    mov r11, [rbx + FRAME_R11]
    mov rax, [rbx + FRAME_RAX]
    call qword ptr [rbx + FRAME_TARGET]
    mov [rbx + FRAME_RESULT], rax
    movups xmmword ptr [rbx + FRAME_XMM0], xmm0
answered:
    mov rcx, rbx
    call mxb_code_after
    mov rcx, [rbx + FRAME_INT]
    mov rdx, [rbx + FRAME_INT + 8]
    mov r8, [rbx + FRAME_INT + 16]
    mov r9, [rbx + FRAME_INT + 24]
    mov r10, [rbx + FRAME_R10]
    mov r11, [rbx + FRAME_R11]
    movups xmm1, xmmword ptr [rbx + FRAME_KEEP]
    movups xmm2, xmmword ptr [rbx + FRAME_KEEP + 16]
    movups xmm3, xmmword ptr [rbx + FRAME_KEEP + 32]
    movups xmm4, xmmword ptr [rbx + FRAME_KEEP + 48]
    movups xmm5, xmmword ptr [rbx + FRAME_KEEP + 64]
    mov rax, [rbx + FRAME_RESULT]
    movups xmm0, xmmword ptr [rbx + FRAME_XMM0]
    add rsp, BELOW
    pop rbx
    lea rsp, [rsp + 8]
    ret
straight_on:                    ; nobody wants this call: everything as it came, and on into the function, which returns to the caller itself
    mov [rsp + ROOM - 8], rax   ; where the number of the hook was
    movups xmm0, xmmword ptr [rbx + FRAME_XMM]
    movups xmm1, xmmword ptr [rbx + FRAME_XMM + 16]
    movups xmm2, xmmword ptr [rbx + FRAME_XMM + 32]
    movups xmm3, xmmword ptr [rbx + FRAME_XMM + 48]
    movups xmm4, xmmword ptr [rbx + FRAME_XMM + 64]
    movups xmm5, xmmword ptr [rbx + FRAME_XMM + 80]
    mov rcx, [rbx + FRAME_INT]
    mov rdx, [rbx + FRAME_INT + 8]
    mov r8, [rbx + FRAME_INT + 16]
    mov r9, [rbx + FRAME_INT + 24]
    mov r10, [rbx + FRAME_R10]
    mov r11, [rbx + FRAME_R11]
    mov rax, [rbx + FRAME_RAX]
    add rsp, BELOW
    pop rbx
    lea rsp, [rsp + 8]
    jmp qword ptr [rsp - 8]
entry endp

; void mxb_code_call(void* function, Frame*)
public mxb_code_call
mxb_code_call proc frame
    push rbx
    .pushreg rbx
    sub rsp, SLOTS_OUT
    .allocstack SLOTS_OUT
    .endprolog
    mov rbx, rdx
    mov r11, rcx
    copy_slots
    load_registers
    xor eax, eax
    call r11
    mov [rbx + FRAME_RESULT], rax
    movups xmmword ptr [rbx + FRAME_XMM0], xmm0
    add rsp, SLOTS_OUT
    pop rbx
    ret
mxb_code_call endp

; Halfway through a function nothing is agreed on: every register can hold something, and the flags too. The door leaves room for the way on and pushes the
; number of the hook. The registers go into one MxRegisters (mxb.h), which rbp then points at; whatever is in there afterwards goes back.
extern mxb_code_inside:proc
REG_FLAGS    equ 128
REG_XMM      equ 144
REG_SIZE     equ 400
inside_entry proc frame
    .allocstack 8
    push rbp
    .pushreg rbp
    lea rsp, [rsp - REG_SIZE]   ; not sub: that would change the flags
    .allocstack REG_SIZE
    mov [rsp + 24], rbx
    .savereg rbx, 24
    mov [rsp + 48], rsi
    .savereg rsi, 48
    mov [rsp + 56], rdi
    .savereg rdi, 56
    mov [rsp + 96], r12
    .savereg r12, 96
    mov [rsp + 104], r13
    .savereg r13, 104
    mov [rsp + 112], r14
    .savereg r14, 112
    mov [rsp + 120], r15
    .savereg r15, 120
    mov rbp, rsp
    .setframe rbp, 0
    .endprolog
    mov [rbp], rax
    mov [rbp + 8], rcx
    mov [rbp + 16], rdx
    mov [rbp + 64], r8
    mov [rbp + 72], r9
    mov [rbp + 80], r10
    mov [rbp + 88], r11
    pushfq
    pop qword ptr [rbp + REG_FLAGS]
    lea rax, [rbp + REG_SIZE + 24]
    mov [rbp + 32], rax
    mov rax, [rbp + REG_SIZE]
    mov [rbp + 40], rax
    x = 0
    irp r, <xmm0, xmm1, xmm2, xmm3, xmm4, xmm5, xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, xmm14, xmm15>
        movups xmmword ptr [rbp + REG_XMM + x], r
        x = x + 16
    endm
    mov rcx, rbp
    mov rdx, [rbp + REG_SIZE + 8]
    lea r8, [rbp + REG_SIZE + 16]
    cld
    and rsp, -16                ; anything goes in the middle of a function
    sub rsp, 32
    call mxb_code_inside
    mov rsp, rbp
    x = 0
    irp r, <xmm0, xmm1, xmm2, xmm3, xmm4, xmm5, xmm6, xmm7, xmm8, xmm9, xmm10, xmm11, xmm12, xmm13, xmm14, xmm15>
        movups r, xmmword ptr [rbp + REG_XMM + x]
        x = x + 16
    endm
    mov rax, [rbp + 40]
    mov [rbp + REG_SIZE], rax
    mov rax, [rbp]
    mov rcx, [rbp + 8]
    mov rdx, [rbp + 16]
    mov rbx, [rbp + 24]
    mov rsi, [rbp + 48]
    mov rdi, [rbp + 56]
    mov r8, [rbp + 64]
    mov r9, [rbp + 72]
    mov r10, [rbp + 80]
    mov r11, [rbp + 88]
    mov r12, [rbp + 96]
    mov r13, [rbp + 104]
    mov r14, [rbp + 112]
    mov r15, [rbp + 120]
    push qword ptr [rbp + REG_FLAGS]
    popfq
    lea rsp, [rbp + REG_SIZE]
    pop rbp
    lea rsp, [rsp + 8]
    ret                         ; to the instructions that were here, and on into the function
inside_entry endp

; One little door for each hook: it only says which one it is.
public mxb_code_doors
align 16
mxb_code_doors label byte
n = 0
repeat 4096
    align 16
    push n
    jmp entry
    n = n + 1
endm
public mxb_inside_doors
align 16
mxb_inside_doors label byte
n = 0
repeat 4096
    align 16
    push rax
    push n
    jmp inside_entry
    n = n + 1
endm
end
