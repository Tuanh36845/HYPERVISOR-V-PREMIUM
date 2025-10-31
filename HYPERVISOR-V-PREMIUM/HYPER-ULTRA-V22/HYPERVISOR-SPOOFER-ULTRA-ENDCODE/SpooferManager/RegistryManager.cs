using Microsoft.Win32;
using System;

namespace SpooferManager
{
    internal class RegistryManager
    {
        private const string REGISTRY_PATH = @"Software\Spoofer";
        private const string LICENSE_KEY_NAME = "LicenseKey";

        public static void SaveLicenseKey(string licenseKey)
        {
            try
            {
                RegistryKey key = Registry.CurrentUser.CreateSubKey(REGISTRY_PATH);
                if (key != null)
                {
                    key.SetValue(LICENSE_KEY_NAME, licenseKey);
                    key.Close();
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error saving license key to registry: {ex.Message}");
            }
        }

        public static string GetLicenseKey()
        {
            try
            {
                RegistryKey key = Registry.CurrentUser.OpenSubKey(REGISTRY_PATH);
                if (key != null)
                {
                    string licenseKey = key.GetValue(LICENSE_KEY_NAME)?.ToString();
                    key.Close();
                    return licenseKey;
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error reading license key from registry: {ex.Message}");
            }
            return null;
        }

        public static void DeleteLicenseKey()
        {
            try
            {
                Registry.CurrentUser.DeleteSubKey(REGISTRY_PATH, false);
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error deleting license key from registry: {ex.Message}");
            }
        }
    }
}
