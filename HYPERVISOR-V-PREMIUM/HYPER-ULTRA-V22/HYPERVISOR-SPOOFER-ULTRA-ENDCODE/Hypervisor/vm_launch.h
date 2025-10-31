#pragma once
#include "vmm.h"

// Hàm chính để khởi tạo và khởi chạy máy ảo trên lõi hiện tại.
NTSTATUS VmLaunch(PVMM_PER_CORE_DATA PerCoreData);
