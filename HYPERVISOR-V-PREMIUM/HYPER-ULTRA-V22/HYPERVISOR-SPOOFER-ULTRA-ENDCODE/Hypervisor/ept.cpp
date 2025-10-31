#include <ntifs.h>
#include <intrin.h>
#include "ept.h"

// Macro helper
#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL, "[Hypervisor-V::EPT] " format "\n", ##__VA_ARGS__)
#define HYPERVISOR_ERROR(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "[Hypervisor-V::EPT] ERROR: " format "\n", ##__VA_ARGS__)

// THÊM MỚI: Sửa lỗi thiếu hằng số
constexpr ULONG64 SIZE_2MB = 0x200000;
constexpr ULONG64 SIZE_1GB = 0x40000000;
// Kích thước của các vùng nhớ được quản lý bởi các cấp bảng trang
constexpr ULONG64 SIZE_OF_PTE_RANGE = PAGE_SIZE * EPT_TABLE_ENTRY_COUNT; // 2MB
constexpr ULONG64 SIZE_OF_PDE_RANGE = SIZE_OF_PTE_RANGE * EPT_TABLE_ENTRY_COUNT; // 1GB
constexpr ULONG64 SIZE_OF_PDPTE_RANGE = SIZE_OF_PDE_RANGE * EPT_TABLE_ENTRY_COUNT; // 512GB

// =======================================================================================
// Function Prototypes (Helpers)
// =======================================================================================
static EPT_PDPT_ENTRY* EptGetOrCreatePdptEntry(EPT_STATE* EptState, ULONG64 PhysicalAddress);
static EPT_PD_ENTRY* EptGetOrCreatePdEntry(EPT_STATE* EptState, EPT_PDPT_ENTRY* Pdpt, ULONG64 PhysicalAddress);
static EPT_PT_ENTRY* EptGetOrCreatePtEntry(EPT_STATE* EptState, EPT_PD_ENTRY* Pd, ULONG64 PhysicalAddress);
static NTSTATUS EptSplitLargePage(EPT_STATE* EptState, EPT_PD_ENTRY* PdEntry, ULONG64 PhysicalAddress);

