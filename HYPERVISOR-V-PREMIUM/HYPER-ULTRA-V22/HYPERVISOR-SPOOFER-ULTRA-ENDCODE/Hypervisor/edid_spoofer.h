#pragma once
#include "vmm.h"

// GỠ BỎ: Toàn bộ state machine I2C không còn cần thiết cho kiến trúc EPT hook mới.

// SỬA LỖI: Cập nhật prototype
NTSTATUS InitializeEdidSpoofing(PVMM_PER_CORE_DATA PerCoreData);
BOOLEAN HandleEdidEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs, PVOID VmmStack);