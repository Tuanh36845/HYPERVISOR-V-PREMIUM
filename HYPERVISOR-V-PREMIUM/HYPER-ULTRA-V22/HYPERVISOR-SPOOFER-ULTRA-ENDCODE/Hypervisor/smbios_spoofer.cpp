#include "smbios_spoofer.h"
#include "vmm.h" // Needed for g_IsSpoofDataReady and g_SpoofData
#include <bcrypt.h>

// ... (other includes and helper functions like GetSmbiosString) ...

// Helper to generate a random character
static char GetRandomChar(const char* charset, ULONG charset_size) {
    UCHAR random_byte;
    BCryptGenRandom(NULL, &random_byte, sizeof(random_byte), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return charset[random_byte % charset_size];
}

static void SpoofSmbiosString(SMBIOS_HEADER* header, UCHAR stringIndex) {
    PCHAR stringToSpoof = GetSmbiosString(header, stringIndex);
    if (!stringToSpoof) return;

    // --- NEW LOGIC: Prioritize NVRAM data ---
    // We only spoof the System Serial Number (from table Type 1) this way.
    SMBIOS_TABLE_TYPE1* systemInfo = (SMBIOS_TABLE_TYPE1*)header;
    if (header->Type == 1 && stringIndex == systemInfo->SerialNumber)
    {
        if (g_IsSpoofDataReady && g_SpoofData.SmbiosSerial[0] != 0)
        {
            // Use data from NVRAM if available, and do it safely
            size_t destinationSize = strlen(stringToSpoof) + 1;
            strncpy_s(stringToSpoof, destinationSize, g_SpoofData.SmbiosSerial, sizeof(g_SpoofData.SmbiosSerial) - 1);
            KdPrint(("[+] Spoofed SMBIOS Serial using NVRAM data.\n"));
            return; // Done
        }
    }

    // --- FALLBACK LOGIC: Generate random data if NVRAM data is not used ---
    ULONG len = (ULONG)strlen(stringToSpoof);
    if (len == 0) return;

    const char hex[] = "0123456789ABCDEF";
    for (ULONG i = 0; i < len; ++i) {
        stringToSpoof[i] = GetRandomChar(hex, sizeof(hex) - 1);
    }
}
