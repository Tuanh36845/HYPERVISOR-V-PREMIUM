#include "x86_decoder.h"
#include "vmm.h" // For ReadGuestPhysicalMemory

// Helper to get register from ModR/M byte's reg field
static Register GetRegisterFromModRm(UCHAR mod_rm_byte) {
    UCHAR reg_field = (mod_rm_byte >> 3) & 0x07;
    switch (reg_field) {
        case 0: return REG_RAX;
        case 1: return REG_RCX;
        case 2: return REG_RDX;
        case 3: return REG_RBX;
        case 4: return REG_RSP;
        case 5: return REG_RBP;
        case 6: return REG_RSI;
        case 7: return REG_RDI;
        default: return REG_UNKNOWN;
    }
}

BOOLEAN DecodeInstruction(ULONG64 GuestPhysicalAddress, PINSTRUCTION_INFO Info) {
    UCHAR instr_bytes[15]; // Max instruction length is 15 bytes
    if (!ReadGuestPhysicalMemory(GuestPhysicalAddress, instr_bytes, sizeof(instr_bytes))) {
        return FALSE;
    }

    RtlZeroMemory(Info, sizeof(INSTRUCTION_INFO));
    UCHAR opcode = instr_bytes[0];
    ULONG current_offset = 1;

    // Check for REX prefix (for 64-bit registers, not fully handled here but good practice)
    if (opcode >= 0x40 && opcode <= 0x4F) {
        // Simple handling: just skip the REX prefix for now.
        opcode = instr_bytes[current_offset];
        current_offset++;
    }

    switch (opcode) {
        // Case 1: mov r/m32, r32 (e.g., mov [edi+0x10], eax)
        case 0x89:
        {
            Info->Type = INSTR_MOV_RM_R;
            UCHAR mod_rm = instr_bytes[current_offset];
            current_offset++;

            Info->MovRmR.SourceReg = GetRegisterFromModRm(mod_rm);

            // Calculate instruction size based on ModR/M addressing
            UCHAR mod = (mod_rm >> 6) & 0x03;
            UCHAR rm = mod_rm & 0x07;

            // disp8
            if (mod == 1) current_offset += 1;
            // disp32
            else if (mod == 2) current_offset += 4;
            // SIB byte
            if (rm == 4) current_offset += 1;
            // Special case for [imm32]
            if (mod == 0 && rm == 5) current_offset += 4;

            Info->Size = current_offset;
            return TRUE;
        }

        // Case 3: mov r32, r/m32 (e.g., mov eax, [edi+0x10])
        case 0x8B:
        {
            Info->Type = INSTR_MOV_R_RM;
            UCHAR mod_rm = instr_bytes[current_offset];
            current_offset++;

            Info->MovRRm.DestinationReg = GetRegisterFromModRm(mod_rm);

            // Calculate instruction size (same logic as 0x89)
            UCHAR mod = (mod_rm >> 6) & 0x03;
            UCHAR rm = mod_rm & 0x07;
            if (mod == 1) current_offset += 1;
            else if (mod == 2) current_offset += 4;
            if (rm == 4) current_offset += 1;
            if (mod == 0 && rm == 5) current_offset += 4;

            Info->Size = current_offset;
            return TRUE;
        }

        // Case 2: mov r/m32, imm32 (e.g., mov [eax], 0xDEADBEEF)
        case 0xC7:
        {
            Info->Type = INSTR_MOV_RM_IMM;
            UCHAR mod_rm = instr_bytes[current_offset];
            current_offset++;

            // Calculate instruction size based on ModR/M (same as above)
            UCHAR mod = (mod_rm >> 6) & 0x03;
            UCHAR rm = mod_rm & 0x07;

            // disp8
            if (mod == 1) current_offset += 1;
            // disp32
            else if (mod == 2) current_offset += 4;
            // SIB byte
            if (rm == 4) current_offset += 1;
            // Special case for [imm32]
            if (mod == 0 && rm == 5) current_offset += 4;

            // The immediate value follows the ModR/M and displacement
            Info->MovRmImm.ImmediateValue = *(ULONG*)&instr_bytes[current_offset];
            current_offset += 4; // Add size of immediate

            Info->Size = current_offset;
            return TRUE;
        }

        default:
        {
            Info->Type = INSTR_UNKNOWN;
            return FALSE;
        }
    }
}