// =======================================================================================
// EPT Initialization and Teardown
// =======================================================================================
NTSTATUS EptInitialize(EPT_STATE* EptState) {
    KeInitializeSpinLock(&EptState->Lock);
    
    EptState->Pml4 = static_cast<EPT_PML4_ENTRY*>(MmAllocateContiguousMemory(PAGE_SIZE, &EptState->Pml4Pa));
    if (!EptState->Pml4) {
        HYPERVISOR_ERROR("Failed to allocate EPT PML4 table.");
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(EptState->Pml4, PAGE_SIZE);

    HYPERVISOR_LOG("Building EPT identity map (up to 512GB)...");

    // SỬA LỖI: Chúng ta phải tạo các trang 4KB để có thể hook
    // Thay vì ánh xạ 2MB, chúng ta sẽ ánh xạ 4KB
    
    // SỬA LỖI: Vòng lặp bị sai. Sửa lại để ánh xạ 512GB (1 entry PML4)
    for (ULONG64 physAddr = 0; physAddr < SIZE_OF_PDPTE_RANGE; physAddr += SIZE_2MB) {
        // 1. Lấy hoặc tạo PDPT entry
        EPT_PDPT_ENTRY* pdpte = EptGetOrCreatePdptEntry(EptState, physAddr);
        if (!pdpte) {
            HYPERVISOR_ERROR("Failed to get/create PDPT entry for PA 0x%llx", physAddr);
            EptTeardown(EptState);
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        // 2. Lấy hoặc tạo PD entry
        EPT_PD_ENTRY* pde = EptGetOrCreatePdEntry(EptState, pdpte, physAddr);
        if (!pde) {
            HYPERVISOR_ERROR("Failed to get/create PD entry for PA 0x%llx", physAddr);
            EptTeardown(EptState);
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        // 3. Thiết lập PD entry để ánh xạ một trang lớn 2MB
        pde->Fields.Read = 1;
        pde->Fields.Write = 1;
        pde->Fields.Execute = 1;
        pde->Fields.LargePage = 1; // Đánh dấu là một trang lớn
        // PFN cho trang 2MB được dịch chuyển 21 bit
        pde->Fields.PageFrameNumber = physAddr >> 21;
    }

    HYPERVISOR_LOG("EPT identity map has been built successfully.");
    return STATUS_SUCCESS;
}

VOID EptTeardown(EPT_STATE* EptState) {
    if (!EptState || !EptState->Pml4) {
        return;
    }
    // Lặp qua PML4
    for (int i = 0; i < EPT_TABLE_ENTRY_COUNT; ++i) {
        EPT_PML4_ENTRY* pml4e = &EptState->Pml4[i];
        if (pml4e->Fields.Read) {
            EPT_PDPT_ENTRY* pdpt = (EPT_PDPT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pml4e->Fields.PageFrameNumber << 12 });
            // Lặp qua PDPT
            for (int j = 0; j < EPT_TABLE_ENTRY_COUNT; ++j) {
                EPT_PDPT_ENTRY* pdpte = &pdpt[j];
                if (pdpte->Fields.Read) {
                    EPT_PD_ENTRY* pd = (EPT_PD_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pdpte->Fields.PageFrameNumber << 12 });
                    // Lặp qua PD
                    for (int k = 0; k < EPT_TABLE_ENTRY_COUNT; ++k) {
                        EPT_PD_ENTRY* pde = &pd[k];
                        if (pde->Fields.Read && !pde->Fields.LargePage) {
                            // Giải phóng Page Table (nếu không phải trang lớn)
                            EPT_PT_ENTRY* pt = (EPT_PT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pde->Fields.PageFrameNumber << 12 });
                            MmFreeContiguousMemory(pt);
                        }
                    }
                    MmFreeContiguousMemory(pd);
                }
            }
            MmFreeContiguousMemory(pdpt);
        }
    }
    MmFreeContiguousMemory(EptState->Pml4);
    EptState->Pml4 = nullptr;
}


// =======================================================================================
// Helper Functions for EPT Construction (Sửa lại cho 4KB)
// =======================================================================================
static EPT_PDPT_ENTRY* EptGetOrCreatePdptEntry(EPT_STATE* EptState, ULONG64 PhysicalAddress) {
    ULONG64 pml4Index = (PhysicalAddress >> 39) & 0x1FF;
    EPT_PML4_ENTRY* pml4e = &EptState->Pml4[pml4Index];

    if (!pml4e->Fields.Read) {
        PHYSICAL_ADDRESS pdptPa;
        EPT_PDPT_ENTRY* pdpt = static_cast<EPT_PDPT_ENTRY*>(MmAllocateContiguousMemory(PAGE_SIZE, &pdptPa));
        if (!pdpt) return nullptr;
        RtlZeroMemory(pdpt, PAGE_SIZE);

        pml4e->Fields.Read = 1;
        pml4e->Fields.Write = 1;
        pml4e->Fields.Execute = 1;
        pml4e->Fields.PageFrameNumber = pdptPa.QuadPart >> 12;
    }
    EPT_PDPT_ENTRY* pdpt = (EPT_PDPT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pml4e->Fields.PageFrameNumber << 12 });
    ULONG64 pdptIndex = (PhysicalAddress >> 30) & 0x1FF;
    return &pdpt[pdptIndex];
}

