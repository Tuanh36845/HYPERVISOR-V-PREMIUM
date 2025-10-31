using System;
using System.Threading.Tasks;

namespace AdminTool
{
    class Program
    {
        static async Task Main(string[] args)
        {
            Console.Title = "Secure Admin Tool - Spoofer License Management";

            Console.Write("Enter Admin API Server URL (e.g., http://localhost:3000): ");
            string serverUrl = Console.ReadLine();

            Console.Write("Enter Admin Password: ");
            string adminPassword = Console.ReadLine();

            if (string.IsNullOrWhiteSpace(serverUrl) || string.IsNullOrWhiteSpace(adminPassword))
            {
                Console.WriteLine("Server URL and Admin Password cannot be empty.");
                return;
            }

            var apiClient = new AdminApiClient(serverUrl, adminPassword);
            await ShowMainMenu(apiClient);
        }

        private static async Task ShowMainMenu(AdminApiClient client)
        {
            while (true)
            {
                Console.WriteLine("\n--- Secure Admin Tool Menu ---");
                Console.WriteLine("1. Create Bulk Keys");
                Console.WriteLine("2. Ban a Key");
                Console.WriteLine("3. Delete a Key");
                Console.WriteLine("4. Exit");
                Console.Write("Select an option: ");

                string choice = Console.ReadLine();
                switch (choice)
                {
                    case "1":
                        await HandleCreateKeys(client);
                        break;
                    case "2":
                        await HandleBanKey(client);
                        break;
                    case "3":
                        await HandleDeleteKey(client);
                        break;
                    case "4":
                        Console.WriteLine("Exiting...");
                        return;
                    default:
                        Console.ForegroundColor = ConsoleColor.Yellow;
                        Console.WriteLine("Invalid option. Please try again.");
                        Console.ResetColor();
                        break;
                }
            }
        }

        private static async Task HandleCreateKeys(AdminApiClient client)
        {
            Console.Write("Enter number of keys to create: ");
            if (!int.TryParse(Console.ReadLine(), out int count) || count <= 0)
            {
                Console.WriteLine("Invalid number.");
                return;
            }

            Console.Write("Enter duration of keys in hours (e.g., 24 for 1 day): ");
            if (!int.TryParse(Console.ReadLine(), out int duration) || duration <= 0)
            {
                Console.WriteLine("Invalid duration.");
                return;
            }

            var (success, message) = await client.CreateKeysAsync(count, duration);
            PrintResult(success, message);
        }

        private static async Task HandleBanKey(AdminApiClient client)
        {
            Console.Write("Enter the license key to ban: ");
            string key = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(key))
            {
                Console.WriteLine("Key cannot be empty.");
                return;
            }
            var (success, message) = await client.BanKeyAsync(key);
            PrintResult(success, message);
        }

        private static async Task HandleDeleteKey(AdminApiClient client)
        {
            Console.Write("Enter the license key to delete: ");
            string key = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(key))
            {
                Console.WriteLine("Key cannot be empty.");
                return;
            }
            var (success, message) = await client.DeleteKeyAsync(key);
            PrintResult(success, message);
        }

        private static void PrintResult(bool success, string message)
        {
            if (success)
            {
                Console.ForegroundColor = ConsoleColor.Green;
                Console.WriteLine($"SUCCESS: {message}");
            }
            else
            {
                Console.ForegroundColor = ConsoleColor.Red;
                Console.WriteLine($"FAILURE: {message}");
            }
            Console.ResetColor();
        }
    }
}
