#pragma once
#include <ntifs.h>
#include <ntddk.h>

// Định nghĩa cấu trúc cho ZwQuerySystemInformation
typedef struct _RTL_PROCESS_MODULE_INFORMATION {
    HANDLE Section;
    PVOID MappedBase;
    PVOID ImageBase;
    ULONG ImageSize;
    ULONG Flags;
    USHORT LoadOrderIndex;
    USHORT InitOrderIndex;
    USHORT LoadCount;
    USHORT OffsetToFileName;
    UCHAR FullPathName[256];
} RTL_PROCESS_MODULE_INFORMATION, * PRTL_PROCESS_MODULE_INFORMATION;

typedef struct _RTL_PROCESS_MODULES {
    ULONG NumberOfModules;
    RTL_PROCESS_MODULE_INFORMATION Modules[1];
} RTL_PROCESS_MODULES, * PRTL_PROCESS_MODULES;

// Tìm địa chỉ cơ sở (base address) của một module kernel
PVOID GetKernelModuleBase(const char* ModuleName);

// Tìm một mẫu byte (pattern) trong một vùng nhớ
ULONG_PTR FindPattern(PVOID BaseAddress, ULONG Size, const char* Pattern, const char* Mask);