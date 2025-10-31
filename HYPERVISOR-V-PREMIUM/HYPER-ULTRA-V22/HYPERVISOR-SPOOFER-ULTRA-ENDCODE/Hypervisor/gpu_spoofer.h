#pragma once
#include "vmm.h"

// THÊM MỚI: Khởi tạo
NTSTATUS InitializeGpuSpoofing();

// SỬA LỖI: Cập nhật prototype để khớp với vm_launch
BOOLEAN HandleGpuEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs);

// SỬA LỖI: Đổi prototype để khớp với trình xử lý I/O
void HandleIoPortAccess(GUEST_REGS* GuestRegs, ULONG ExitQualification);