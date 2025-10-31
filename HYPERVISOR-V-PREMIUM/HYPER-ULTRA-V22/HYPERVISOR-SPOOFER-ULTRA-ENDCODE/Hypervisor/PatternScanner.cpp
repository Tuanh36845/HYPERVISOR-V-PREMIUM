#include "PatternScanner.h"

// Định nghĩa cho ZwQuerySystemInformation
#define SystemModuleInformation (SYSTEM_INFORMATION_CLASS)11 

extern "C" NTSTATUS ZwQuerySystemInformation(
    SYSTEM_INFORMATION_CLASS SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength,
    PULONG ReturnLength
);

/**
 * @brief Tìm địa chỉ cơ sở của một module kernel (ví dụ: "nvlddmkm.sys")
 */
PVOID GetKernelModuleBase(const char* ModuleName) {
    PVOID moduleBase = NULL;
    ULONG bufferSize = 0;
    NTSTATUS status = ZwQuerySystemInformation(SystemModuleInformation, NULL, 0, &bufferSize);

    if (status != STATUS_INFO_LENGTH_MISMATCH) {
        return NULL;
    }

    PRTL_PROCESS_MODULES moduleList = (PRTL_PROCESS_MODULES)ExAllocatePool2(POOL_FLAG_PAGED, bufferSize, 'ModL');
    if (!moduleList) {
        return NULL;
    }

    status = ZwQuerySystemInformation(SystemModuleInformation, moduleList, bufferSize, NULL);
    if (!NT_SUCCESS(status)) {
        ExFreePoolWithTag(moduleList, 'ModL');
        return NULL;
    }

    // Lặp qua danh sách
    for (ULONG i = 0; i < moduleList->NumberOfModules; ++i) {
        // Tên tệp nằm ở cuối FullPathName
        const char* currentModuleName = (const char*)moduleList->Modules[i].FullPathName + moduleList->Modules[i].OffsetToFileName;
        if (_stricmp(currentModuleName, ModuleName) == 0) {
            moduleBase = moduleList->Modules[i].ImageBase;
            break;
        }
    }

    ExFreePoolWithTag(moduleList, 'ModL');
    return moduleBase;
}

/**
 * @brief So sánh byte cho pattern
 */
static BOOLEAN DataCompare(const UCHAR* pData, const UCHAR* bMask, const char* szMask) {
    for (; *szMask; ++szMask, ++pData, ++bMask) {
        if (*szMask == 'x' && *pData != *bMask) {
            return FALSE;
        }
    }
    return (*szMask) == 0;
}

/**
 * @brief Tìm một mẫu byte (pattern) trong một vùng nhớ
 */
ULONG_PTR FindPattern(PVOID BaseAddress, ULONG Size, const char* Pattern, const char* Mask) {
    PUCHAR start = (PUCHAR)BaseAddress;
    PUCHAR end = start + Size - strlen(Mask);

    for (PUCHAR current = start; current < end; ++current) {
        if (DataCompare(current, (const UCHAR*)Pattern, Mask)) {
            return (ULONG_PTR)current;
        }
    }
    return 0;
}