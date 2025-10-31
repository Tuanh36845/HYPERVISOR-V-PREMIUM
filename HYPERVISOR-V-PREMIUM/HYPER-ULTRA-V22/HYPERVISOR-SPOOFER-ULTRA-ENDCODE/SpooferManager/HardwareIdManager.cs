using System;
using System.Management;

namespace SpooferManager
{
    internal class HardwareIdManager
    {
        public static string GetHardwareId()
        {
            try
            {
                var mbs = new ManagementObjectSearcher("Select SerialNumber From Win32_BaseBoard");
                var mbo = mbs.Get();
                foreach (ManagementObject mo in mbo)
                {
                    return mo["SerialNumber"].ToString();
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error getting hardware ID: {ex.Message}");
            }
            return "CouldNotRetrieveHardwareId";
        }
    }
}