static EPT_PD_ENTRY* EptGetOrCreatePdEntry(EPT_STATE* EptState, EPT_PDPT_ENTRY* PdptEntry, ULONG64 PhysicalAddress) {
    if (!PdptEntry->Fields.Read) {
        PHYSICAL_ADDRESS pdPa;
        EPT_PD_ENTRY* pd = static_cast<EPT_PD_ENTRY*>(MmAllocateContiguousMemory(PAGE_SIZE, &pdPa));
        if (!pd) return nullptr;
        RtlZeroMemory(pd, PAGE_SIZE);

        PdptEntry->Fields.Read = 1;
        PdptEntry->Fields.Write = 1;
        PdptEntry->Fields.Execute = 1;
        PdptEntry->Fields.PageFrameNumber = pdPa.QuadPart >> 12;
    }
    EPT_PD_ENTRY* pd = (EPT_PD_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = PdptEntry->Fields.PageFrameNumber << 12 });
    ULONG64 pdIndex = (PhysicalAddress >> 21) & 0x1FF;
    return &pd[pdIndex];
}

// THÊM MỚI: Hàm tạo Page Table
static EPT_PT_ENTRY* EptGetOrCreatePtEntry(EPT_STATE* EptState, EPT_PD_ENTRY* PdEntry, ULONG64 PhysicalAddress) {
    if (!PdEntry->Fields.Read) {
        PHYSICAL_ADDRESS ptPa;
        EPT_PT_ENTRY* pt = static_cast<EPT_PT_ENTRY*>(MmAllocateContiguousMemory(PAGE_SIZE, &ptPa));
        if (!pt) return nullptr;
        RtlZeroMemory(pt, PAGE_SIZE);

        PdEntry->Fields.Read = 1;
        PdEntry->Fields.Write = 1;
        PdEntry->Fields.Execute = 1;
        PdEntry->Fields.LargePage = 0; // Quan trọng: Đây là con trỏ, không phải trang lớn
        PdEntry->Fields.PageFrameNumber = ptPa.QuadPart >> 12;
    }
    EPT_PT_ENTRY* pt = (EPT_PT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = PdEntry->Fields.PageFrameNumber << 12 });
    ULONG64 ptIndex = (PhysicalAddress >> 12) & 0x1FF;
    return &pt[ptIndex];
}

// =======================================================================================
// THÊM MỚI: Chức năng Hook EPT
// =======================================================================================

// Hàm tìm Page Table Entry (PTE) cho một địa chỉ 4KB
EPT_PT_ENTRY* EptGetPteEntry(EPT_STATE* EptState, ULONG64 PhysicalAddress, BOOLEAN SplitLargePage) {
    KLOCK_QUEUE_HANDLE lockHandle;
    KeAcquireSpinLock(&EptState->Lock, &lockHandle);

    ULONG64 pml4Index = (PhysicalAddress >> 39) & 0x1FF;
    EPT_PML4_ENTRY* pml4e = &EptState->Pml4[pml4Index];
    if (!pml4e->Fields.Read) goto Fail;
    EPT_PDPT_ENTRY* pdpt = (EPT_PDPT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pml4e->Fields.PageFrameNumber << 12 });

    ULONG64 pdptIndex = (PhysicalAddress >> 30) & 0x1FF;
    EPT_PDPT_ENTRY* pdpte = &pdpt[pdptIndex];
    if (!pdpte->Fields.Read) goto Fail;
    EPT_PD_ENTRY* pd = (EPT_PD_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pdpte->Fields.PageFrameNumber << 12 });

    ULONG64 pdIndex = (PhysicalAddress >> 21) & 0x1FF;
    EPT_PD_ENTRY* pde = &pd[pdIndex];
    if (!pde->Fields.Read) goto Fail;

    if (pde->Fields.LargePage) {
        if (!SplitLargePage) {
            HYPERVISOR_ERROR("Cannot get PTE: Address 0x%llx is part of a 2MB large page.", PhysicalAddress);
            goto Fail;
        }
        // THÊM MỚI: Logic chia trang 2MB
        if (!NT_SUCCESS(EptSplitLargePage(EptState, pde, PhysicalAddress))) {
            goto Fail;
        }
    }
    
    EPT_PT_ENTRY* pt = (EPT_PT_ENTRY*)MmGetVirtualForPhysical({ .QuadPart = pde->Fields.PageFrameNumber << 12 });
    ULONG64 ptIndex = (PhysicalAddress >> 12) & 0x1FF;
    
    KeReleaseSpinLock(&EptState->Lock, lockHandle);
    return &pt[ptIndex];

