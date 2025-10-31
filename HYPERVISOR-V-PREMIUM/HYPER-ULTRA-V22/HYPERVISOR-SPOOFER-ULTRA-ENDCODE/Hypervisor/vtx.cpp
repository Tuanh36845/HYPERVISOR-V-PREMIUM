#include <ntifs.h>
#include <intrin.h>
#include "vtx.h"

// Macro helper for logging from this file
#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL, "[Hypervisor-V::VTX] " format "\n", ##__VA_ARGS__)
#define HYPERVISOR_ERROR(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "[Hypervisor-V::VTX] ERROR: " format "\n", ##__VA_ARGS__)

// THÊM MỚI: Triển khai hàm còn thiếu
bool IsIntelCpu() {
    int cpuInfo[4];
    __cpuid(cpuInfo, 0);
    // "GenuineIntel"
    if (cpuInfo[1] == 0x756E6547 && cpuInfo[3] == 0x49656E69 && cpuInfo[2] == 0x6C65746E) {
        return true;
    }
    return false;
}

// =======================================================================================
// VTX Activation and Deactivation
// =======================================================================================

/**
 * @brief Kích hoạt chế độ VMX trên bộ xử lý hiện tại.
 * @param PerCoreData Con trỏ đến dữ liệu VMM cho lõi hiện tại.
 */
NTSTATUS Vmxon(PVMM_PER_CORE_DATA PerCoreData) {
    if (!IsIntelCpu()) {
        return STATUS_NOT_SUPPORTED;
    }

    // 1. Kiểm tra IA32_FEATURE_CONTROL MSR
    VmxFeatureControlMsr featureControl = { .All = __readmsr(IA32_FEATURE_CONTROL) };
    if (!featureControl.Fields.Lock) {
        featureControl.Fields.EnableVmxOutsideSmx = 1;
        featureControl.Fields.Lock = 1;
        __writemsr(IA32_FEATURE_CONTROL, featureControl.All);
    } else if (!featureControl.Fields.EnableVmxOutsideSmx) {
        HYPERVISOR_ERROR("VMX is locked and disabled in BIOS. Cannot enable.");
        return STATUS_E_CANT_HOLDRW;
    }

    // 2. Bật bit VMXE (Virtual Machine Extensions Enable) trong CR4
    ULONG64 cr4 = __readcr4();
    cr4 |= (1ULL << 13);
    __writecr4(cr4);

    // 3. Phân bổ vùng nhớ cho VMXON (4KB aligned)
    VmxBasicMsr vmxBasic = { .All = __readmsr(IA32_VMX_BASIC) };
    PerCoreData->VmxonRegion = MmAllocateContiguousMemory(PAGE_SIZE, &PerCoreData->VmxonRegionPa);
    if (!PerCoreData->VmxonRegion) {
        HYPERVISOR_ERROR("Failed to allocate VMXON region.");
        cr4 = __readcr4();
        cr4 &= ~(1ULL << 13);
        __writecr4(cr4);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(PerCoreData->VmxonRegion, PAGE_SIZE);

    // 4. Viết VMCS Revision ID vào VMXON region
    *(PULONG32)PerCoreData->VmxonRegion = vmxBasic.Fields.VmcsRevisionId;

    // 5. Thực thi lệnh VMXON
    int vmxon_status = __vmx_on(&PerCoreData->VmxonRegionPa.QuadPart);
    if (vmxon_status != 0) {
        HYPERVISOR_ERROR("VMXON instruction failed with status: %d", vmxon_status);
        MmFreeContiguousMemory(PerCoreData->VmxonRegion);
        PerCoreData->VmxonRegion = nullptr;
        cr4 = __readcr4();
        cr4 &= ~(1ULL << 13);
        __writecr4(cr4);
        return STATUS_HV_OPERATION_FAILED;
    }

    return STATUS_SUCCESS;
}

/**
 * @brief Tắt chế độ VMX trên bộ xử lý hiện tại.
 * @param PerCoreData Con trỏ đến dữ liệu VMM cho lõi hiện tại.
 */
VOID Vmxoff(PVMM_PER_CORE_DATA PerCoreData) {
    if (PerCoreData->VmxonRegion) {
        __vmx_off();

        MmFreeContiguousMemory(PerCoreData->VmxonRegion);
        PerCoreData->VmxonRegion = nullptr;

        ULONG64 cr4 = __readcr4();
        cr4 &= ~(1ULL << 13);
        __writecr4(cr4);
    }
}