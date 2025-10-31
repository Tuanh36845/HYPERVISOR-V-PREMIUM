#include <ntifs.h>
#include "nic_spoofer.h"
#include "pci.h"
#include "ept.h"
#include "util.h"
#include "x86_decoder.h"

// ... (macros, globals)

// Helper to get a pointer to the specified register in the GUEST_REGS struct
static PULONG_PTR GetRegisterPointer(GUEST_REGS* GuestRegs, Register Reg) {
    switch (Reg) {
        case REG_RAX: return &GuestRegs->Rax;
        case REG_RCX: return &GuestRegs->Rcx;
        case REG_RDX: return &GuestRegs->Rdx;
        case REG_RBX: return &GuestRegs->Rbx;
        // ... add other registers as needed
        default: return NULL;
    }
}


BOOLEAN HandleNicEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs) {
    ULONG offset = (ULONG)(GuestPhysicalAddress - g_NicAddress.MmioBase.QuadPart);

    if (offset < g_NicAddress.MacRegisterOffset || offset >= (g_NicAddress.MacRegisterOffset + 6)) {
        return FALSE;
    }

    INSTRUCTION_INFO instr_info;
    if (!DecodeInstruction(GuestRegs->Rip, &instr_info)) {
        HYPERVISOR_LOG("NIC: Failed to decode instruction at RIP %llx", GuestRegs->Rip);
        return FALSE;
    }

    // SỬA LỖI: Bây giờ chúng ta có thể xử lý INSTR_MOV_R_RM một cách chính xác
    if (instr_info.Type == INSTR_MOV_R_RM) {
        PULONG_PTR target_reg = GetRegisterPointer(GuestRegs, instr_info.MovRRm.DestinationReg);
        if (target_reg) {
            // Xác định xem driver đang đọc phần thấp hay phần cao của MAC
            if (offset == g_NicAddress.MacRegisterOffset) { // Phần thấp (4 byte)
                *target_reg = *(PULONG)&g_spoofed_mac[0];
                HYPERVISOR_LOG("Spoofed MAC low part into register %d", instr_info.MovRRm.DestinationReg);
            }
            else if (offset == g_NicAddress.MacRegisterOffset + 4) { // Phần cao (2 byte)
                // Đọc 2 byte cuối, giữ lại các byte cao của thanh ghi
                *target_reg = (*target_reg & 0xFFFF0000) | *(PUSHORT)&g_spoofed_mac[4];
                HYPERVISOR_LOG("Spoofed MAC high part into register %d", instr_info.MovRRm.DestinationReg);
            }

            // Bỏ qua lệnh gốc
            GuestRegs->Rip += instr_info.Size;
            return TRUE; // Đã xử lý
        }
    }

    HYPERVISOR_LOG("NIC: Unhandled instruction type (%d) for MAC address read.", instr_info.Type);
    return FALSE;
}

// Thêm vào Hypervisor.vcxproj
// <ClCompile Include="x86_decoder.cpp" />
// <ClInclude Include="x86_decoder.h" />