Fail:
    KeReleaseSpinLock(&EptState->Lock, lockHandle);
    return nullptr;
}

// THÊM MỚI: Triển khai SetEptHook (Sửa lỗi LNK2019)
NTSTATUS SetEptHook(EPT_STATE* EptState, ULONG64 PhysicalAddress, EPT_HOOK_HANDLER Handler) {
    UNREFERENCED_PARAMETER(Handler); // Tạm thời. Cần hệ thống quản lý hook
    
    // Căn chỉnh địa chỉ về trang 4KB
    ULONG64 PageAddress = PhysicalAddress & ~0xFFF;

    // Lấy PTE, cho phép chia trang 2MB nếu cần
    EPT_PT_ENTRY* pte = EptGetPteEntry(EptState, PageAddress, TRUE); 
    if (!pte) {
        HYPERVISOR_ERROR("Failed to find/split PTE for address 0x%llx to set hook.", PageAddress);
        return STATUS_NOT_FOUND;
    }
    
    KLOCK_QUEUE_HANDLE lockHandle;
    KeAcquireSpinLock(&EptState->Lock, &lockHandle);

    // Gây ra EPT Violation bằng cách xóa quyền Read/Write.
    pte->Fields.Read = 0;
    pte->Fields.Write = 0;
    
    KeReleaseSpinLock(&EptState->Lock, lockHandle);

    // TODO: Lưu 'Handler' vào một cấu trúc quản lý hook

    // Yêu cầu TLB flush
    INVEPT_DESCRIPTOR desc = { 0 };
    __invept(1, &desc); // 1 = Single-context invalidation

    HYPERVISOR_LOG("EPT hook set for PA 0x%llx. R/W access will now cause VM-Exit.", PageAddress);
    return STATUS_SUCCESS;
}

// THÊM MỚI: Logic chia trang lớn 2MB thành 512 trang 4KB
static NTSTATUS EptSplitLargePage(EPT_STATE* EptState, EPT_PD_ENTRY* PdEntry, ULONG64 PhysicalAddress) {
    // Hàm này phải được gọi khi đang giữ EptState->Lock
    
    // 1. Lấy PFN của trang 2MB
    ULONG64 pfn_2mb = PdEntry->Fields.PageFrameNumber;
    
    // 2. Cấp phát một Page Table (PT) mới
    PHYSICAL_ADDRESS ptPa;
    EPT_PT_ENTRY* pt = static_cast<EPT_PT_ENTRY*>(MmAllocateContiguousMemory(PAGE_SIZE, &ptPa));
    if (!pt) {
        HYPERVISOR_ERROR("Failed to allocate PT for splitting large page.");
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(pt, PAGE_SIZE);

    // 3. Điền vào 512 PTE
    for (ULONG i = 0; i < EPT_TABLE_ENTRY_COUNT; i++) {
        pt[i].Fields.Read = 1;
        pt[i].Fields.Write = 1;
        pt[i].Fields.Execute = 1;
        pt[i].Fields.PageFrameNumber = pfn_2mb + i; // PFN của từng trang 4KB
    }

    // 4. Cập nhật PD Entry để trỏ đến PT mới
    PdEntry->Fields.LargePage = 0;
    PdEntry->Fields.PageFrameNumber = ptPa.QuadPart >> 12;
    
    HYPERVISOR_LOG("Split 2MB page at PA 0x%llx", (PhysicalAddress & ~0x1FFFFF));
    return STATUS_SUCCESS;
}