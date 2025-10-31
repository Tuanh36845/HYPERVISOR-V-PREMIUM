#pragma once
#include "vmm.h"

// Tìm NIC và đặt bẫy EPT trên MMIO BAR của nó.
NTSTATUS InitializeNicSpoofing(PVMM_PER_CORE_DATA PerCoreData);

// Xử lý EPT violation cho NIC.
BOOLEAN HandleNicEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs);
