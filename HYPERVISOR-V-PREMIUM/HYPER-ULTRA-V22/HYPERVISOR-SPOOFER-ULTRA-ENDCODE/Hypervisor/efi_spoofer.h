#pragma once
#include "vmm.h"

// Tìm và vá các dịch vụ thời gian chạy EFI để ngăn chặn việc "đánh dấu".
NTSTATUS InitializeEfiSpoofing();
