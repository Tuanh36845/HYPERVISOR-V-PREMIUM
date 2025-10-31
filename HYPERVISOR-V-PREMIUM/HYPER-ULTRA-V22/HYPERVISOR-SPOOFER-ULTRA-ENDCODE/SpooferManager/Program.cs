using System;
using System.IO;
using System.Threading.Tasks;
using Newtonsoft.Json;

namespace SpooferManager
{
    class Program
    {
        const string LOCAL_CONFIG_FILE = "config.json";

        public class LicenseConfig
        {
            public string ServerUrl { get; set; }
        }

        public class InstanceConfig
        {
            [JsonProperty("license")]
            public LicenseConfig License { get; set; }
        }

        static InstanceConfig GetInstanceConfig()
        {
            if (!File.Exists(LOCAL_CONFIG_FILE))
            {
                Console.WriteLine($"[ERROR] Configuration file not found: {LOCAL_CONFIG_FILE}");
                return null;
            }
            string json = File.ReadAllText(LOCAL_CONFIG_FILE);
            return JsonConvert.DeserializeObject<InstanceConfig>(json);
        }

        static async Task Main(string[] args)
        {
            AntiDebug.RunChecks();
            Console.Title = "Spoofer Manager (NVRAM Edition)";

            var config = GetInstanceConfig();
            if (config?.License?.ServerUrl == null)
            {
                Console.ForegroundColor = ConsoleColor.Red;
                Console.WriteLine("Configuration is missing or invalid. Please check config.json.");
                Console.ResetColor();
                Console.ReadKey();
                return;
            }

            var (isValid, message) = await LicenseManager.ValidateLicense(config.License.ServerUrl);

            if (isValid)
            {
                Console.ForegroundColor = ConsoleColor.Green;
                Console.WriteLine("License is valid!");
                Console.ResetColor();
                ShowMainMenu();
            }
            else
            {
                Console.ForegroundColor = ConsoleColor.Red;
                Console.WriteLine("License is not active or not found.");
                Console.ResetColor();
                await ShowActivationMenu(config);
            }

            Console.WriteLine("\nPress any key to exit.");
            Console.ReadKey();
        }

        private static void ShowMainMenu()
        {
            Console.WriteLine("\n--- Main Menu ---");
            Console.WriteLine("1. Prepare Spoofer Data (Requires Reboot)");
            Console.WriteLine("2. Exit");
            Console.Write("Select an option: ");

            string choice = Console.ReadLine();
            switch (choice)
            {
                case "1":
                    if (UefiManager.WriteSpoofDataToNvram())
                    {
                        Console.ForegroundColor = ConsoleColor.Cyan;
                        Console.WriteLine("SUCCESS: Spoofing data has been written to NVRAM.");
                        Console.WriteLine("Please reboot your computer now to apply the changes.");
                        Console.ResetColor();
                    }
                    else
                    {
                        Console.ForegroundColor = ConsoleColor.Red;
                        Console.WriteLine("FAILURE: Could not write to NVRAM. Please ensure you are running as Administrator.");
                        Console.ResetColor();
                    }
                    break;
                case "2":
                    return;
                default:
                    Console.WriteLine("Invalid option.");
                    break;
            }
        }

        private static async Task ShowActivationMenu(InstanceConfig config)
        {
            // Logic remains the same, no changes needed here.
            Console.WriteLine("\n--- Activation Menu ---");
            Console.WriteLine("1. Activate License");
            Console.WriteLine("2. Exit");
            Console.Write("Select an option: ");

            string choice = Console.ReadLine();
            if (choice == "1")
            {
                await ActivateLicense(config);
            }
        }

        private static async Task ActivateLicense(InstanceConfig config)
        {
            // Logic remains the same, no changes needed here.
            Console.Write("Enter your license key: ");
            string licenseKey = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(licenseKey)) return;

            var (isSuccess, message) = await LicenseManager.ActivateLicense(licenseKey, config.License.ServerUrl);
            if (isSuccess)
            {
                Console.ForegroundColor = ConsoleColor.Green;
                Console.WriteLine(message);
                Console.ResetColor();
                Console.WriteLine("\nPlease restart the application to use the spoofer.");
            }
            else
            {
                Console.ForegroundColor = ConsoleColor.Red;
                Console.WriteLine(message);
                Console.ResetColor();
            }
        }
    }
}
