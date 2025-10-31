using System;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;

namespace SpooferManager
{
    // First, define the shared data contract to ensure consistency.
    internal static class UefiConstants
    {
        public const string VariableGuid = "{a7e4b5f0-6c3d-4c18-9c60-8a87b3a12e4d}";
        public const string VariableName = "HyperUltraV3Data";
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi, Pack = 1)]
    public struct SpoofData
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
        public string SmbiosSerial;

        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
        public string DiskSerial;

        public ushort GpuVendorId;
        public ushort GpuDeviceId;
    }

    // Main class for handling UEFI operations
    internal class UefiManager
    {
        // ... (P/Invoke signatures remain the same) ...
        #region P/Invoke Signatures
        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool SetFirmwareEnvironmentVariable(string lpName, string lpGuid, IntPtr pValue, uint nSize);
        [DllImport("advapi32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool OpenProcessToken(IntPtr ProcessHandle, uint DesiredAccess, out IntPtr TokenHandle);
        [DllImport("advapi32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool LookupPrivilegeValue(string lpSystemName, string lpName, out LUID lpLuid);
        [DllImport("advapi32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool AdjustTokenPrivileges(IntPtr TokenHandle, bool DisableAllPrivileges, ref TOKEN_PRIVILEGES NewState, uint BufferLength, IntPtr PreviousState, IntPtr ReturnLength);
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool CloseHandle(IntPtr hObject);
        private const uint TOKEN_ADJUST_PRIVILEGES = 0x0020;
        private const uint TOKEN_QUERY = 0x0008;
        private const int SE_PRIVILEGE_ENABLED = 0x00000002;
        private const string SE_SYSTEM_ENVIRONMENT_NAME = "SeSystemEnvironmentPrivilege";
        [StructLayout(LayoutKind.Sequential)]
        private struct LUID { public uint LowPart; public int HighPart; }
        [StructLayout(LayoutKind.Sequential)]
        private struct TOKEN_PRIVILEGES { public uint PrivilegeCount; public LUID Luid; public int Attributes; }
        #endregion

        private static bool SetPrivilege(bool enable)
        {
            // Logic remains the same
            if (!OpenProcessToken(System.Diagnostics.Process.GetCurrentProcess().Handle, TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, out IntPtr tokenHandle)) return false;
            if (!LookupPrivilegeValue(null, SE_SYSTEM_ENVIRONMENT_NAME, out LUID luid)) { CloseHandle(tokenHandle); return false; }
            var tp = new TOKEN_PRIVILEGES { PrivilegeCount = 1, Luid = luid, Attributes = enable ? SE_PRIVILEGE_ENABLED : 0 };
            bool success = AdjustTokenPrivileges(tokenHandle, false, ref tp, (uint)Marshal.SizeOf(typeof(TOKEN_PRIVILEGES)), IntPtr.Zero, IntPtr.Zero);
            CloseHandle(tokenHandle);
            return success;
        }

        private static string GenerateRandomString(int length)
        {
            const string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
            byte[] randomBytes = RandomNumberGenerator.GetBytes(length);
            var sb = new StringBuilder(length);
            foreach (byte b in randomBytes) { sb.Append(chars[b % chars.Length]); }
            return sb.ToString();
        }

        private static ushort GenerateRandomUshort()
        {
            byte[] bytes = RandomNumberGenerator.GetBytes(2);
            return BitConverter.ToUInt16(bytes, 0);
        }

        public static bool WriteSpoofDataToNvram()
        {
            if (!SetPrivilege(true)) return false;

            try
            {
                var data = new SpoofData
                {
                    SmbiosSerial = GenerateRandomString(31),
                    DiskSerial = GenerateRandomString(31),
                    // Example: Generate a random vendor/device ID that isn't a known joke value
                    GpuVendorId = 0x10DE, // NVIDIA
                    GpuDeviceId = (ushort)(0x2200 | (GenerateRandomUshort() & 0xFF)) // Resemble a 30-series card
                };

                int size = Marshal.SizeOf(data);
                IntPtr pData = Marshal.AllocHGlobal(size);
                try
                {
                    Marshal.StructureToPtr(data, pData, false);
                    if (!SetFirmwareEnvironmentVariable(UefiConstants.VariableName, UefiConstants.VariableGuid, pData, (uint)size))
                    {
                        return false;
                    }
                }
                finally
                {
                    Marshal.FreeHGlobal(pData);
                }
            }
            finally
            {
                SetPrivilege(false);
            }
            return true;
        }
    }
}
