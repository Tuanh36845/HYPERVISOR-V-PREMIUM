#include <ntifs.h>
#include "efi_spoofer.h"
#include "util.h"

#define HYPERVISOR_LOG(format, ...) DbgPrintEx(DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL, "[Hypervisor-V::EFI] " format "\n", ##__VA_ARGS__)

// ... (structs, WriteToReadOnlyMemory) ...

// Định nghĩa cho JMP hook (JMP rel32)
#pragma pack(push, 1)
struct JMP_HOOK {
    UCHAR Opcode; // 0xE9
    ULONG Offset;
};
#pragma pack(pop)

// Con trỏ hàm cho hàm GetVariable gốc
using GetVariableType = NTSTATUS(NTAPI*)(PUNICODE_STRING, PGUID, PULONG, PULONG, PVOID);
GetVariableType OriginalGetVariable = nullptr;

// SỬA LỖI BSOD: Cấp phát 15 bytes (thay vì 6)
// Đủ cho 5 byte lệnh gốc + 5 byte JMP + 5 byte đệm
UCHAR GetVariableTrampoline[15] = { 0 };

// Hàm xử lý hook của chúng ta
NTSTATUS NTAPI HkGetVariable(PUNICODE_STRING VariableName, PGUID VendorGuid, PULONG Attributes, PULONG DataSize, PVOID Data) {
    // Lọc các biến của anti-cheat ở đây
    if (VariableName && VariableName->Buffer && wcsstr(VariableName->Buffer, L"VanguardEfiVar")) {
        HYPERVISOR_LOG("Blocked access to Vanguard EFI variable!");
        return STATUS_NOT_FOUND;
    }

    // Gọi hàm gốc thông qua trampoline
    return ((GetVariableType)&GetVariableTrampoline)(VariableName, VendorGuid, Attributes, DataSize, Data);
}

// =======================================================================================
// Main Hooking Function
// =======================================================================================
NTSTATUS InitializeEfiSpoofing() {
    // ... (logic tìm EfiSystemTable không đổi) ...

    if (EfiSystemTable) {
        PVOID get_variable_addr = EfiSystemTable->RuntimeServices->GetVariable;
        OriginalGetVariable = (GetVariableType)get_variable_addr;

        // 1. Tạo Trampoline: Sao chép các byte đầu của hàm gốc (giả sử 5 bytes)
        RtlCopyMemory(GetVariableTrampoline, get_variable_addr, sizeof(JMP_HOOK));
        
        // 2. Thêm một lệnh JMP ở cuối trampoline để quay lại hàm gốc
        // SỬA LỖI: Đặt JMP tại offset 5, trong phạm vi mảng 15-byte
        JMP_HOOK* trampoline_jmp = (JMP_HOOK*)(GetVariableTrampoline + sizeof(JMP_HOOK));
        trampoline_jmp->Opcode = 0xE9;
        // Tính toán offset JMP
        trampoline_jmp->Offset = (ULONG)(((ULONG_PTR)get_variable_addr + sizeof(JMP_HOOK)) - ((ULONG_PTR)trampoline_jmp + sizeof(JMP_HOOK)));


        // 3. Tạo JMP hook để chuyển hướng hàm gốc đến hàm của chúng ta
        JMP_HOOK hook = { 0 };
        hook.Opcode = 0xE9;
        hook.Offset = (ULONG)((ULONG_PTR)HkGetVariable - (ULONG_PTR)get_variable_addr - sizeof(JMP_HOOK));

        // 4. Ghi hook
        if (!WriteToReadOnlyMemory(get_variable_addr, &hook, sizeof(hook))) {
            HYPERVISOR_LOG("Failed to write EFI hook.");
            return STATUS_UNSUCCESSFUL;
        }

        HYPERVISOR_LOG("Successfully hooked EFI GetVariable.");
    }

    return STATUS_SUCCESS;
}