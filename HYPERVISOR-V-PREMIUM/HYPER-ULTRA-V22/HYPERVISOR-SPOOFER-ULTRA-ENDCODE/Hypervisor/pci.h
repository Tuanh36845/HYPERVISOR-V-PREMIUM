#pragma once
#include <ntdef.h>

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

#pragma pack(push, 1)
// Cấu trúc tiêu đề chung của không gian cấu hình PCI
struct PCI_COMMON_HEADER {
    USHORT VendorID;
    USHORT DeviceID;
    USHORT Command;
    USHORT Status;
    UCHAR RevisionID;
    UCHAR ProgIf;
    UCHAR SubClass;
    UCHAR ClassCode;
    // ... các trường khác
};
#pragma pack(pop)

// THÊM MỚI: Biến toàn cục để lưu trữ thông tin GPU mục tiêu
extern struct {
    UCHAR Bus;
    UCHAR Device;
    UCHAR Function;
    BOOLEAN Found;
} g_TargetGpu;

// Hàm để đọc không gian cấu hình PCI
ULONG PciReadDword(UCHAR Bus, UCHAR Device, UCHAR Function, UCHAR Offset);

// Hàm để quét bus PCI
void PciScanBus();