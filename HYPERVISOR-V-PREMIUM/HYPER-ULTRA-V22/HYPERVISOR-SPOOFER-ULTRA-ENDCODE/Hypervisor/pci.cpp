// THÊM MỚI: Bao gồm các tiêu đề cần thiết
#include <ntifs.h>
#include "pci.h"
#include "nic_spoofer.h" // Giả sử tệp này định nghĩa g_NicAddress

// THÊM MỚI: Định nghĩa biến toàn cục
struct {
    UCHAR Bus;
    UCHAR Device;
    UCHAR Function;
    BOOLEAN Found;
} g_TargetGpu = { 0 };

// ... (PciReadDword, ... )

// [BÊN TRONG HÀM `PciScanBus()`]
// ...
// UCHAR classCode = ...
// UCHAR subClass = ...

// ... (logic tìm NIC của bạn)

// THÊM MỚI: Logic tìm GPU
// 0x03 = Display Controller
if (classCode == 0x03 && !g_TargetGpu.Found) {
    g_TargetGpu.Bus = bus;
    g_TargetGpu.Device = device;
    g_TargetGpu.Function = func;
    g_TargetGpu.Found = TRUE;
    KdPrint(("[+] PCI: Found Target GPU at %02x:%02x.%x\n", bus, device, func));
}
// ...