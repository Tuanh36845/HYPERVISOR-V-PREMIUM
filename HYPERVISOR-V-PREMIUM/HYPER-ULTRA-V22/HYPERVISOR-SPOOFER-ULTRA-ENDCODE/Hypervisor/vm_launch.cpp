#include <ntifs.h>
#include "vmm.h"
#include "vtx.h"
#include "ept.h"
#include "x86_decoder.h"
#include "nvme_spoofer.h"
#include "nic_spoofer.h"
#include "gpu_spoofer.h"
#include "edid_spoofer.h"

// External assembly functions
extern "C" void VmxVmExitHandler(void);
extern "C" void AsmVmResume(void);
extern "C" UINT64 AsmReadRflags(void);

// Per-Core VMM data
static PVMM_PER_CORE_DATA g_PerCoreData = NULL;

/**
 * @brief Handles a VM exit. This is the main C++ handler called from the assembly stub.
 */
void VmExitHandlerC(GUEST_REGS* GuestRegs) {
    PVMM_PER_CORE_DATA PerCoreData = (PVMM_PER_CORE_DATA)g_PerCoreData; // Assuming this global gets set correctly
    ULONG exit_reason = 0;
    VmRead(VM_EXIT_REASON, &exit_reason);
    
    // THÊM MỚI: Cần con trỏ VmmStack cho hàm xử lý EDID
    PVOID vmmStack = (PVOID)((ULONG_PTR)PerCoreData - (VMM_STACK_SIZE * KeGetCurrentProcessorNumber()));
    
    // SỬA LỖI: Logic xử lý skip instruction
    BOOLEAN skip_instruction = TRUE;

    switch (exit_reason & 0xFFFF) {
        case EXIT_REASON_EPT_VIOLATION: {
            ULONG64 guest_phys_addr = 0;
            VmRead(GUEST_PHYSICAL_ADDRESS, &guest_phys_addr);

            // SỬA LỖI: Chain of responsibility
            if (HandleEdidEptViolation(guest_phys_addr, GuestRegs, vmmStack)) {
                skip_instruction = TRUE; // EDID đã mô phỏng, skip
            }
            else if (HandleNvmeEptViolation(guest_phys_addr, GuestRegs)) {
                skip_instruction = FALSE; // NVMe yêu cầu chạy lại lệnh
            }
            else if (HandleNicEptViolation(guest_phys_addr, GuestRegs)) {
                skip_instruction = TRUE; // NIC đã mô phỏng, skip
            }
            else if (HandleGpuEptViolation(guest_phys_addr, GuestRegs)) {
                skip_instruction = TRUE; // GPU (nếu có)
            }
            else {
                KdPrint(("[-] Unhandled EPT violation at GPA: 0x%llX\n", guest_phys_addr));
                skip_instruction = TRUE; // Skip để tránh lặp vô hạn
            }
            break;
        }

        case EXIT_REASON_IO_INSTRUCTION: {
            ULONG exit_qualification = 0;
            VmRead(EXIT_QUALIFICATION, &exit_qualification);
            
            // SỬA LỖI: Gọi hàm xử lý GPU/IO
            HandleIoPortAccess(GuestRegs, exit_qualification);
            
            skip_instruction = TRUE; // Đã mô phỏng, skip
            break;
        }

// Hàm tiện ích để tiêm lỗi #GP
void VmInjectGeneralProtectionFault(void) {
    VM_EXIT_INTR_INFO intr_info = { 0 };
    intr_info.Fields.Valid = 1;
    intr_info.Fields.InterruptionType = INTERRUPT_TYPE_HARDWARE_EXCEPTION;
    intr_info.Fields.Vector = EXCEPTION_VECTOR_GENERAL_PROTECTION;
    intr_info.Fields.DeliverErrorCode = 1; // #GP pushes an error code
    VmWrite(VM_ENTRY_INTR_INFO_FIELD, intr_info.All);
}


/**
 * @brief Handles a VM exit. This is the main C++ handler called from the assembly stub.
 */
void VmExitHandlerC(GUEST_REGS* GuestRegs) {
// ...
        case EXIT_REASON_EXECUTE_CPUID: {
            int cpu_info[4];
            __cpuidex(cpu_info, (int)GuestRegs->Rax, (int)GuestRegs->Rcx);

            if (GuestRegs->Rax == 1) {
                // SỬA LỖI: Luôn xóa bit Hypervisor Present
                cpu_info[2] &= ~(1 << 31);
            } else if (GuestRegs->Rax >= 0x40000000 && GuestRegs->Rax <= 0x400000FF) {
                // SỬA LỖI: Trả về 0 cho toàn bộ dải hypervisor, không để lại dấu vết
                cpu_info[0] = 0;
                cpu_info[1] = 0;
                cpu_info[2] = 0;
                cpu_info[3] = 0;
            }

            GuestRegs->Rax = cpu_info[0];
            GuestRegs->Rbx = cpu_info[1];
            GuestRegs->Rcx = cpu_info[2];
            GuestRegs->Rdx = cpu_info[3];
            
            skip_instruction = TRUE;
            break;
        }

        case EXIT_REASON_RDMSR: {
            if (GuestRegs->Rcx == IA32_FEATURE_CONTROL) {
                HYPERVISOR_LOG("Blocked RDMSR from IA32_FEATURE_CONTROL. Injecting #GP.");
                VmInjectGeneralProtectionFault();
                // Khi tiêm lỗi, chúng ta không tự tăng RIP.
                skip_instruction = FALSE;
            } else {
                // Cho phép đọc các MSR khác
                ULONG64 msr_value = __readmsr((ULONG)GuestRegs->Rcx);
                GuestRegs->Rax = msr_value & 0xFFFFFFFF;
                GuestRegs->Rdx = msr_value >> 32;
                skip_instruction = TRUE;
            }
            break;
        }

        // Add other exit reasons as needed (e.g., IO_INSTRUCTION, RDMSR, WRMSR)

        default: {
            KdPrint(("[-] Unhandled VM exit reason: %lu\n", exit_reason));
            skip_instruction = TRUE;
            break;
        }
    }

    // SỬA LỖI: Chỉ advance RIP nếu được yêu cầu
    if (skip_instruction) {
        ULONG instruction_length = 0;
        VmRead(VM_EXIT_INSTRUCTION_LEN, &instruction_length);
        GuestRegs->Rip += instruction_length;
    }

    AsmVmResume();
}

/**
 * @brief Prepares and launches the VM on the current core.
 */
// SỬA LỖI: Sửa prototype để khớp với vm_launch.h và main.cpp
BOOLEAN LaunchVm(PVMM_PER_CORE_DATA PerCoreData) {
    if (!PerCoreData) return FALSE;

    ULONG processor_number = KeGetCurrentProcessorNumber();
    g_PerCoreData = PerCoreData; // Set global for the handler
    
    // THÊM MỚI: Khởi tạo EPT
    if(!NT_SUCCESS(EptInitialize(&PerCoreData->EptState))) {
        HYPERVISOR_ERROR("Failed to initialize EPT for core %lu", processor_number);
        return FALSE;
    }

    // Allocate I/O Bitmaps
    PerCoreData->IoBitmapA = MmAllocateContiguousMemory(PAGE_SIZE, &PerCoreData->IoBitmapAPa);
    PerCoreData->IoBitmapB = MmAllocateContiguousMemory(PAGE_SIZE, &PerCoreData->IoBitmapBPa);
    if (!PerCoreData->IoBitmapA || !PerCoreData->IoBitmapB) {
        KdPrint(("[-] Failed to allocate I/O bitmaps for core %lu\n", processor_number));
        if(PerCoreData->IoBitmapA) MmFreeContiguousMemory(PerCoreData->IoBitmapA);
        if(PerCoreData->IoBitmapB) MmFreeContiguousMemory(PerCoreData->IoBitmapB);
        EptTeardown(&PerCoreData->EptState);
        return FALSE;
    }
    RtlZeroMemory(PerCoreData->IoBitmapA, PAGE_SIZE);
    RtlZeroMemory(PerCoreData->IoBitmapB, PAGE_SIZE);

    // Set the bits for the I/O ports we want to trap (0xCF8 and 0xCFC)
    PUCHAR bitmapA = (PUCHAR)PerCoreData->IoBitmapA;
    bitmapA[0x19F] |= (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3); // For 0xCF8-0xCFB
    bitmapA[0x19F] |= (1 << 4) | (1 << 5) | (1 << 6) | (1 << 7); // For 0xCFC-0xCFF

    // Enable I/O bitmap, CPUID exiting, and MSR bitmaps in VMCS
    ULONG cpu_based_vm_exec_control = 0;
    VmRead(CPU_BASED_VM_EXEC_CONTROL, &cpu_based_vm_exec_control);
    cpu_based_vm_exec_control |= CPU_BASED_ACTIVATE_IO_BITMAP;
    cpu_based_vm_exec_control |= CPU_BASED_CPUID_EXITING;
    cpu_based_vm_exec_control |= CPU_BASED_USE_MSR_BITMAPS; // SỬA LỖI: Kích hoạt bẫy MSR
    VmWrite(CPU_BASED_VM_EXEC_CONTROL, cpu_based_vm_exec_control);

    VmWrite(IO_BITMAP_A, PerCoreData->IoBitmapAPa.QuadPart);
    VmWrite(IO_BITMAP_B, PerCoreData->IoBitmapBPa.QuadPart);

    // SỬA LỖI: Cấp phát và thiết lập MSR Bitmaps
    PerCoreData->MsrBitmap = MmAllocateContiguousMemory(PAGE_SIZE, &PerCoreData->MsrBitmapPa);
    if (!PerCoreData->MsrBitmap) {
        HYPERVISOR_ERROR("Failed to allocate MSR bitmap for core %lu", processor_number);
        MmFreeContiguousMemory(PerCoreData->IoBitmapA);
        MmFreeContiguousMemory(PerCoreData->IoBitmapB);
        EptTeardown(&PerCoreData->EptState);
        return FALSE;
    }
    RtlZeroMemory(PerCoreData->MsrBitmap, PAGE_SIZE);

    // Bẫy RDMSR cho IA32_FEATURE_CONTROL (MSR 0x3A)
    PUCHAR read_bitmap = (PUCHAR)PerCoreData->MsrBitmap;
    read_bitmap[0x3A / 8] |= (1 << (0x3A % 8));

    VmWrite(MSR_BITMAP, PerCoreData->MsrBitmapPa.QuadPart);


    // ... (rest of VM launch logic: VMXON, VMCS setup, etc.) ...
    
    // THÊM MỚI: Viết EPT Pointer vào VMCS
    VmWrite(EPT_POINTER, PerCoreData->EptState.Pml4Pa.QuadPart | ...);


    // Set up the guest state in VMCS
    // ...

    // Set up the host state in VMCS
    VmWrite(HOST_CR3, __readcr3());
    VmWrite(HOST_RSP, (ULONG64)PerCoreData + VMM_STACK_SIZE);
    VmWrite(HOST_RIP, (ULONG64)VmxVmExitHandler);
    // ...

    // Launch the VM
    if (AsmVmLaunch() != 0) {
        HYPERVISOR_ERROR("VMLAUNCH failed on core %lu", processor_number);
        // SỬA LỖI: Dọn dẹp tài nguyên nếu launch thất bại
        MmFreeContiguousMemory(PerCoreData->MsrBitmap);
        MmFreeContiguousMemory(PerCoreData->IoBitmapA);
        MmFreeContiguousMemory(PerCoreData->IoBitmapB);
        EptTeardown(&PerCoreData->EptState);
        return FALSE;
    }

    return TRUE;
}