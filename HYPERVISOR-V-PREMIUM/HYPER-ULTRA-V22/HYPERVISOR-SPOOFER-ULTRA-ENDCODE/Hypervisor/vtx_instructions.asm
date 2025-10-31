.code

; =======================================================================================
; VmxVmLaunch - Wrapper for the VMLaunch instruction
; Returns 0 on success, 1 on failure (via CF), 2 on failure (via ZF)
; =======================================================================================
VmxVmLaunch PROC
    vmlaunch

    ; If vmlaunch succeeds, execution does not continue here.
    ; If it fails, it returns to the instruction after vmlaunch.

    jc  VmxLaunch_Failure_CF  ; Jump if Carry Flag is 1 (failure)
    jz  VmxLaunch_Failure_ZF  ; Jump if Zero Flag is 1 (failure)

VmxLaunch_Success:
    xor rax, rax              ; Return 0 for success
    ret

VmxLaunch_Failure_CF:
    mov rax, 1                ; Return 1 for failure (CF=1)
    ret

VmxLaunch_Failure_ZF:
    mov rax, 2                ; Return 2 for failure (ZF=1)
    ret
VmxVmLaunch ENDP


; =======================================================================================
; VmExitHandler - Entry point for all VM-Exits
; =======================================================================================
EXTERN VmExitHandlerC : PROC  ; External C++ handler

VmExitHandler PROC
    ; Save all general-purpose registers
    push    rax
    push    rbx
    push    rcx
    push    rdx
    push    rbp
    push    rsi
    push    rdi
    push    r8
    push    r9
    push    r10
    push    r11
    push    r12
    push    r13
    push    r14
    push    r15

    ; Pass the pointer to the saved registers as an argument to the C function
    mov     rcx, rsp
    call    VmExitHandlerC

    ; Restore all general-purpose registers
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     r11
    pop     r10
    pop     r9
    pop     r8
    pop     rdi
    pop     rsi
    pop     rbp
    pop     rdx
    pop     rcx
    pop     rbx
    pop     rax

    ; Resume the guest execution
    vmresume
VmExitHandler ENDP


; =======================================================================================
; Helper functions to read segment and table registers
; =======================================================================================
AsmReadCs PROC
    mov ax, cs
    ret
AsmReadCs ENDP

AsmReadDs PROC
    mov ax, ds
    ret
AsmReadDs ENDP

AsmReadEs PROC
    mov ax, es
    ret
AsmReadEs ENDP

AsmReadSs PROC
    mov ax, ss
    ret
AsmReadSs ENDP

AsmReadFs PROC
    mov ax, fs
    ret
AsmReadFs ENDP

AsmReadGs PROC
    mov ax, gs
    ret
AsmReadGs ENDP

AsmReadTr PROC
    str ax
    ret
AsmReadTr ENDP

AsmReadLdtr PROC
    sldt ax
    ret
AsmReadLdtr ENDP

AsmReadGdtr PROC
    sgdt fword ptr [rcx]
    ret
AsmReadGdtr ENDP

AsmReadIdtr PROC
    sidt fword ptr [rcx]
    ret
AsmReadIdtr ENDP

end
