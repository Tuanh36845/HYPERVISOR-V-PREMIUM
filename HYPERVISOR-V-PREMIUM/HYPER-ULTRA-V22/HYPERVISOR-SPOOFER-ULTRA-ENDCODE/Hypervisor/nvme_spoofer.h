#pragma once
#include "vmm.h"

// =======================================================================================
// NVMe Structures (Simplified from NVMe Specification)
// =======================================================================================
#pragma pack(push, 1)
// Cấu trúc Identify Controller
struct NVME_IDENTIFY_CONTROLLER {
    USHORT VendorID;
    USHORT SubsystemVendorID;
    UCHAR SerialNumber[20];
    UCHAR ModelNumber[40];
    UCHAR FirmwareRevision[8];
    // ... và nhiều trường khác
};
#pragma pack(pop)

// =======================================================================================
// Function Prototypes
// =======================================================================================

// Tìm kiếm các thiết bị NVMe và thiết lập bẫy EPT trên MMIO BARs của chúng.
NTSTATUS InitializeNvmeSpoofing(PVMM_PER_CORE_DATA PerCoreData);

// Xử lý một EPT violation. Trả về TRUE nếu nó đã xử lý vi phạm.
BOOLEAN HandleNvmeEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs);
