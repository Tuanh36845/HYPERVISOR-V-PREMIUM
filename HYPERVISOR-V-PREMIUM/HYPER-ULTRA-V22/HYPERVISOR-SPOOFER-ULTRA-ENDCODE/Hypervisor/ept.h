#pragma once
#include <ntdef.h>
// THÊM MỚI: Cần thiết cho các hàm hook
#include "vmm.h" 

// =======================================================================================
// EPT Structures and Definitions (Intel SDM Vol 3C, Chapter 28)
// =======================================================================================

// EPT access permissions
constexpr ULONG EPT_READ_ACCESS = (1 << 0);
constexpr ULONG EPT_WRITE_ACCESS = (1 << 1);
constexpr ULONG EPT_EXECUTE_ACCESS = (1 << 2);

// THÊM MỚI: Hằng số bị thiếu
constexpr ULONG EPT_TABLE_ENTRY_COUNT = 512;
constexpr ULONG PDPTE_ENTRY_COUNT = 512; 

#pragma pack(push, 1)

// Cấu trúc chung cho tất cả các loại EPT entry
union EPT_ENTRY {
    ULONG64 All;
    struct {
        ULONG64 Read : 1;       // Bit 0
        ULONG64 Write : 1;      // Bit 1
        ULONG64 Execute : 1;    // Bit 2
        ULONG64 Reserved1 : 5;  // Bits 3-7
        ULONG64 Accessed : 1;   // Bit 8
        ULONG64 Dirty : 1;      // Bit 9
        // THÊM MỚI: Cần thiết cho việc phân chia trang
        ULONG64 LargePage : 1;  // Bit 7 (trong PD hoặc PDPT)
        ULONG64 Reserved2 : 1;
        ULONG64 PageFrameNumber : 36; // Bits 12-47
        ULONG64 Reserved3 : 16;
    } Fields;
};

// Các cấp độ của bảng trang EPT
using EPT_PML4_ENTRY = EPT_ENTRY;
using EPT_PDPT_ENTRY = EPT_ENTRY;
using EPT_PD_ENTRY = EPT_ENTRY;
using EPT_PT_ENTRY = EPT_ENTRY;

// Bảng chứa 512 entry
using EPT_TABLE = EPT_ENTRY[EPT_TABLE_ENTRY_COUNT];

// Cấu trúc chính quản lý trạng thái EPT
struct EPT_STATE {
    EPT_PML4_ENTRY* Pml4;
    PHYSICAL_ADDRESS Pml4Pa;
    // THÊM MỚI: Cần một lock để bảo vệ cấu trúc EPT
    KSPIN_LOCK Lock; 
};

#pragma pack(pop)


// =======================================================================================
// Function Prototypes
// =======================================================================================
NTSTATUS EptInitialize(EPT_STATE* EptState);
VOID EptTeardown(EPT_STATE* EptState);

// THÊM MỚI: Con trỏ hàm cho EPT Hook
using EPT_HOOK_HANDLER = BOOLEAN(*)(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs, PVOID VmmStack);

// THÊM MỚI: Hàm tìm PTE cho một địa chỉ vật lý
EPT_PT_ENTRY* EptGetPteEntry(EPT_STATE* EptState, ULONG64 PhysicalAddress, BOOLEAN SplitLargePage);

// THÊM MỚI: Hàm đặt hook EPT (Sửa lỗi LNK2019)
NTSTATUS SetEptHook(EPT_STATE* EptState, ULONG64 PhysicalAddress, EPT_HOOK_HANDLER Handler);