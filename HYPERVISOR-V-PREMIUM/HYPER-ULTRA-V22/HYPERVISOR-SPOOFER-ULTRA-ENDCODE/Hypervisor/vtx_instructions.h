#pragma once

// =======================================================================================
// VMCS Field Encodings (Ref: Intel SDM Vol 3C, Appendix A)
// =======================================================================================

enum VmcsField {
    // --- Control Fields ---
    PIN_BASED_VM_EXEC_CONTROL = 0x00004000,
    CPU_BASED_VM_EXEC_CONTROL = 0x00004002,
    VM_EXIT_CONTROLS = 0x0000400C,
    VM_ENTRY_CONTROLS = 0x00004012,

    // --- Guest-State Fields ---
    GUEST_ES_SELECTOR = 0x00000800,
    GUEST_CS_SELECTOR = 0x00000802,
    GUEST_SS_SELECTOR = 0x00000804,
    GUEST_DS_SELECTOR = 0x00000806,
    GUEST_FS_SELECTOR = 0x00000808,
    GUEST_GS_SELECTOR = 0x0000080A,
    GUEST_LDTR_SELECTOR = 0x0000080C,
    GUEST_TR_SELECTOR = 0x0000080E,

    GUEST_ES_BASE = 0x00006806,
    GUEST_CS_BASE = 0x00006808,
    GUEST_SS_BASE = 0x0000680A,
    GUEST_DS_BASE = 0x0000680C,
    GUEST_FS_BASE = 0x0000680E,
    GUEST_GS_BASE = 0x00006810,
    GUEST_LDTR_BASE = 0x00006812,
    GUEST_TR_BASE = 0x00006814,
    GUEST_GDTR_BASE = 0x00006816,
    GUEST_IDTR_BASE = 0x00006818,

    GUEST_ES_LIMIT = 0x00004800,
    GUEST_CS_LIMIT = 0x00004802,
    GUEST_SS_LIMIT = 0x00004804,
    GUEST_DS_LIMIT = 0x00004806,
    GUEST_FS_LIMIT = 0x00004808,
    GUEST_GS_LIMIT = 0x0000480A,
    GUEST_LDTR_LIMIT = 0x0000480C,
    GUEST_TR_LIMIT = 0x0000480E,
    GUEST_GDTR_LIMIT = 0x00004810,
    GUEST_IDTR_LIMIT = 0x00004812,

    GUEST_ES_AR_BYTES = 0x00004814,
    GUEST_CS_AR_BYTES = 0x00004816,
    GUEST_SS_AR_BYTES = 0x00004818,
    GUEST_DS_AR_BYTES = 0x0000481A,
    GUEST_FS_AR_BYTES = 0x0000481C,
    GUEST_GS_AR_BYTES = 0x0000481E,
    GUEST_LDTR_AR_BYTES = 0x00004820,
    GUEST_TR_AR_BYTES = 0x00004822,

    GUEST_CR0 = 0x00006800,
    GUEST_CR3 = 0x00006802,
    GUEST_CR4 = 0x00006804,
    GUEST_DR7 = 0x0000681A,
    GUEST_RSP = 0x0000681C,
    GUEST_RIP = 0x0000681E,
    GUEST_RFLAGS = 0x00006820,

    // --- Host-State Fields ---
    HOST_ES_SELECTOR = 0x00000C00,
    HOST_CS_SELECTOR = 0x00000C02,
    HOST_SS_SELECTOR = 0x00000C04,
    HOST_DS_SELECTOR = 0x00000C06,
    HOST_FS_SELECTOR = 0x00000C08,
    HOST_GS_SELECTOR = 0x00000C0A,
    HOST_TR_SELECTOR = 0x00000C0C,

    HOST_FS_BASE = 0x00006C06,
    HOST_GS_BASE = 0x00006C08,
    HOST_TR_BASE = 0x00006C0A,
    HOST_GDTR_BASE = 0x00006C0C,
    HOST_IDTR_BASE = 0x00006C0E,

    HOST_CR0 = 0x00006C00,
    HOST_CR3 = 0x00006C02,
    HOST_CR4 = 0x00006C04,
    HOST_RSP = 0x00006C14,
    HOST_RIP = 0x00006C16,

    // --- Read-Only Data Fields ---
    VM_INSTRUCTION_ERROR = 0x00004400,
    VM_EXIT_REASON = 0x00004402,
};

// =======================================================================================
// Assembly function prototypes
// =======================================================================================
extern "C" {
    // Hàm thực thi VMLaunch và trả về trạng thái
    int VmxVmLaunch();

    // Hàm đọc giá trị của các thanh ghi segment
    USHORT AsmReadCs();
    USHORT AsmReadDs();
    USHORT AsmReadEs();
    USHORT AsmReadSs();
    USHORT AsmReadFs();
    USHORT AsmReadGs();
    USHORT AsmReadTr();
    USHORT AsmReadLdtr();

    // Hàm đọc GDT và IDT
    void AsmReadGdtr(void* Gdtr);
    void AsmReadIdtr(void* Idtr);
}
