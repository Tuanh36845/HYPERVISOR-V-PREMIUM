#pragma once
#include "vmm.h"

// Chức năng chính để tìm, sao chép, giả mạo và ánh xạ lại bảng SMBIOS.
NTSTATUS SpoofSmbios(PVMM_PER_CORE_DATA PerCoreData);
