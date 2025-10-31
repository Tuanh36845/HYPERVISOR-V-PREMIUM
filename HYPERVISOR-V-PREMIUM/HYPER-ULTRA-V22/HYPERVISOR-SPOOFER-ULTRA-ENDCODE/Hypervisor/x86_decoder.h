#pragma once
#include <ntifs.h>
#include "vmm.h" // Để dùng GUEST_REGS

// Enum for registers
typedef enum {
    REG_RAX, REG_RCX, REG_RDX, REG_RBX,
    REG_RSP, REG_RBP, REG_RSI, REG_RDI,
    REG_R8,  REG_R9,  REG_R10, REG_R11,
    REG_R12, REG_R13, REG_R14, REG_R15,
    REG_UNKNOWN
} Register;

// Enum for instruction types we care about
typedef enum {
    INSTR_MOV_RM_R,      // mov [mem], reg
    INSTR_MOV_R_RM,      // mov reg, [mem]  <-- MỚI
    INSTR_MOV_RM_IMM,    // mov [mem], imm32
    INSTR_UNKNOWN
} InstructionType;

// Struct to hold decoded instruction information
typedef struct _INSTRUCTION_INFO {
    InstructionType Type;
    ULONG Size; // Total size of the instruction in bytes
    union {
        struct {
            Register SourceReg;
        } MovRmR;
        struct {
            Register DestinationReg; // <-- MỚI
        } MovRRm;
        struct {
            ULONG ImmediateValue;
        } MovRmImm;
    };
} INSTRUCTION_INFO, *PINSTRUCTION_INFO;

/**
 * @brief Decodes an x86 instruction from guest memory.
 *
 * @param GuestPhysicalAddress The physical address of the instruction to decode.
 * @param Info Pointer to an INSTRUCTION_INFO struct to be filled.
 * @return TRUE if the instruction was successfully decoded, FALSE otherwise.
 */
BOOLEAN DecodeInstruction(ULONG64 GuestPhysicalAddress, PINSTRUCTION_INFO Info);
