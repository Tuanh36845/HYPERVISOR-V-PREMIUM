#pragma once
#include <ntdef.h>
#include "ept.h"
#include "SharedUefiData.h" // Include the struct definition for SpoofData

//
// Make the global NVRAM data and status flag visible to all driver modules.
// These are defined in main.cpp.
//
extern BOOLEAN g_IsSpoofDataReady;
extern SpoofData g_SpoofData;


// Kích thước căn chỉnh trang nhớ
constexpr ULONG PAGE_SIZE = 0x1000;

/**
 * @brief Cấu trúc lưu trữ tất cả dữ liệu cần thiết cho việc ảo hóa trên một lõi CPU.
 */
typedef struct _VMM_PER_CORE_DATA {
    // Vùng nhớ 4KB được căn chỉnh cho VMXON
    PVOID VmxonRegion;
    PHYSICAL_ADDRESS VmxonRegionPa;

    // Vùng nhớ 4KB được căn chỉnh cho VMCS
    PVOID VmcsRegion;
    PHYSICAL_ADDRESS VmcsRegionPa;

    // Ngăn xếp (stack) 4KB được căn chỉnh cho VMM khi xảy ra VM-Exit
    PVOID VmmStack;

    // Trạng thái EPT cho lõi này
    EPT_STATE EptState;

    // I/O Bitmaps (A và B)
    PVOID IoBitmapA;
    PHYSICAL_ADDRESS IoBitmapAPa;
    PVOID IoBitmapB;
    PHYSICAL_ADDRESS IoBitmapBPa;

    // MSR Bitmap
    PVOID MsrBitmap;
    PHYSICAL_ADDRESS MsrBitmapPa;

    // Trạng thái cho biết lõi này đã được ảo hóa thành công hay chưa
    BOOLEAN VmxEnabled;

} VMM_PER_CORE_DATA, *PVMM_PER_CORE_DATA;
