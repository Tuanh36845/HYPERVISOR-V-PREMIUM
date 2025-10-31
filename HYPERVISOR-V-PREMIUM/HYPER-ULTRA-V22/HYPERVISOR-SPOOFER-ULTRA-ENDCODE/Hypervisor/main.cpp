#include <ntifs.h>
#include <windef.h>
#include "vmm.h"
#include "pci.h"
#include "smbios_spoofer.h"
#include "efi_spoofer.h"
#include "nic_spoofer.h"
#include "nvme_spoofer.h"
#include "gpu_spoofer.h"
#include "edid_spoofer.h"
#include "vtx.h"
#include "vm_launch.h"
#include "SharedUefiData.h" // For NVRAM data contract
#include "DebugRegisters.h" // For self-defense checks

// Global Variables
PDRIVER_OBJECT g_DriverObject = NULL;
static PVOID g_VmmStack = NULL;

// Global variables for storing spoofed data read from NVRAM
BOOLEAN g_IsSpoofDataReady = FALSE;
SpoofData g_SpoofData;


void TriggerBsod()
{
    KeBugCheckEx(CRITICAL_OBJECT_TERMINATION, 0xDEADBEEF, 0, 0, 0);
}

// Function Prototypes
void DriverUnload(PDRIVER_OBJECT DriverObject);
NTSTATUS VmmInit(void);
void VmmStop(void);


extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    UNREFERENCED_PARAMETER(RegistryPath);

    KdPrint(("[+] Hypervisor DriverEntry - Loading...\n"));

    // 1. Self-Defense Check (from RegistrySpoofer)
    if (CheckHardwareBreakpoints())
    {
        KdPrint(("[-] Hardware breakpoint detected! Triggering BSOD.\n"));
        TriggerBsod();
    }

    // 2. Read Spoof Data from NVRAM (from RegistrySpoofer)
    UNICODE_STRING variableName;
    RtlInitUnicodeString(&variableName, UEFI_VARIABLE_NAME);
    
    ULONG attributes = 0;
    ULONG dataSize = sizeof(SpoofData);
    NTSTATUS status = ExGetFirmwareEnvironmentVariable(&variableName, (LPGUID)&UEFI_VARIABLE_GUID, &g_SpoofData, &dataSize, &attributes);

    if (NT_SUCCESS(status) && dataSize == sizeof(SpoofData))
    {
        g_IsSpoofDataReady = TRUE;
        KdPrint(("[+] Spoof data read from NVRAM.\n"));
        // Erase the trace from NVRAM
        ExSetFirmwareEnvironmentVariable(&variableName, (LPGUID)&UEFI_VARIABLE_GUID, NULL, 0, attributes);
        KdPrint(("[+] NVRAM variable erased.\n"));
    }
    else
    {
        g_IsSpoofDataReady = FALSE;
        KdPrint(("[-] Failed to read spoof data from NVRAM. Proceeding without dynamic data.\n"));
    }

    // 3. Continue with original Hypervisor initialization
    g_DriverObject = DriverObject;
    DriverObject->DriverUnload = DriverUnload;

    status = VmmInit();
    if (!NT_SUCCESS(status)) {
        KdPrint(("[-] VMM initialization failed: 0x%X\n", status));
        return status;
    }
    
    // ... rest of the original initialization logic (SpoofSmbios, etc.) ...

    KdPrint(("[+] Hypervisor loaded successfully.\n"));
    return STATUS_SUCCESS;
}

// ... rest of the file remains the same (DriverUnload, VmmInit, etc.) ...
// ...
