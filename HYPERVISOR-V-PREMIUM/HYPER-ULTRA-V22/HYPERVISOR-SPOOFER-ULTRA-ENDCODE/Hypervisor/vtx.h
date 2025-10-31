#pragma once
#include <ntdef.h>
#include "vmm.h" // Bao gồm định nghĩa VMM_PER_CORE_DATA

// =======================================================================================
// Intel VT-x Constant and Structure Definitions
// Ref: Intel SDM Vol 3C
// =======================================================================================

// MSRs (Model-Specific Registers)
constexpr ULONG IA32_FEATURE_CONTROL = 0x3A;
constexpr ULONG IA32_VMX_BASIC = 0x480;
constexpr ULONG IA32_VMX_CR0_FIXED0 = 0x486;
constexpr ULONG IA32_VMX_CR0_FIXED1 = 0x487;
constexpr ULONG IA32_VMX_CR4_FIXED0 = 0x488;
constexpr ULONG IA32_VMX_CR4_FIXED1 = 0x489;

// --- IA32_FEATURE_CONTROL MSR Bits ---
union VmxFeatureControlMsr {
    ULONG64 All;
    struct {
        ULONG64 Lock : 1;
        ULONG64 Reserved1 : 1;
        ULONG64 EnableVmxOutsideSmx : 1;
        ULONG64 Reserved2 : 61;
    } Fields;
};

// --- IA32_VMX_BASIC MSR ---
union VmxBasicMsr {
    ULONG64 All;
    struct {
        ULONG32 VmcsRevisionId : 31;
        ULONG32 Reserved1 : 1;
        USHORT VmxonRegionSize : 13;
        USHORT Reserved2 : 3;
        ULONG64 Reserved3 : 16;
    } Fields;
};


// Function prototypes for VTX operations, now accepting per-core data
NTSTATUS Vmxon(PVMM_PER_CORE_DATA PerCoreData);
VOID Vmxoff(PVMM_PER_CORE_DATA PerCoreData);
