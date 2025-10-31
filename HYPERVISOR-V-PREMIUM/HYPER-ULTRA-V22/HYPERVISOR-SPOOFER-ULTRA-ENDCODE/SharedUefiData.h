#pragma once
#include <guiddef.h>

// This GUID must EXACTLY match the one in UefiManager.cs
// {a7e4b5f0-6c3d-4c18-9c60-8a87b3a12e4d}
static const GUID UEFI_VARIABLE_GUID =
{ 0xa7e4b5f0, 0x6c3d, 0x4c18, { 0x9c, 0x60, 0x8a, 0x87, 0xb3, 0xa1, 0x2e, 0x4d } };

// This Variable Name must EXACTLY match the one in UefiManager.cs
static const wchar_t* UEFI_VARIABLE_NAME = L"HyperUltraV3Data";

// This struct layout must EXACTLY match the one in UefiManager.cs
#pragma pack(push, 1)
struct SpoofData {
    char SmbiosSerial[32];
    char DiskSerial[32];
    unsigned short GpuVendorId;
    unsigned short GpuDeviceId;
    // GpuPsn is removed as Vendor/Device ID is more relevant for this spoof
};
#pragma pack(pop)
