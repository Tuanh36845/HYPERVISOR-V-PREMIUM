using Newtonsoft.Json;
using System;
using System.Net.Http;
using System.Text;
using System.Threading.Tasks;

namespace SpooferManager
{
    internal class LicenseManager
    {
        private static readonly HttpClient client = new HttpClient();

        public static async Task<(bool, string)> ActivateLicense(string licenseKey, string serverUrl)
        {
            string hwid = HardwareIdManager.GetHardwareId();
            string version = "v18";
            long timestamp = DateTimeOffset.UtcNow.ToUnixTimeSeconds();

            var payload = new { licenseKey, hwid, version, timestamp };
            string jsonPayload = JsonConvert.SerializeObject(payload);
            string encryptedPayload = NetworkSecurity.Encrypt(jsonPayload, Constants.CLIENT_SECRET_KEY);

            var content = new StringContent(JsonConvert.SerializeObject(new { data = encryptedPayload }), Encoding.UTF8, "application/json");

            try
            {
                HttpResponseMessage response = await client.PostAsync($"{serverUrl}/activate", content);
                string responseString = await response.Content.ReadAsStringAsync();

                if (response.IsSuccessStatusCode)
                {
                    var encryptedResponse = JsonConvert.DeserializeObject<dynamic>(responseString).data;
                    string decryptedResponse = NetworkSecurity.Decrypt(encryptedResponse, Constants.CLIENT_SECRET_KEY);
                    var responseObject = JsonConvert.DeserializeObject<dynamic>(decryptedResponse);

                    if (responseObject.status == "success")
                    {
                        RegistryManager.SaveLicenseKey(licenseKey);
                        return (true, $"License activated successfully! Expires on: {responseObject.expiry}");
                    }
                    else
                    {
                        return (false, $"Activation failed: {responseObject.error}");
                    }
                }
                else
                {
                    return (false, $"Server returned an error: {response.StatusCode}");
                }
            }
            catch (Exception ex)
            {
                return (false, $"An error occurred: {ex.Message}");
            }
        }

        public static async Task<(bool, string)> ValidateLicense(string serverUrl)
        {
            string licenseKey = RegistryManager.GetLicenseKey();
            if (string.IsNullOrEmpty(licenseKey))
            {
                return (false, "No license key found. Please activate the product.");
            }

            string hwid = HardwareIdManager.GetHardwareId();
            string version = "v18";
            long timestamp = DateTimeOffset.UtcNow.ToUnixTimeSeconds();

            var payload = new { licenseKey, hwid, version, timestamp };
            string jsonPayload = JsonConvert.SerializeObject(payload);
            string encryptedPayload = NetworkSecurity.Encrypt(jsonPayload, Constants.CLIENT_SECRET_KEY);

            var content = new StringContent(JsonConvert.SerializeObject(new { data = encryptedPayload }), Encoding.UTF8, "application/json");

            try
            {
                HttpResponseMessage response = await client.PostAsync($"{serverUrl}/check", content);
                string responseString = await response.Content.ReadAsStringAsync();

                if (response.IsSuccessStatusCode)
                {
                    var encryptedResponse = JsonConvert.DeserializeObject<dynamic>(responseString).data;
                    string decryptedResponse = NetworkSecurity.Decrypt(encryptedResponse, Constants.CLIENT_SECRET_KEY);
                    var responseObject = JsonConvert.DeserializeObject<dynamic>(decryptedResponse);

                    if (responseObject.status == "success")
                    {
                        return (true, $"License is valid. Decryption Key: {responseObject.decryption_key}");
                    }
                    else
                    {
                        return (false, $"Validation failed: {responseObject.error}");
                    }
                }
                else
                {
                    return (false, $"Server returned an error: {response.StatusCode}");
                }
            }
            catch (Exception ex)
            {
                return (false, $"An error occurred: {ex.Message}");
            }
        }
    }
}
