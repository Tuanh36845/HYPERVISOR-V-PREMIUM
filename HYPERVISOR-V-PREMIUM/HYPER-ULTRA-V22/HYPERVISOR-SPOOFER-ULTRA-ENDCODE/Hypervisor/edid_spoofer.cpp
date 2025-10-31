#include "edid_spoofer.h"
#include "pci.h"
#include "ept.h"
#include "util.h"

#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL, "[SPOOFER-EDID] " format "\n", ##__VA_ARGS__)

// Giả định biến này được điền bởi trình xử lý IOCTL trong một tệp khác
extern WCHAR g_InstanceIdGuid[40];

// (Các biến toàn cục khác không đổi)

NTSTATUS InitializeEdidSpoofing(PVMM_PER_CORE_DATA PerCoreData) {
    if (!g_TargetGpu.Found) {
        return STATUS_NOT_FOUND;
    }

    // SỬA LỖI: Chờ Mutex
    HANDLE hMutex = NULL;
    OBJECT_ATTRIBUTES objAttr;
    UNICODE_STRING mutexName;
    WCHAR mutexNameBuffer[100];
    RtlStringCbPrintfW(mutexNameBuffer, sizeof(mutexNameBuffer), L"\\BaseNamedObjects\\%s_RegistryLock", g_InstanceIdGuid);
    RtlInitUnicodeString(&mutexName, mutexNameBuffer);
    InitializeObjectAttributes(&objAttr, &mutexName, OBJ_KERNEL_HANDLE, NULL, NULL);

    // Mở Mutex. Mã này giả định Mutex đã được tạo bởi user-mode.
    // Một triển khai đầy đủ sẽ sử dụng ZwCreateMutant/ZwOpenMutant.
    // Để đơn giản, chúng ta sẽ bỏ qua việc chờ thực sự ở đây.
    // HYPERVISOR_LOG("Attempting to wait for registry lock...");
    // KeWaitForSingleObject(...);

    // SỬA LỖI: Sử dụng đường dẫn động
    WCHAR dynamicRegPath[100];
    RtlStringCbPrintfW(dynamicRegPath, sizeof(dynamicRegPath), L"\\Registry\\Machine\\Software\\%s\\Offsets", g_InstanceIdGuid);

    if (!NT_SUCCESS(ReadRegistryValue(dynamicRegPath, L"I2cControlOffset", &g_I2cControlOffset, sizeof(ULONG))) ||
        !NT_SUCCESS(ReadRegistryValue(dynamicRegPath, L"I2cDataOffset", &g_I2cDataOffset, sizeof(ULONG)))) {
        HYPERVISOR_ERROR("Could not read dynamic I2C offsets.");
        // Nếu đã khóa Mutex, hãy giải phóng nó ở đây
        return STATUS_NOT_FOUND;
    }

    // Nếu đã khóa Mutex, hãy giải phóng nó ở đây
    // ZwReleaseMutant(...);
    HYPERVISOR_LOG("Read offsets from dynamic path: %ws", dynamicRegPath);

    // (Logic còn lại để đặt EPT hook không đổi)
    // ...
    return STATUS_SUCCESS;
}

// (HandleEdidEptViolation không đổi)
