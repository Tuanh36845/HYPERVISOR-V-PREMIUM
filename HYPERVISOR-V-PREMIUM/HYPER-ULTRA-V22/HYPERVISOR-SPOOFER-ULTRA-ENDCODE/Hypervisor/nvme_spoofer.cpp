#include <ntifs.h>
#include "nvme_spoofer.h"
#include "pci.h"
#include "ept.h"
#include "vmm.h" // Needed for g_SpoofConfig

// Forward declaration for logging
#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "[SPOOFER-NVME] " format "\n", ##__VA_ARGS__)

// Data structure to hold information about a single NVMe queue
typedef struct _NVME_QUEUE {
    PHYSICAL_ADDRESS BasePa; // Physical address of the queue's backing memory
    PVOID BaseVa;            // Virtual address of the same memory
    USHORT Size;             // Number of entries in the queue
    USHORT Head;             // Current head pointer
    USHORT Tail;             // Current tail pointer
} NVME_QUEUE, *PNVME_QUEUE;


// Data structure to hold all relevant information for a single NVMe device we are spoofing
typedef struct _TRACKED_NVME_DEVICE {
    LIST_ENTRY Link;
    PPCI_DEVICE_OBJECT PciDevice;
    PHYSICAL_ADDRESS MmioBase;
    ULONG MmioSize;
    NVME_QUEUE AdminSQ; // Admin Submission Queue
    NVME_QUEUE AdminCQ; // Admin Completion Queue
} TRACKED_NVME_DEVICE, *PTRACKED_NVME_DEVICE;

// Globals
static LIST_ENTRY g_TrackedNvmeDevices;
static KSPIN_LOCK g_NvmeDeviceListLock;

// ... (macros, device tracking structs, NVMe command structs) ...

// =======================================================================================
// Main Initialization Function
// =======================================================================================
NTSTATUS InitializeNvmeSpoofing(PVMM_PER_CORE_DATA PerCoreData) {
    // ... (logic quét PCI và đặt bẫy EPT không đổi) ...
}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
// EPT Violation Handler for NVMe
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
BOOLEAN HandleNvmeEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs) {
    // ... (logic tìm thiết bị mục tiêu không đổi) ...
    if (!targetDevice) return FALSE;

    ULONG offset = GuestPhysicalAddress - targetDevice->MmioBase.QuadPart;
    if (offset == 0x1000) { // Giả sử SQ0 Tail Doorbell
        USHORT old_tail;
        // SỬA LỖI: Đọc giá trị tail hiện tại từ bộ nhớ của guest TRƯỚC KHI nó bị ghi đè.
        if (!ReadGuestPhysicalMemory(GuestPhysicalAddress, &old_tail, sizeof(old_tail))) {
            HYPERVISOR_LOG("Failed to read old SQ tail value.");
            return FALSE; // Không thể tiếp tục một cách an toàn
        }

        // SỬA LỖI: Sử dụng bộ giải mã để lấy giá trị `new_tail` một cách chính xác
        INSTRUCTION_INFO instr_info;
        if (!DecodeInstruction(GuestRegs->Rip, &instr_info)) {
            HYPERVISOR_LOG("NVMe: Failed to decode instruction at RIP %llx", GuestRegs->Rip);
            return FALSE;
        }

        USHORT new_tail;
        if (instr_info.Type == INSTR_MOV_RM_IMM) {
            new_tail = (USHORT)instr_info.MovRmImm.ImmediateValue;
        } else if (instr_info.Type == INSTR_MOV_RM_R) {
            // Cần một hàm để lấy giá trị từ thanh ghi được giải mã
            // Để đơn giản, chúng ta sẽ chỉ xử lý RAX ở đây, nhưng cấu trúc đã sẵn sàng
            if (instr_info.MovRmR.SourceReg == REG_RAX) {
                 new_tail = (USHORT)GuestRegs->Rax;
            } else {
                 HYPERVISOR_LOG("NVMe: Unhandled source register for MOV.");
                 return FALSE;
            }
        } else {
            HYPERVISOR_LOG("NVMe: Unhandled instruction type.");
            return FALSE;
        }

        for (USHORT entry = old_tail; entry != new_tail; entry = (entry + 1) % 4096 /*QUEUE_SIZE*/) {
            PHYSICAL_ADDRESS command_pa;
            command_pa.QuadPart = targetDevice->AdminSQ.BasePa.QuadPart + entry * sizeof(NVME_COMMAND);

            NVME_COMMAND command;
            if (!ReadGuestPhysicalMemory(command_pa, &command, sizeof(command))) continue;

            if (command.Opcode == NVME_ADMIN_COMMAND_IDENTIFY && (command.Cdw10 & 0xFF) == NVME_IDENTIFY_CNS_CONTROLLER) {
                PHYSICAL_ADDRESS data_pa;
                data_pa.QuadPart = command.Dptr.Prp.Prp1;
                if (data_pa.QuadPart == 0) continue;

                NVME_IDENTIFY_CONTROLLER spoofed_data = { 0 };
                // Use the dynamic serial from the NVRAM data
                if (g_IsSpoofDataReady && g_SpoofData.DiskSerial[0] != 0) {
                    RtlCopyMemory(spoofed_data.SerialNumber, g_SpoofData.DiskSerial, sizeof(g_SpoofData.DiskSerial));
                } else {
                    RtlCopyMemory(spoofed_data.SerialNumber, "DefaultStaticSerial", 20); // Fallback if NVRAM data is not available
                }
                RtlCopyMemory(spoofed_data.ModelNumber, "Spoofed NVMe Model", 40);
                spoofed_data.VendorID = 0x144D;

                if (!WriteGuestPhysicalMemory(data_pa, &spoofed_data, sizeof(spoofed_data))) {
                    HYPERVISOR_LOG("Failed to write spoofed NVMe data to guest memory.");
                    continue;
                }

                // ... (Logic mô phỏng completion queue entry)

                return TRUE;
            }
        }
    }

    return FALSE;
}
