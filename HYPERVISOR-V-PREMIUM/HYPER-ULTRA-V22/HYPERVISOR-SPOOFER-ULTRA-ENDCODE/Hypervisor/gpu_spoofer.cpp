#include "gpu_spoofer.h"
#include "pci.h"
#include "vmm.h" // Needed for g_SpoofConfig
#include <intrin.h> // Để dùng __inpd, __outpd

#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "[SPOOFER-GPU] " format "\n", ##__VA_ARGS__)

// Biến toàn cục để lưu địa chỉ PCI đang được truy cập
static ULONG g_PciConfigAddress = 0;

// No longer using a hardcoded ID
// const ULONG SPOOFED_GPU_ID = (0x2204 << 16) | 0x10DE;

// THÊM MỚI: Triển khai hàm khởi tạo
NTSTATUS InitializeGpuSpoofing() {
    if (g_TargetGpu.Found) {
        HYPERVISOR_LOG("GPU Spoofer is active for device %02x:%02x.%x", g_TargetGpu.Bus, g_TargetGpu.Device, g_TargetGpu.Function);
        return STATUS_SUCCESS;
    }
    HYPERVISOR_LOG("No GPU found. GPU Spoofer is inactive.");
    return STATUS_NOT_FOUND;
}

// THÊM MỚI: Triển khai hàm EPT (dù rỗng) để sửa lỗi linker
BOOLEAN HandleGpuEptViolation(ULONG64 GuestPhysicalAddress, GUEST_REGS* GuestRegs) {
    // Chúng ta không dùng EPT cho VendorID, chỉ dùng I/O Ports
    UNREFERENCED_PARAMETER(GuestPhysicalAddress);
    UNREFERENCED_PARAMETER(GuestRegs);
    return FALSE; // Không xử lý
}

// THÊM MỚI: Triển khai hàm xử lý I/O Port (sửa lỗi linker)
void HandleIoPortAccess(GUEST_REGS* GuestRegs, ULONG ExitQualification) {
    ULONG port = (ExitQualification >> 16) & 0xFFFF;
    BOOLEAN is_in = (ExitQualification & (1 << 3));
    // SỬA LỖI: Kích thước truy cập
    ULONG access_size = (ExitQualification & 7) + 1; 
    
    // 1. Ghi vào Cổng Địa chỉ (0xCF8)
    if (port == PCI_CONFIG_ADDRESS && !is_in && access_size == 4) {
        g_PciConfigAddress = (ULONG)GuestRegs->Rax; // Lưu lại địa chỉ
        __outpd(PCI_CONFIG_ADDRESS, g_PciConfigAddress); // **Mô phỏng** (Emulate) lệnh ghi
        return; // Đã xử lý
    }

    // 2. Đọc từ Cổng Dữ liệu (0xCFC)
    if (port == PCI_CONFIG_DATA && is_in) {
        // Phân tích địa chỉ đã lưu
        UCHAR bus = (g_PciConfigAddress >> 16) & 0xFF;
        UCHAR device = (g_PciConfigAddress >> 11) & 0x1F;
        UCHAR func = (g_PciConfigAddress >> 8) & 0x07;
        UCHAR offset = g_PciConfigAddress & 0xFC; // Căn chỉnh 4-byte

        // Kiểm tra xem có đúng là GPU mục tiêu VÀ đang đọc offset 0 (VendorID/DeviceID)
        if (g_TargetGpu.Found &&
            bus == g_TargetGpu.Bus &&
            device == g_TargetGpu.Device &&
            func == g_TargetGpu.Function &&
            offset == 0x00 && access_size == 4)
        {
            // *** DYNAMIC SPOOFING from NVRAM data ***
            if (g_IsSpoofDataReady && g_SpoofData.GpuVendorId != 0 && g_SpoofData.GpuDeviceId != 0)
            {
                ULONG spoofedId = (g_SpoofData.GpuDeviceId << 16) | g_SpoofData.GpuVendorId;
                GuestRegs->Rax = spoofedId;
                HYPERVISOR_LOG("Spoofed GPU ID to %08X for %02x:%02x.%x", spoofedId, bus, device, func);
            }
            else
            {
                // Fallback to emulating the read if no config is provided
                GuestRegs->Rax = __inpd(PCI_CONFIG_DATA);
            }
            return; // Handled (either by spoofing or emulating)
        }
        else {
            // Không phải mục tiêu, **mô phỏng** (Emulate) lệnh đọc
            if (access_size == 4) GuestRegs->Rax = __inpd(PCI_CONFIG_DATA);
            else if (access_size == 2) GuestRegs->Rax = __inword(PCI_CONFIG_DATA);
            else if (access_size == 1) GuestRegs->Rax = __inbyte(PCI_CONFIG_DATA);
            return; // Đã xử lý (bằng cách mô phỏng)
        }
    }
    // SỬA LỖI: Thêm logic xử lý ghi vào cổng dữ liệu
    else if (port == PCI_CONFIG_DATA && !is_in) {
        // Luôn mô phỏng ghi vào cổng dữ liệu, vì chúng ta không chặn ghi ID.
        if (access_size == 4) __outpd(PCI_CONFIG_DATA, (ULONG)GuestRegs->Rax);
        else if (access_size == 2) __outword(PCI_CONFIG_DATA, (USHORT)GuestRegs->Rax);
        else if (access_size == 1) __outbyte(PCI_CONFIG_DATA, (UCHAR)GuestRegs->Rax);
        return; // Đã xử lý (bằng cách mô phỏng)
    }

    // 3. Bất kỳ I/O Port nào khác (không phải 0xCF8/CFC)
    // Chúng ta cũng phải mô phỏng chúng, vì bẫy I/O đã chặn chúng.
    if (is_in) {
        if (access_size == 4) GuestRegs->Rax = __inpd(port);
        else if (access_size == 2) GuestRegs->Rax = __inword(port);
        else if (access_size == 1) GuestRegs->Rax = __inbyte(port);
    } else {
        if (access_size == 4) __outpd(port, (ULONG)GuestRegs->Rax);
        else if (access_size == 2) __outword(port, (USHORT)GuestRegs->Rax);
        else if (access_size == 1) __outbyte(port, (UCHAR)GuestRegs->Rax);
    }
}